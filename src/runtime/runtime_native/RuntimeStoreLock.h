#pragma once

#include <filesystem>
#include <string>

namespace huayan::infrastructure::runtime {

/// Exclusive, fail-closed lock for one durable Runtime store root.
/// A second live process (or a second lock in the same process) is rejected;
/// Windows uses an exclusive, delete-on-close file handle. POSIX uses a
/// persistent, version-marked regular file with an OS-owned advisory lock.
/// A live lock is never stolen; legacy or unrecognized lock files fail closed.
class RuntimeStoreLock final {
public:
    explicit RuntimeStoreLock(std::filesystem::path root);
    ~RuntimeStoreLock();

    RuntimeStoreLock(const RuntimeStoreLock&) = delete;
    RuntimeStoreLock& operator=(const RuntimeStoreLock&) = delete;
    RuntimeStoreLock(RuntimeStoreLock&&) = delete;
    RuntimeStoreLock& operator=(RuntimeStoreLock&&) = delete;

    [[nodiscard]] bool locked() const noexcept { return m_locked; }
    [[nodiscard]] const std::string& error() const noexcept { return m_error; }

private:
    std::filesystem::path m_lockPath;
    bool m_locked{false};
    std::string m_error;
#ifdef _WIN32
    void* m_handle{nullptr};
#else
    int m_fd{-1};
#endif
};

} // namespace huayan::infrastructure::runtime
