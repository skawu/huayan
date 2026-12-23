// #2684（TD-11 WBS-04）：物理原子提交聚焦回归矩阵（Round-2 补齐版）。
//
// 覆盖 Issue #2684 的 mandatory regression matrix 全项，含 Round-2 review 要求的
// deterministic 证据（repository memory ordering / stage durability / 同 target
// last-good 保留 / post-commit ambiguity / stage identity 唯一 / orphan stage）。

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

namespace fs = std::filesystem;

namespace {

using huayan::infrastructure::storage::commitFileAtomically;
using huayan::infrastructure::storage::PhysicalCommitFault;
using huayan::infrastructure::storage::PhysicalCommitStatus;
using huayan::infrastructure::storage::setPhysicalCommitFaultMask;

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
    std::cout << "=== test_PhysicalFileCommit (#2684 mandatory matrix) ===\n\n";

    const auto base = fs::temp_directory_path()
        / ("huayan-pfc-" + std::to_string(
               std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(base);
    setPhysicalCommitFaultMask(0);

    // ── case 1: 首次创建成功提交 + 无 stage 残留 ─────────────────────────
    {
        const fs::path target = base / "p1.json";
        auto r = commitFileAtomically(target, "{\"v\":1}");
        check(r.committed(), "case1 create reports Committed");
        check(readFile(target) == "{\"v\":1}", "case1 target content correct");
        check(stageResidue(base, "p1.json") == 0, "case1 no stage residue");
    }

    // ── case 2: 既有 target 原子替换 ─────────────────────────────────────
    {
        const fs::path target = base / "p2.json";
        writeFile(target, "OLD-LAST-GOOD");
        auto r = commitFileAtomically(target, "NEW");
        check(r.committed() && readFile(target) == "NEW", "case2 atomic replace");
    }

    // ── case 3: 空内容合法提交 ───────────────────────────────────────────
    {
        const fs::path target = base / "p3.json";
        auto r = commitFileAtomically(target, "");
        check(r.committed() && fs::exists(target), "case3 empty content commits");
    }

    // ── case 4: 隔离 stage 唯一命名（非固定 .tmp）────────────────────────
    {
        const fs::path target = base / "p4.json";
        auto r = commitFileAtomically(target, "X");
        const std::string stage = fs::path(r.stagePath).filename().string();
        check(stage.rfind("p4.json.stage-", 0) == 0, "case4 stage unique-prefixed name");
        check(stage != "p4.json.tmp", "case4 no fixed .tmp stage");
        check(!fs::exists(base / "p4.json.tmp"), "case4 legacy .tmp never created");
    }

    // ── case 5: 大内容完整写入（无截断）──────────────────────────────────
    {
        const fs::path target = base / "p5.json";
        std::string big(1 << 20, 'A');
        big += "TAIL";
        auto r = commitFileAtomically(target, big);
        check(r.committed() && readFile(target) == big, "case5 large content intact");
    }

    // ── case 6: 缺父目录 → PreCommitFailure（不误报成功）─────────────────
    {
        auto r = commitFileAtomically(base / "nodir" / "p6.json", "Y");
        check(!r.committed()
                  && r.status == PhysicalCommitStatus::PreCommitFailure,
              "case6 missing parent dir => PreCommitFailure");
    }

    // ── case 7（Round-2）：replace pre-commit 失败对**同一 target**
    //    last-good A 的字节/SHA 保留（fault-injected，deterministic）────────
    {
        const fs::path target = base / "p7.json";
        writeFile(target, "LAST-GOOD-A");
        const std::string before = readFile(target);
        setPhysicalCommitFaultMask(static_cast<unsigned>(PhysicalCommitFault::Replace));
        auto r = commitFileAtomically(target, "B-SHOULD-NOT-LAND");
        setPhysicalCommitFaultMask(0);
        check(!r.committed()
                  && r.status == PhysicalCommitStatus::PreCommitFailure,
              "case7 replace fault => PreCommitFailure");
        check(readFile(target) == before, "case7 SAME target last-good A preserved");
        check(stageResidue(base, "p7.json") == 0, "case7 stage cleaned on failure");
    }

    // ── case 8: 陈旧 stage 不被读取/提升（R8）───────────────────────────
    {
        const fs::path target = base / "p8.json";
        writeFile(target, "AUTHORITATIVE");
        writeFile(base / "p8.json.stage-999-0", "STALE");
        auto r = commitFileAtomically(target, "FRESH");
        check(r.committed() && readFile(target) == "FRESH",
              "case8 authoritative target wins despite stale stage");
        check(readFile(base / "p8.json.stage-999-0") == "STALE",
              "case8 orphan stage never auto-promoted");
    }

    // ── case 9（Round-2）：并发尝试记录并证明 stagePath 全部唯一 ──────────
    {
        const fs::path target = base / "p9.json";
        std::vector<std::thread> workers;
        std::vector<std::string> stages(8);
        std::vector<int> ok(8, 0);
        for (int i = 0; i < 8; ++i) {
            workers.emplace_back([&, i]() {
                auto r = commitFileAtomically(target, "worker-" + std::to_string(i));
                stages[i] = r.stagePath;
                ok[i] = r.committed() ? 1 : 0;
            });
        }
        for (auto& w : workers) w.join();
        int committed = 0;
        for (int v : ok) committed += v;
        std::set<std::string> unique(stages.begin(), stages.end());
        check(committed >= 1, "case9 at least one concurrent commit succeeds");
        check(unique.size() == stages.size(),
              "case9 all concurrent stagePaths distinct (no shared stage)");
        check(readFile(target).rfind("worker-", 0) == 0,
              "case9 final target is one worker payload");
        check(stageResidue(base, "p9.json") == 0, "case9 no stage residue after concurrency");
    }

    // ── case 10（Round-2）：stage durability failure（deterministic）─────
    {
        const fs::path target = base / "p10.json";
        writeFile(target, "KEEP-A");
        setPhysicalCommitFaultMask(
            static_cast<unsigned>(PhysicalCommitFault::StageDurability));
        auto r = commitFileAtomically(target, "B");
        setPhysicalCommitFaultMask(0);
        check(!r.committed()
                  && r.status == PhysicalCommitStatus::PreCommitFailure,
              "case10 stage durability fault => PreCommitFailure");
        check(readFile(target) == "KEEP-A", "case10 target unchanged on stage-durability fault");
    }

    // ── case 11（Round-2）：stage write failure（deterministic）──────────
    {
        const fs::path target = base / "p11.json";
        setPhysicalCommitFaultMask(
            static_cast<unsigned>(PhysicalCommitFault::StageWrite));
        auto r = commitFileAtomically(target, "B");
        setPhysicalCommitFaultMask(0);
        check(!r.committed()
                  && r.status == PhysicalCommitStatus::PreCommitFailure,
              "case11 stage write fault => PreCommitFailure");
        check(!fs::exists(target), "case11 target not created on stage-write fault");
    }

    // ── case 12（Round-2，关键）：post-commit ambiguity →
    //    OutcomeUnknownRecoveryRequired（不报成功）────────────────────────
    {
        const fs::path target = base / "p12.json";
        setPhysicalCommitFaultMask(
            static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        auto r = commitFileAtomically(target, "LANDED-BUT-UNCONFIRMED");
        setPhysicalCommitFaultMask(0);
        check(!r.committed(), "case12 ambiguity is NOT reported as Committed");
        check(r.status == PhysicalCommitStatus::OutcomeUnknownRecoveryRequired,
              "case12 status OutcomeUnknownRecoveryRequired");
    }

    // ── case 13: 三态互斥 ────────────────────────────────────────────────
    {
        auto ok = commitFileAtomically(base / "p13.json", "OK");
        check(ok.status == PhysicalCommitStatus::Committed, "case13 committed state");
        auto pre = commitFileAtomically(base / "nodir3" / "x.json", "Q");
        check(pre.status == PhysicalCommitStatus::PreCommitFailure,
              "case13 pre-commit state");
        check(ok.status != pre.status, "case13 statuses mutually exclusive");
    }

    // case 14: publish a credential using an ordinary relative output path.
    {
        const auto previousCwd = fs::current_path();
        fs::current_path(base);
        fs::create_directory("output");
        const auto bare = commitFileAtomically("ticket.json", "TICKET");
        check(bare.committed(), "case14 bare relative reports Committed");
        check(readFile("ticket.json") == "TICKET", "case14 bare relative bytes intact");
        check(stageResidue(base, "ticket.json") == 0, "case14 no stage residue");
        check(commitFileAtomically("./ticket.json", "NEW").committed() &&
              readFile("ticket.json") == "NEW", "case14 dot-relative replacement");
        check(commitFileAtomically("output/bundle.json", "BUNDLE").committed() &&
              readFile("output/bundle.json") == "BUNDLE", "case14 subdirectory relative output");
        fs::current_path(previousCwd);
    }

    std::error_code ec;
    setPhysicalCommitFaultMask(0);
    fs::remove_all(base, ec);

    std::cout << "\n=== " << g_pass << "/" << g_tests << " passed ===\n";
    return g_pass == g_tests ? 0 : 1;
}
