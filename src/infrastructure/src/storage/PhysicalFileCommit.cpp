// #2684（TD-11 WBS-04）：唯一物理原子提交原语实现。
// 详细契约见 PhysicalFileCommit.h。实现约束见 Issue #2684 R1-R8。

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <atomic>
#include <algorithm>
#include <cstddef>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#include <fcntl.h>   // _O_CREAT / _O_EXCL / _O_WRONLY / _O_BINARY
#include <io.h>
#include <sys/stat.h>  // _S_IREAD / _S_IWRITE
#include <windows.h>
#include <aclapi.h>
#else
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#if defined(__linux__)
#include <sys/vfs.h>
#include <linux/magic.h>
#endif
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

PhysicalCommitResult commitFileAtomically(const std::filesystem::path& target,
                                          const std::string& content)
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
    if (!atomicReplace(stage, target, replaceDetail)) {
        // 已知 pre-commit 失败：target 字节不变（未 delete-then-rename）。
        bestEffortRemove(stage);
        result.status = PhysicalCommitStatus::PreCommitFailure;
        result.detail = "atomic replace failed: " + replaceDetail;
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

namespace {

PhysicalCommitResult failedNewCommit(PhysicalCommitResult result, std::string detail)
{
    result.detail = std::move(detail);
    return result;
}

PhysicalCommitResult uncertainNewCommit(PhysicalCommitResult result, std::string detail)
{
    result.status = PhysicalCommitStatus::OutcomeUnknownRecoveryRequired;
    result.detail = std::move(detail);
    return result;
}

#if defined(_WIN32)

struct WindowsHandle {
    HANDLE value{INVALID_HANDLE_VALUE};
    ~WindowsHandle() { if (value != INVALID_HANDLE_VALUE) CloseHandle(value); }
    explicit operator bool() const { return value != INVALID_HANDLE_VALUE; }
    bool close() {
        if (!*this) return true;
        const auto old = value;
        value = INVALID_HANDLE_VALUE;
        return CloseHandle(old) != FALSE;
    }
};

struct LocalSecurityDescriptor {
    PSECURITY_DESCRIPTOR value{};
    ~LocalSecurityDescriptor() { if (value) LocalFree(value); }
};

std::string winError(const char* where, DWORD error = GetLastError())
{
    return std::string(where) + ": " + std::to_string(error);
}

bool currentUserSid(std::vector<BYTE>& storage)
{
    WindowsHandle token;
    if (!OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &token.value)) {
        if (GetLastError() != ERROR_NO_TOKEN ||
            !OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token.value)) return false;
    }
    DWORD needed = 0;
    GetTokenInformation(token.value, TokenUser, nullptr, 0, &needed);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || needed == 0) return false;
    storage.resize(needed);
    return GetTokenInformation(token.value, TokenUser, storage.data(), needed, &needed) != FALSE;
}

// Verify the actual file object's security, not the requested attributes.
// FAT/ACL-less or providers which ignore the DACL are never written to.
bool creatorOnlyAcl(HANDLE file, PSID creator)
{
    DWORD flags = 0;
    if (!GetVolumeInformationByHandleW(file, nullptr, 0, nullptr, nullptr, &flags, nullptr, 0)
        || (flags & FILE_PERSISTENT_ACLS) == 0) return false;
    LocalSecurityDescriptor descriptor;
    PSID owner = nullptr;
    PACL acl = nullptr;
    if (GetSecurityInfo(file, SE_FILE_OBJECT,
            OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION, &owner, nullptr,
            &acl, nullptr, &descriptor.value) != ERROR_SUCCESS) return false;
    SECURITY_DESCRIPTOR_CONTROL control{};
    DWORD revision = 0;
    if (!owner || !EqualSid(owner, creator) || !acl || !IsValidAcl(acl)
        || !GetSecurityDescriptorControl(descriptor.value, &control, &revision)
        || (control & SE_DACL_PROTECTED) == 0 || acl->AceCount != 1) return false;
    void* rawAce = nullptr;
    if (!GetAce(acl, 0, &rawAce)) return false;
    const auto* ace = static_cast<const ACCESS_ALLOWED_ACE*>(rawAce);
    return ace->Header.AceType == ACCESS_ALLOWED_ACE_TYPE
        && ace->Header.AceFlags == 0 && ace->Mask == FILE_ALL_ACCESS
        && EqualSid(const_cast<DWORD*>(&ace->SidStart), creator);
}

