#include "RuntimeStoreLock.h"

#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <cerrno>
#include <chrono>
#include <cstring>
#include <thread>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

namespace huayan::infrastructure::runtime {

RuntimeStoreLock::RuntimeStoreLock(std::filesystem::path root)
    : m_lockPath(root / "store.lock")
{
    std::error_code ec;
    if (root.empty()) {
        m_error = "empty runtime store root";
        return;
    }
    if (!std::filesystem::exists(root, ec)) {
        std::filesystem::create_directories(root, ec);
    }
    if (ec) {
        m_error = "create runtime store root: " + ec.message();
        return;
    }

#ifdef _WIN32
    HANDLE handle = ::CreateFileW(
        m_lockPath.wstring().c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        CREATE_NEW,
        FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
        nullptr);
    if (handle == INVALID_HANDLE_VALUE) {
        m_error = "store root is already owned or lock file cannot be created: "
            + std::to_string(::GetLastError());
        return;
    }
    m_handle = handle;
    m_locked = true;
#else
    // Keep the same name so a legacy O_EXCL writer cannot enter a new store.
    // Do not treat a legacy empty file as unlocked: its owner may still be live.
    constexpr char marker[] = "huayan-runtime-store-lock:flock-v1\n";
    constexpr auto markerSize = sizeof(marker) - 1;
    constexpr int flags = O_RDWR | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK;
    int fd = ::open(m_lockPath.c_str(), flags | O_CREAT | O_EXCL, 0600);
    const bool created = fd >= 0;
    if (!created && errno == EEXIST) {
        fd = ::open(m_lockPath.c_str(), flags);
    }
    if (fd < 0) {
        m_error = "cannot open runtime store lock";
        return;
    }
    // All failures close only this descriptor; never unlink a lock pathname.
    const auto reject = [&](const char* reason) {
        ::close(fd);
        m_error = reason;
    };
    using RuntimeLockFileStat = struct stat;
    RuntimeLockFileStat info{};
    if (::fstat(fd, &info) != 0 || !S_ISREG(info.st_mode) || info.st_nlink != 1) {
        reject("runtime store lock is not a single-link regular file");
        return;
    }
    // Only the exclusive file creator may wait briefly: another new process
    // could open the not-yet-initialized file and hold flock while rejecting it.
    // Established stores keep the original immediate contention rejection.
    bool acquired = false;
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(250);
    do {
        if (::flock(fd, LOCK_EX | LOCK_NB) == 0) {
            acquired = true;
            break;
        }
        if (!created || (errno != EWOULDBLOCK && errno != EAGAIN && errno != EINTR))
            break;
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    } while (std::chrono::steady_clock::now() < deadline);
    if (!acquired) {
        reject("runtime store root is already owned or locking failed");
        return;
    }
    // A trusted store directory must not be externally renamed or modified while
    // in use. Check the opened inode still names the expected lock file.
    RuntimeLockFileStat named{};
    if (::lstat(m_lockPath.c_str(), &named) != 0 || !S_ISREG(named.st_mode)
        || named.st_dev != info.st_dev || named.st_ino != info.st_ino
        || named.st_nlink != 1) {
        reject("runtime store lock identity changed");
        return;
    }
    if (created) {
        if (::pwrite(fd, marker, markerSize, 0) != static_cast<ssize_t>(markerSize)
            || ::fsync(fd) != 0) {
            reject("cannot initialize runtime store lock marker");
            return;
        }
    } else {
        char bytes[sizeof(marker)]{};
        // Read one extra byte: a prefix match must not admit a different format.
        const auto count = ::pread(fd, bytes, sizeof(bytes), 0);
        if (count != static_cast<ssize_t>(markerSize)
            || std::memcmp(bytes, marker, markerSize) != 0) {
            reject("legacy or unrecognized runtime store lock; operator verification required");
            return;
        }
    }
    m_fd = fd;
    m_locked = true;
#endif
}

RuntimeStoreLock::~RuntimeStoreLock()
{
#ifdef _WIN32
    if (m_handle != nullptr) {
        ::CloseHandle(static_cast<HANDLE>(m_handle));
        m_handle = nullptr;
    }
#else
    if (m_fd >= 0) {
        ::close(m_fd);
        m_fd = -1;
        // Closing releases flock. Keep the inode: unlinking can split ownership.
    }
#endif
}

} // namespace huayan::infrastructure::runtime
