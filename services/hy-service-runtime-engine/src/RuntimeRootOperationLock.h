#pragma once

#include <filesystem>
#include <memory>
#include <string>

namespace huayan::infrastructure::runtime {

// S0 local operator transaction fence. All supported runtime-package commands
// acquire this ONE exclusive per-root OS lock before reading or mutating any
// Runtime state. Never unlink the lock file: inode replacement would split
// ownership into two independent locks. The handle releases on process exit.
class RuntimeRootOperationLock final {
public:
    RuntimeRootOperationLock(const RuntimeRootOperationLock&) = delete;
    RuntimeRootOperationLock& operator=(const RuntimeRootOperationLock&) = delete;
    RuntimeRootOperationLock(RuntimeRootOperationLock&&) = delete;
    RuntimeRootOperationLock& operator=(RuntimeRootOperationLock&&) = delete;

    // On failure, errorStatus is "runtime_root_busy" (normal contention)
    // or "runtime_root_lock_failed" (unsafe/unavailable filesystem). No
    // implicit retry, takeover, stale PID removal or process kill.
    static std::unique_ptr<RuntimeRootOperationLock> tryAcquire(
        const std::filesystem::path& runtimeRoot, std::string& errorStatus);

    ~RuntimeRootOperationLock();

private:
    RuntimeRootOperationLock() = default;

#ifdef _WIN32
    void* m_handle{nullptr}; // HANDLE; win32.h stays implementation-private.
#else
    int m_fd{-1};
#endif
};

} // namespace huayan::infrastructure::runtime
