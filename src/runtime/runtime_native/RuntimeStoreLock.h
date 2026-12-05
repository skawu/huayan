#pragma once

#include <filesystem>
#include <string>

namespace huayan::infrastructure::runtime {

/// Exclusive, fail-closed lock for one durable Runtime store root.
/// A second live process (or a second lock in the same process) is rejected;
/// stale locks are never stolen. The lock file is removed by the OS/process
/// on release, so a crashed writer leaves the root blocked until an operator
/// explicitly clears it.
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
