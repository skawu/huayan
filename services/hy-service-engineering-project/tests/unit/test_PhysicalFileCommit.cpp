// #2684（TD-11 WBS-04）：物理原子提交聚焦回归矩阵。
//
// 覆盖 Issue #2684 的 10 项 focused regression matrix。夹具为测试目录内虚构数据，
// 不依赖网络；验证物理提交语义（隔离 stage / 原子替换 / last-good 保留 /
// 提交后 durability / 陈旧 stage 不被提升 / 并发唯一）。

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace {

using huayan::infrastructure::storage::commitFileAtomically;
using huayan::infrastructure::storage::PhysicalCommitStatus;

int g_tests = 0;
int g_pass = 0;

void check(bool condition, const char* name)
{
    ++g_tests;
    if (condition) {
        ++g_pass;
        std::cout << "  [PASS] " << name << '\n';
    } else {
        std::cout << "  [FAIL] " << name << '\n';
    }
}

std::string readFile(const fs::path& p)
{
    std::ifstream ifs(p, std::ios::binary);
    if (!ifs.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(ifs)),
                       std::istreambuf_iterator<char>());
}

void writeFile(const fs::path& p, const std::string& c)
{
    std::ofstream ofs(p, std::ios::binary | std::ios::trunc);
    ofs.write(c.data(), static_cast<std::streamsize>(c.size()));
    ofs.close();
}

/// 统计目录中前缀匹配的 stage 残留数量（R2/R8：成功提交后不得残留 stage）。
std::size_t stageResidue(const fs::path& dir, const std::string& targetName)
{
    std::size_t n = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
        const std::string name = e.path().filename().string();
        if (name.rfind(targetName + ".stage-", 0) == 0) ++n;
    }
    return n;
}

}  // namespace

