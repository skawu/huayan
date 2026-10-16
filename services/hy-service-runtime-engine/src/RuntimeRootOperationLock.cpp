#include "RuntimeRootOperationLock.h"

#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <cerrno>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace huayan::infrastructure::runtime {
namespace {

constexpr auto kLockFile = ".runtime-package-operation.lock";

} // namespace

std::unique_ptr<RuntimeRootOperationLock>
RuntimeRootOperationLock::tryAcquire(
    const std::filesystem::path& runtimeRoot, std::string& errorStatus)
{
    errorStatus = "runtime_root_lock_failed";
    if (runtimeRoot.empty()) return {};

    // Create only the containing directory before the lock exists; no package,
    // binding or activation state is observed or modified before acquisition.
    // canonical() resolves aliases and symlinked roots to the same lock inode.
    std::error_code ec;
    std::filesystem::create_directories(runtimeRoot, ec);
    if (ec) return {};
    const auto root = std::filesystem::canonical(runtimeRoot, ec);
    if (ec || !std::filesystem::is_directory(root, ec) || ec) return {};
    const auto path = root / kLockFile;

#ifdef _WIN32
    const HANDLE file = CreateFileW(path.wstring().c_str(),
        GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT,
        nullptr);
    if (file == INVALID_HANDLE_VALUE) return {};

    // Never follow a substituted lock-file symlink/junction. A second inode
    // would let two independent Runtime writers think they own the same root.
    const DWORD attributes = GetFileAttributesW(path.wstring().c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES
        || (attributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY))) {
        CloseHandle(file);
        return {};
    }
    OVERLAPPED offset{};
    if (!LockFileEx(file, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY,
                    0, MAXDWORD, MAXDWORD, &offset)) {
        const DWORD error = GetLastError();
        CloseHandle(file);
        if (error == ERROR_LOCK_VIOLATION || error == ERROR_IO_PENDING)
            errorStatus = "runtime_root_busy";
        return {};
    }
    auto lock = std::unique_ptr<RuntimeRootOperationLock>(
        new RuntimeRootOperationLock());
    lock->m_handle = file;
#else
    int flags = O_CREAT | O_RDWR;
#ifdef O_CLOEXEC
    flags |= O_CLOEXEC;
#endif
#ifdef O_NOFOLLOW
    flags |= O_NOFOLLOW;
#endif
    const int fd = ::open(path.c_str(), flags, 0600);
    if (fd < 0) return {};
    struct stat info{};
    if (::fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_nlink != 1) {
        ::close(fd);
        return {};
    }
    if (::flock(fd, LOCK_EX | LOCK_NB) != 0) {
        const int error = errno;
        ::close(fd);
        if (error == EWOULDBLOCK || error == EAGAIN)
            errorStatus = "runtime_root_busy";
        return {};
    }
    auto lock = std::unique_ptr<RuntimeRootOperationLock>(
        new RuntimeRootOperationLock());
    lock->m_fd = fd;
#endif
    errorStatus.clear();
    return lock;
}

RuntimeRootOperationLock::~RuntimeRootOperationLock()
{
#ifdef _WIN32
    if (m_handle) {
        const HANDLE handle = static_cast<HANDLE>(m_handle);
        OVERLAPPED offset{};
        UnlockFileEx(handle, 0, MAXDWORD, MAXDWORD, &offset);
        CloseHandle(handle);
    }
#else
    if (m_fd >= 0) {
        ::flock(m_fd, LOCK_UN);
        ::close(m_fd);
    }
#endif
}

} // namespace huayan::infrastructure::runtime