std::wstring openedObjectPath(HANDLE directory)
{
    const DWORD required = GetFinalPathNameByHandleW(directory, nullptr, 0, FILE_NAME_NORMALIZED);
    if (required == 0) return {};
    std::wstring value(required, L'\0');
    const auto length = GetFinalPathNameByHandleW(directory, value.data(), required, FILE_NAME_NORMALIZED);
    if (length == 0 || length >= required) return {};
    value.resize(length);
    return value;
}

bool sameHandleIdentity(const BY_HANDLE_FILE_INFORMATION& a, const BY_HANDLE_FILE_INFORMATION& b)
{
    return a.dwVolumeSerialNumber == b.dwVolumeSerialNumber
        && a.nFileIndexHigh == b.nFileIndexHigh && a.nFileIndexLow == b.nFileIndexLow;
}

bool directoryStillSelected(const std::filesystem::path& path,
                            const BY_HANDLE_FILE_INFORMATION& pinned)
{
    WindowsHandle current{CreateFileW(path.wstring().c_str(), FILE_READ_ATTRIBUTES,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
    BY_HANDLE_FILE_INFORMATION info{};
    return current && GetFileInformationByHandle(current.value, &info)
        && (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) == 0
        && sameHandleIdentity(info, pinned);
}

bool fileNameInPinnedDirectory(HANDLE file, const std::filesystem::path& name,
                               const BY_HANDLE_FILE_INFORMATION& pinned)
{
    const auto actual = std::filesystem::path(openedObjectPath(file));
    return !actual.empty() && actual.filename() == name
        && directoryStillSelected(actual.parent_path(), pinned);
}

// A known local namespace provider is evidence for collision classification,
// not a claim about physical media or power-loss capability.
bool localNtfsCollisionProvider(HANDLE directory, const std::wstring& path,
                                const BY_HANDLE_FILE_INFORMATION& pinned)
{
    // DOS extended paths of pinned directories: do not allow UNC or an
    // unqualified path to accidentally resolve to the process drive.
    if (path.size() < 7 || path[0] != L'\\' || path[1] != L'\\'
        || path[2] != L'?' || path[3] != L'\\' || path[5] != L':' || path[6] != L'\\')
        return false;
    std::wstring root(32768, L'\0');
    if (!GetVolumePathNameW(path.c_str(), root.data(), static_cast<DWORD>(root.size()))
        || GetDriveTypeW(root.c_str()) != DRIVE_FIXED) return false;
    wchar_t fsName[32]{};
    DWORD serial = 0;
    return GetVolumeInformationByHandleW(directory, nullptr, 0, &serial, nullptr,
                                         nullptr, fsName, 32)
        && serial == pinned.dwVolumeSerialNumber && std::wstring(fsName) == L"NTFS";
}

PhysicalCommitResult secureCreateOnly(const std::filesystem::path& target, const std::string& content)
{
    PhysicalCommitResult result;
    const auto name = target.filename().wstring();
    // No alternate data streams, dot aliases or Win32 normalized aliases.
    if (name.empty() || name == L"." || name == L".." || name.back() == L'.'
        || name.back() == L' ' || name.find(L':') != std::wstring::npos)
        return failedNewCommit(result, "invalid create-only filename");

    const auto parent = target.parent_path().empty() ? std::filesystem::path(L".") : target.parent_path();
    WindowsHandle directory{CreateFileW(parent.wstring().c_str(), FILE_READ_ATTRIBUTES | FILE_ADD_FILE | FILE_TRAVERSE,
        FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
    BY_HANDLE_FILE_INFORMATION pinned{};
    if (!directory || !GetFileInformationByHandle(directory.value, &pinned)
        || (pinned.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0
        || (pinned.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
        return failedNewCommit(result, "cannot pin a non-reparse target directory");
    const auto path = openedObjectPath(directory.value);
    if (path.empty()) return failedNewCommit(result, "cannot resolve pinned target directory");
    const auto targetPath = std::filesystem::path(path) / target.filename();
    // Reject known existing targets before attempting publication.
    // The actual rename still enforces no-replace across all writers.
    if (GetFileAttributesW(targetPath.wstring().c_str()) != INVALID_FILE_ATTRIBUTES)
        return failedNewCommit(result, "create-only target already exists");
    const DWORD probeError = GetLastError();
    if (probeError != ERROR_FILE_NOT_FOUND)
        return failedNewCommit(result, winError("cannot establish initial target availability", probeError));

    // Explicit current-user owner and non-inheriting single-user DACL,
    // applied in the create operation, before any project bytes are written.
    std::vector<BYTE> tokenInfo;
    if (!currentUserSid(tokenInfo)) return failedNewCommit(result, winError("cannot read creator security identity"));
    PSID creator = reinterpret_cast<TOKEN_USER*>(tokenInfo.data())->User.Sid;
    if (!IsValidSid(creator)) return failedNewCommit(result, "invalid creator security identity");
    const DWORD aclSize = sizeof(ACL) + sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD) + GetLengthSid(creator);
    std::vector<BYTE> aclStorage(aclSize);
    auto acl = reinterpret_cast<PACL>(aclStorage.data());
    SECURITY_DESCRIPTOR descriptor{};
    if (!InitializeAcl(acl, aclSize, ACL_REVISION)
        || !AddAccessAllowedAce(acl, ACL_REVISION, FILE_ALL_ACCESS, creator)
        || !InitializeSecurityDescriptor(&descriptor, SECURITY_DESCRIPTOR_REVISION)
        || !SetSecurityDescriptorOwner(&descriptor, creator, FALSE)
        || !SetSecurityDescriptorDacl(&descriptor, TRUE, acl, FALSE)
        || !SetSecurityDescriptorControl(&descriptor, SE_DACL_PROTECTED, SE_DACL_PROTECTED))
        return failedNewCommit(result, winError("cannot establish creator-only DACL"));
    SECURITY_ATTRIBUTES attributes{sizeof(SECURITY_ATTRIBUTES), &descriptor, FALSE};

    WindowsHandle file;
    std::filesystem::path stage;
    for (int attempt = 0; attempt < 8; ++attempt) {
        stage = std::filesystem::path(path) / uniqueStagePath(target.filename());
        const auto diagnosticPath = (parent / stage.filename()).u8string();
        result.stagePath.assign(reinterpret_cast<const char*>(diagnosticPath.data()), diagnosticPath.size());
        file.value = CreateFileW(stage.wstring().c_str(), GENERIC_WRITE | DELETE | READ_CONTROL | FILE_READ_ATTRIBUTES,
            0, &attributes, CREATE_NEW, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
        if (file) break;
        const DWORD error = GetLastError();
        if (error != ERROR_FILE_EXISTS && error != ERROR_ALREADY_EXISTS)
            return failedNewCommit(result, winError("cannot create private stage", error));
    }
    if (!file) return failedNewCommit(result, "cannot create unique private stage");
    // Never reopen or remove a stage by its pathname. Failure cleanup applies
    // disposition to our exclusive handle, even if its name becomes stale.
    auto fail = [&](std::string detail) {
        FILE_DISPOSITION_INFO disposition{TRUE};
        if (!SetFileInformationByHandle(file.value, FileDispositionInfo, &disposition, sizeof(disposition)))
            detail += "; unable to retire private stage by handle";
        return failedNewCommit(result, std::move(detail));
    };
    BY_HANDLE_FILE_INFORMATION stageInfo{};
    if (!GetFileInformationByHandle(file.value, &stageInfo)
        || (stageInfo.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0
        || stageInfo.nNumberOfLinks != 1 || !creatorOnlyAcl(file.value, creator)
        || !fileNameInPinnedDirectory(file.value, stage.filename(), pinned)
        || !directoryStillSelected(parent, pinned))
        return fail("private stage security or directory identity could not be proven");
    if (faultInjected(PhysicalCommitFault::StageWrite)) return fail("fault-injected: stage write failure");
    std::size_t offset = 0;
    while (offset < content.size()) {
        const auto count = static_cast<DWORD>((std::min)(content.size() - offset, std::size_t{1u << 20}));
        DWORD written = 0;
        if (!WriteFile(file.value, content.data() + offset, count, &written, nullptr) || written == 0)
            return fail(winError("stage write failed"));
        offset += written;
    }
    if (faultInjected(PhysicalCommitFault::StageDurability) || !FlushFileBuffers(file.value))
        return fail("stage durability barrier failed");
    if (faultInjected(PhysicalCommitFault::Replace))
        return fail("fault-injected: create-only publication failure");
    if (!directoryStillSelected(parent, pinned) || !creatorOnlyAcl(file.value, creator)
        || !fileNameInPinnedDirectory(file.value, stage.filename(), pinned))
        return fail("directory/security changed before create-only publication");

    // Rename this exact open inode, same pinned directory, without replace.
    // Keep the handle until post-publication evidence is obtained.
    // FILE_RENAME_INFO supports a relative name with a directory handle.
    // If the filesystem/driver doesn't support it, fail rather than falling
    // back to a pathname which may have changed.
    if (name.size() > 32767) return fail("target filename too long");
    const auto bytes = name.size() * sizeof(wchar_t);
    std::vector<BYTE> renameBuffer(sizeof(FILE_RENAME_INFO) + bytes, 0);
    auto rename = reinterpret_cast<FILE_RENAME_INFO*>(renameBuffer.data());
    rename->ReplaceIfExists = FALSE;
    rename->RootDirectory = directory.value;
    rename->FileNameLength = static_cast<DWORD>(bytes);
    std::memcpy(rename->FileName, name.data(), bytes);
    if (!SetFileInformationByHandle(file.value, FileRenameInfo, rename,
                                    static_cast<DWORD>(renameBuffer.size()))) {
        const DWORD error = GetLastError();
        // A lost acknowledgement can hide a successful rename. Except for
        // an evidenced distinct local conflict, never dispose of the held
        // object: it may already be the published target.
        if ((error == ERROR_FILE_EXISTS || error == ERROR_ALREADY_EXISTS)
            && localNtfsCollisionProvider(directory.value, path, pinned)) {
            WindowsHandle existing{CreateFileW(targetPath.wstring().c_str(), FILE_READ_ATTRIBUTES,
                FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr)};
            BY_HANDLE_FILE_INFORMATION occupied{}, stillStage{};
            if (existing && GetFileInformationByHandle(existing.value, &occupied)
                && occupied.dwVolumeSerialNumber == pinned.dwVolumeSerialNumber
                && !sameHandleIdentity(occupied, stageInfo)
                && GetFileInformationByHandle(file.value, &stillStage)
                && sameHandleIdentity(stillStage, stageInfo) && stillStage.nNumberOfLinks == 1
                && creatorOnlyAcl(file.value, creator)
                && fileNameInPinnedDirectory(file.value, stage.filename(), pinned)
                && directoryStillSelected(parent, pinned))
                return fail(winError("atomic create-only target conflict", error));
        }
        return uncertainNewCommit(result, winError("create-only publication outcome unknown; retained recovery artifacts", error));
    }
    // Commit point crossed; never delete the resulting target or retry as a
    // fresh operation. Windows lacks general directory fsync; use the file
    // flush plus held-handle rename and directory/security readback.
    if (faultInjected(PhysicalCommitFault::PostCommitConfirmation))
        return uncertainNewCommit(result, "fault-injected: post-commit confirmation ambiguity");
    BY_HANDLE_FILE_INFORMATION after{};
    if (!FlushFileBuffers(file.value) || !GetFileInformationByHandle(file.value, &after)
        || !sameHandleIdentity(stageInfo, after) || !creatorOnlyAcl(file.value, creator)
        || !fileNameInPinnedDirectory(file.value, name, pinned)
        || !directoryStillSelected(parent, pinned) || !file.close())
        return uncertainNewCommit(result, "post-commit durability/security could not be proven");
    result.status = PhysicalCommitStatus::Committed;
    return result;
}

#else

struct PosixFd {
    int value{-1};
    ~PosixFd() { if (value >= 0) ::close(value); }
    explicit operator bool() const { return value >= 0; }
    bool close() {
        if (value < 0) return true;
        const int old = value;
        value = -1;
        return ::close(old) == 0;
    }
};

bool sameIdentity(const struct stat& a, const struct stat& b)
{
    return a.st_dev == b.st_dev && a.st_ino == b.st_ino;
}

bool privateFile(const struct stat& info)
{
    return S_ISREG(info.st_mode) && info.st_uid == ::geteuid()
        && (info.st_mode & 07777) == 0600;
}

bool trustedDirectory(const struct stat& info)
{
    // Group/other readable (including 0755) is safe for a private stage.
    // Write access for other identities makes the namespace untrustworthy.
    return S_ISDIR(info.st_mode) && info.st_uid == ::geteuid()
        && (info.st_mode & 0022) == 0;
}

bool directoryStillSelected(const std::filesystem::path& parent,
                            int directory, const struct stat& pinned)
{
    struct stat opened{}, selected{};
    return ::fstat(directory, &opened) == 0 && trustedDirectory(opened)
        && sameIdentity(opened, pinned) && ::lstat(parent.c_str(), &selected) == 0
        && trustedDirectory(selected) && sameIdentity(selected, pinned);
}

bool samePrivateName(int directory, const std::filesystem::path& name,
                     const struct stat& expected)
{
    struct stat entry{};
    return ::fstatat(directory, name.c_str(), &entry, AT_SYMLINK_NOFOLLOW) == 0
        && privateFile(entry) && sameIdentity(entry, expected);
}

// Known local kernel namespace semantics for collision classification only;
// fstatfs is not evidence of the backing device or power-loss durability.
bool localPosixCollisionProvider(int directory)
{
#if defined(__linux__)
    struct statfs info{};
    return ::fstatfs(directory, &info) == 0
        && (info.f_type == EXT4_SUPER_MAGIC || info.f_type == TMPFS_MAGIC);
#else
    (void)directory;
    return false;
#endif
}

PhysicalCommitResult secureCreateOnly(const std::filesystem::path& target, const std::string& content)
{
    PhysicalCommitResult result;
    const auto name = target.filename();
    if (name.empty() || name == "." || name == "..")
        return failedNewCommit(result, "invalid create-only filename");
    const auto parent = target.parent_path().empty() ? std::filesystem::path(".") : target.parent_path();
    PosixFd directory{::open(parent.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC | O_NOFOLLOW)};
    struct stat pinned{};
    if (!directory || ::fstat(directory.value, &pinned) != 0 || !trustedDirectory(pinned))
        return failedNewCommit(result, "create-only target directory must be creator-owned and not group/other-writable");
    // Known existing targets can be rejected without trying to publish.
    // linkat below independently enforces no-replace across all writers.
    struct stat initialTarget{};
    if (::fstatat(directory.value, name.c_str(), &initialTarget, AT_SYMLINK_NOFOLLOW) == 0)
        return failedNewCommit(result, "create-only target already exists");
    if (errno != ENOENT)
        return failedNewCommit(result, errnoText("cannot establish initial target availability"));

    // O_EXCL + 0600 from creation, never close then reopen by pathname.
    // The held directory fd anchors all namespace operations to one
    // trusted directory inode. Same-UID/privileged actors are trusted.
    PosixFd file;
    std::filesystem::path stage;
    for (int attempt = 0; attempt < 8; ++attempt) {
        stage = uniqueStagePath(name);
        result.stagePath = (parent / stage).string();
        file.value = ::openat(directory.value, stage.c_str(),
            O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC | O_NOFOLLOW, 0600);
        if (file) break;
        if (errno != EEXIST) return failedNewCommit(result, errnoText("cannot create private stage"));
    }
    if (!file) return failedNewCommit(result, "cannot create unique private stage");
    struct stat stageInfo{};
    if (::fstat(file.value, &stageInfo) != 0)
        return failedNewCommit(result, errnoText("cannot identify private stage; stage retained"));
    auto cleanup = [&]() {
        // Only unlink our stage entry, never someone else's substituted name.
        // Known trusted directory excludes other writers, and this is also
        // checked before each publish.
        struct stat current{}, opened{};
        return ::fstat(directory.value, &opened) == 0 && trustedDirectory(opened)
            && ::fstatat(directory.value, stage.c_str(), &current, AT_SYMLINK_NOFOLLOW) == 0
            && sameIdentity(current, stageInfo) && ::unlinkat(directory.value, stage.c_str(), 0) == 0;
    };
    auto fail = [&](std::string detail) {
        if (!cleanup()) detail += "; unable to retire the original private stage";
        return failedNewCommit(result, std::move(detail));
    };
    // 0600 is an explicit creator-only policy. It cannot add access to a
    // different identity even when the directory or source was more open.
    if (::fchmod(file.value, 0600) != 0 || ::fstat(file.value, &stageInfo) != 0
        || !privateFile(stageInfo) || stageInfo.st_nlink != 1
        || !samePrivateName(directory.value, stage, stageInfo)
        || !directoryStillSelected(parent, directory.value, pinned))
        return fail("private stage security or directory identity could not be proven");
    if (faultInjected(PhysicalCommitFault::StageWrite)) return fail("fault-injected: stage write failure");
    std::size_t offset = 0;
    while (offset < content.size()) {
        const auto count = (std::min)(content.size() - offset, std::size_t{1u << 20});
        const auto written = ::write(file.value, content.data() + offset, count);
        if (written < 0 && errno == EINTR) continue;
        if (written <= 0) return fail(errnoText("stage write failed"));
        offset += static_cast<std::size_t>(written);
    }
    if (faultInjected(PhysicalCommitFault::StageDurability) || ::fsync(file.value) != 0)
        return fail("stage durability barrier failed");
    if (faultInjected(PhysicalCommitFault::Replace))
        return fail("fault-injected: create-only publication failure");
    if (!directoryStillSelected(parent, directory.value, pinned)
        || !samePrivateName(directory.value, stage, stageInfo))
        return fail("directory/security changed before create-only publication");
    // Link in the anchored trusted directory; neither target nor source inode
    // can be replaced by this atomic create-only operation.
    if (::linkat(directory.value, stage.c_str(), directory.value, name.c_str(), 0) != 0) {
        const int error = errno;
        // A returned error is not proof the target was not created. Preserve
        // the publication/recovery artifacts unless a local conflict with
        // a distinct target and the original private stage is evidenced.
        if (error == EEXIST && localPosixCollisionProvider(directory.value)) {
            struct stat occupied{}, stillStage{};
            if (::fstatat(directory.value, name.c_str(), &occupied, AT_SYMLINK_NOFOLLOW) == 0
                && !sameIdentity(occupied, stageInfo)
                && ::fstat(file.value, &stillStage) == 0 && privateFile(stillStage)
                && sameIdentity(stillStage, stageInfo) && stillStage.st_nlink == 1
                && samePrivateName(directory.value, stage, stageInfo)
                && directoryStillSelected(parent, directory.value, pinned))
                return fail(std::string("atomic create-only target conflict: ") + std::strerror(error));
        }
        return uncertainNewCommit(result, std::string("create-only publication outcome unknown; retained recovery artifacts: ") + std::strerror(error));
    }
    // Publication crossed; do not remove/retry target on uncertainty.
    const bool retired = cleanup();
    if (!retired || faultInjected(PhysicalCommitFault::PostCommitConfirmation))
        return uncertainNewCommit(result, "post-commit stage retirement/confirmation ambiguous");
    if (!samePrivateName(directory.value, name, stageInfo) || ::fsync(file.value) != 0
        || ::fsync(directory.value) != 0 || !directoryStillSelected(parent, directory.value, pinned)
        || !file.close())
        return uncertainNewCommit(result, "post-commit durability/security could not be proven");
    result.status = PhysicalCommitStatus::Committed;
    return result;
}

#endif

}  // namespace

PhysicalCommitResult commitNewFileAtomically(const std::filesystem::path& target,
                                             const std::string& content)
{
    return secureCreateOnly(target, content);
}

}  // namespace huayan::infrastructure::storage