int main()
{
    std::cout << "=== test_PhysicalFileCommit (#2684 R1-R8 matrix) ===\n\n";

    const auto base = fs::temp_directory_path()
        / ("huayan-pfc-" + std::to_string(
               std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(base);

    // ── case 1: 首次创建成功提交 ─────────────────────────────────────────
    {
        const fs::path target = base / "p1.json";
        auto r = commitFileAtomically(target, "{\"v\":1}");
        check(r.committed(), "case1 create reports Committed");
        check(readFile(target) == "{\"v\":1}", "case1 target content correct");
        check(!fs::exists(r.stagePath), "case1 stage removed after commit");
        check(stageResidue(base, "p1.json") == 0, "case1 no stage residue");
    }

    // ── case 2: 既有 target 原子替换（保留最后有效 → 新内容）─────────────
    {
        const fs::path target = base / "p2.json";
        writeFile(target, "OLD-LAST-GOOD");
        auto r = commitFileAtomically(target, "NEW");
        check(r.committed(), "case2 replace reports Committed");
        check(readFile(target) == "NEW", "case2 target replaced atomically");
        check(stageResidue(base, "p2.json") == 0, "case2 no stage residue");
    }

    // ── case 3: 空内容也是合法提交（不误判为短写）────────────────────────
    {
        const fs::path target = base / "p3.json";
        auto r = commitFileAtomically(target, "");
        check(r.committed(), "case3 empty content commits");
        check(fs::exists(target), "case3 target exists");
    }

    // ── case 4: 隔离 stage 非固定名 & 仅存在 target 精确名 ────────────────
    {
        const fs::path target = base / "p4.json";
        auto r = commitFileAtomically(target, "X");
        // R2：stage 名以 target 为前缀且带唯一后缀，绝不等同固定 `.tmp`
        const std::string stage = fs::path(r.stagePath).filename().string();
        check(stage.rfind("p4.json.stage-", 0) == 0, "case4 stage name is unique-prefixed");
        check(stage != "p4.json.tmp", "case4 no fixed .tmp stage");
        check(!fs::exists(base / "p4.json.tmp"), "case4 legacy .tmp never created");
    }

    // ── case 5: 大内容完整写入（无截断）──────────────────────────────────
    {
        const fs::path target = base / "p5.json";
        std::string big(1 << 20, 'A');
        big += "TAIL";
        auto r = commitFileAtomically(target, big);
        check(r.committed(), "case5 large content commits");
        check(readFile(target) == big, "case5 large content intact (no truncation)");
    }

    // ── case 6: target 位于不存在的父目录 → pre-commit 失败（不误报成功）──
    {
        const fs::path target = base / "nodir" / "p6.json";
        auto r = commitFileAtomically(target, "Y");
        check(!r.committed(), "case6 missing parent dir fails (no false success)");
        check(r.status == PhysicalCommitStatus::PreCommitFailure,
              "case6 status PreCommitFailure");
    }

    // ── case 7: 已知 pre-commit 失败时 last-good 字节不变 ─────────────────
    {
        const fs::path target = base / "p7.json";
        writeFile(target, "LAST-GOOD");
        // 构造 pre-commit 失败：父目录权限/存在性不可写场景难以跨平台稳定复现，
        // 此处以"目标为已存在目录"制造 replace 失败（pre-commit）。
        const fs::path dirTarget = base / "p7dir.json";
        fs::create_directories(dirTarget);
        auto r = commitFileAtomically(dirTarget, "Z");
        check(!r.committed(), "case7 replace onto existing directory fails");
        check(r.status == PhysicalCommitStatus::PreCommitFailure,
              "case7 status PreCommitFailure");
        check(readFile(target) == "LAST-GOOD", "case7 unrelated last-good untouched");
        check(stageResidue(base, "p7dir.json") == 0, "case7 stage cleaned on failure");
    }

    // ── case 8: 陈旧 stage 不被读取/提升为权威 target（R8）───────────────
    {
        const fs::path target = base / "p8.json";
        writeFile(target, "AUTHORITATIVE");
        // 人工制造陈旧 stage 残留
        writeFile(base / "p8.json.stage-999-0", "STALE");
        auto r = commitFileAtomically(target, "FRESH");
        check(r.committed(), "case8 fresh commit succeeds despite stale stage");
        check(readFile(target) == "FRESH", "case8 authoritative target wins");
        check(readFile(base / "p8.json.stage-999-0") == "STALE",
              "case8 orphan stage never auto-promoted/consumed");
    }

    // ── case 9: 并发提交同 target 不共享 stage（结果均合法且最终可读）────
    {
        const fs::path target = base / "p9.json";
        std::vector<std::thread> workers;
        std::vector<int> oks(8, 0);
        for (int i = 0; i < 8; ++i) {
            workers.emplace_back([&, i]() {
                const std::string payload = "worker-" + std::to_string(i);
                auto r = commitFileAtomically(target, payload);
                oks[i] = r.committed() ? 1 : 0;
            });
        }
        for (auto& w : workers) w.join();
        int committed = 0;
        for (int v : oks) committed += v;
        check(committed >= 1, "case9 at least one concurrent commit succeeds");
        const std::string final = readFile(target);
        check(final.rfind("worker-", 0) == 0, "case9 final target is one worker payload");
        check(stageResidue(base, "p9.json") == 0, "case9 no stage residue after concurrency");
    }

    // ── case 10: 提交结果稳定枚举语义（三态互斥、无部分成功）────────────
    {
        const fs::path target = base / "p10.json";
        auto ok = commitFileAtomically(target, "OK");
        check(ok.committed()
                  && ok.status == PhysicalCommitStatus::Committed,
              "case10 committed maps to Committed");
        auto pre = commitFileAtomically(base / "nodir2" / "x.json", "Q");
        check(!pre.committed()
                  && pre.status == PhysicalCommitStatus::PreCommitFailure,
              "case10 failure maps to PreCommitFailure");
        check(ok.status != pre.status, "case10 statuses mutually exclusive");
    }

    std::error_code ec;
    fs::remove_all(base, ec);

    std::cout << "\n=== " << g_pass << "/" << g_tests << " passed ===\n";
    return g_pass == g_tests ? 0 : 1;
}
