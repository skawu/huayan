// #2684（TD-11 WBS-04）：唯一物理原子提交原语实现。
// 详细契约见 PhysicalFileCommit.h。实现约束见 Issue #2684 R1-R8。

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <system_error>

#if defined(_WIN32)
#include <fcntl.h>   // _O_CREAT / _O_EXCL / _O_WRONLY / _O_BINARY
#include <io.h>
#include <sys/stat.h>  // _S_IREAD / _S_IWRITE
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace huayan::infrastructure::storage {
namespace {

std::atomic<unsigned long long> g_stageCounter{0};

/// #2684（Round-2 blocker 4）：infrastructure-local test-only fault-injection seam。
/// 仅用于 deterministic 回归证明，不暴露产品 API；默认 all-false。
std::atomic<unsigned> g_faultMask{0};

bool faultInjected(PhysicalCommitFault fault)
{
    return (g_faultMask.load(std::memory_order_relaxed)
            & static_cast<unsigned>(fault)) != 0;
}

std::string errnoText(const char* what)
{
    return std::string(what) + ": " + std::strerror(errno);
}

/// R2：唯一隔离 stage 名（同目录、每次尝试唯一，绝不复用固定 `.tmp`）。
std::filesystem::path uniqueStagePath(const std::filesystem::path& target)
{
    const auto seq = g_stageCounter.fetch_add(1, std::memory_order_relaxed);
    const auto tick = static_cast<unsigned long long>(
        std::chrono::steady_clock::now().time_since_epoch().count());
    auto stage = target;
    stage += ".stage-" + std::to_string(tick) + "-" + std::to_string(seq);
    return stage;
}

/// R2：stage 名称须以 target 为前缀并位于同一目录（同文件系统）；陈旧 stage 永不
/// 被当作权威 target（读路径只认 target 精确名）。
bool sameDirectory(const std::filesystem::path& a, const std::filesystem::path& b)
{
    return a.parent_path() == b.parent_path();
}

/// R3：独占创建 stage（碰撞则换新身份而非截断既有文件）。
bool createExclusive(const std::filesystem::path& stage)
{
#if defined(_WIN32)
    const int fd = _wopen(stage.wstring().c_str(),
                          _O_CREAT | _O_EXCL | _O_WRONLY | _O_BINARY,
                          _S_IREAD | _S_IWRITE);
    if (fd < 0) return false;
    _close(fd);
    return true;
#else
    const int fd = ::open(stage.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0644);
    if (fd < 0) return false;
    ::close(fd);
    return true;
#endif
}

/// R3：平台 durable-file barrier（flush + fsync/FlushFileBuffers）。
bool barrierFile(const std::filesystem::path& path)
{
#if defined(_WIN32)
    HANDLE h = CreateFileW(path.wstring().c_str(), GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    const BOOL ok = FlushFileBuffers(h);
    CloseHandle(h);
    return ok != FALSE;
#else
    const int fd = ::open(path.c_str(), O_RDONLY);
    if (fd < 0) return false;
    const int ok = ::fsync(fd);
    ::close(fd);
    return ok == 0;
#endif
}

/// R5：best-effort 目录 durability（无法证明时由调用方判 OutcomeUnknown）。
bool barrierDirectory(const std::filesystem::path& dir)
{
#if defined(_WIN32)
    // Windows 无通用目录 fsync；文件屏障 + 原子 ReplaceFile 视为最强可得证据。
    (void)dir;
    return true;
#else
    const auto directory = dir.empty() ? std::filesystem::path(".") : dir;
    const int fd = ::open(directory.c_str(), O_RDONLY | O_DIRECTORY);
    if (fd < 0) return false;
    const int ok = ::fsync(fd);
    ::close(fd);
    return ok == 0;
#endif
}

/// R4：同文件系统原子 publish/replace（Windows 用 MoveFileEx/ReplaceFile 语义）。
bool atomicReplace(const std::filesystem::path& stage, const std::filesystem::path& target,
                   std::string& detail)
{
#if defined(_WIN32)
    if (MoveFileExW(stage.wstring().c_str(), target.wstring().c_str(),
                    MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return true;
    }
    // 已知 pre-commit 失败：target 未被触碰（MoveFileEx 失败不删除既有 target）。
    detail = "MoveFileExW failed: " + std::to_string(GetLastError());
    return false;
#else
    if (::rename(stage.c_str(), target.c_str()) == 0) return true;
    detail = errnoText("rename");
    return false;
#endif
}

/// Create-only publication: do not replace any existing directory entry.
/// POSIX link creates the final name atomically (or fails with EEXIST).
/// The stage is already complete and durable; after link succeeds its name
/// can be unlinked without touching the newly published file.
bool atomicPublishNew(const std::filesystem::path& stage,
                      const std::filesystem::path& target,
                      std::string& detail)
{
#if defined(_WIN32)
    if (MoveFileExW(stage.wstring().c_str(), target.wstring().c_str(),
                    MOVEFILE_WRITE_THROUGH)) {
        return true;
    }
    detail = "MoveFileExW (create-only) failed: " + std::to_string(GetLastError());
    return false;
#else
    if (::link(stage.c_str(), target.c_str()) != 0) {
        detail = errnoText("link (create-only)");
        return false;
    }
    // Publication has occurred. Failure to retire the extra stage name
    // cannot be reported as a pre-commit failure.
    if (::unlink(stage.c_str()) != 0) {
        detail = errnoText("unlink published stage");
    }
    return true;
#endif
}

void bestEffortRemove(const std::filesystem::path& path)
{
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

}  // namespace

unsigned setPhysicalCommitFaultMask(unsigned mask) noexcept
{
    return g_faultMask.exchange(mask, std::memory_order_relaxed);
}

static PhysicalCommitResult commitFileAtomicallyImpl(
    const std::filesystem::path& target, const std::string& content,
    bool createOnly)
{
    PhysicalCommitResult result;

    // R2：唯一隔离 stage（同目录/同文件系统）。
    std::filesystem::path stage = uniqueStagePath(target);
    if (!sameDirectory(stage, target)) {
        result.status = PhysicalCommitStatus::PreCommitFailure;
        result.detail = "stage is not colocated with target (cross-filesystem)";
        return result;
    }
    result.stagePath = stage.string();

    // R3：独占创建；碰撞则换新身份（禁止截断既有 stage）。
    int attempts = 0;
    while (!createExclusive(stage)) {
        if (++attempts >= 8) {
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = errnoText("cannot create unique stage");
            return result;
        }
        stage = uniqueStagePath(target);
        result.stagePath = stage.string();
    }

    // R3：完整写入 + 短写检测 + close/writeback 失败检测（Round-2 blocker 3）。
    if (faultInjected(PhysicalCommitFault::StageWrite)) {
        bestEffortRemove(stage);
        result.status = PhysicalCommitStatus::PreCommitFailure;
        result.detail = "fault-injected: stage write failure";
        return result;
    }
    {
        std::ofstream ofs(stage, std::ios::binary | std::ios::trunc);
        if (!ofs.is_open()) {
            bestEffortRemove(stage);  // R8：pre-commit 失败清理 stage，target 不变
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = "cannot open stage for writing: " + stage.string();
            return result;
        }
        ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
        if (!ofs.good()) {
            ofs.close();
            bestEffortRemove(stage);
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = "short write to stage";
            return result;
        }
        ofs.flush();
        if (!ofs.good()) {
            ofs.close();
            bestEffortRemove(stage);
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = "stage flush failed";
            return result;
        }
        // #2684 R3（Round-2 blocker 3）：close/writeback 失败也必须可判定。
        ofs.close();
        if (ofs.fail()) {
            bestEffortRemove(stage);
            result.status = PhysicalCommitStatus::PreCommitFailure;
            result.detail = "stage close/writeback failed";
            return result;
        }
    }

    // R3：stage 持久化屏障。
    if (faultInjected(PhysicalCommitFault::StageDurability) || !barrierFile(stage)) {
        bestEffortRemove(stage);
        result.status = PhysicalCommitStatus::PreCommitFailure;
        result.detail = "stage durability barrier failed";
        return result;
    }

    // ── R4：原子替换提交点 ──────────────────────────────────────────
    std::string replaceDetail;
    if (faultInjected(PhysicalCommitFault::Replace)) {
        bestEffortRemove(stage);
        result.status = PhysicalCommitStatus::PreCommitFailure;
        result.detail = "fault-injected: atomic replace failure";
        return result;
    }
    const bool published = createOnly
        ? atomicPublishNew(stage, target, replaceDetail)
        : atomicReplace(stage, target, replaceDetail);
    if (!published) {
        // 已知 pre-commit 失败：target 字节不变（未 delete-then-rename）。
        bestEffortRemove(stage);
        result.status = PhysicalCommitStatus::PreCommitFailure;
        result.detail = (createOnly ? "atomic create-only publication failed: "
                                    : "atomic replace failed: ") + replaceDetail;
        return result;
    }
    if (createOnly && !replaceDetail.empty()) {
        // POSIX publication succeeded but the extra stage link could
        // not be retired. Never attempt a destructive retry on target.
        result.status = PhysicalCommitStatus::OutcomeUnknownRecoveryRequired;
        result.detail = replaceDetail;
        return result;
    }

    // ── R5：提交后 durability 证据 ──────────────────────────────────
    // 提交点已过：此后任何"无法确证"必须是 OutcomeUnknown/RecoveryRequired，
    // 绝不报普通成功、绝不盲目重试。
    if (faultInjected(PhysicalCommitFault::PostCommitConfirmation)) {
        result.status = PhysicalCommitStatus::OutcomeUnknownRecoveryRequired;
        result.detail = "fault-injected: post-commit confirmation ambiguity";
        return result;
    }
    if (!barrierFile(target)) {
        result.status = PhysicalCommitStatus::OutcomeUnknownRecoveryRequired;
        result.detail = "post-commit file durability could not be proven";
        return result;
    }
    if (!barrierDirectory(target.parent_path())) {
        result.status = PhysicalCommitStatus::OutcomeUnknownRecoveryRequired;
        result.detail = "post-commit directory durability could not be proven";
        return result;
    }

    result.status = PhysicalCommitStatus::Committed;
    result.detail.clear();
    return result;
}

PhysicalCommitResult commitFileAtomically(const std::filesystem::path& target,
                                          const std::string& content)
{
    return commitFileAtomicallyImpl(target, content, false);
}

PhysicalCommitResult commitNewFileAtomically(const std::filesystem::path& target,
                                             const std::string& content)
{
    return commitFileAtomicallyImpl(target, content, true);
}

}  // namespace huayan::infrastructure::storage
