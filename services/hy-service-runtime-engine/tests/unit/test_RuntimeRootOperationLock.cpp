#include "RuntimeRootOperationLock.h"

#include <filesystem>
#include <iostream>
#include <iterator>
#include <memory>
#include <string>
#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#else
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

using huayan::infrastructure::runtime::RuntimeRootOperationLock;
namespace fs = std::filesystem;

namespace {

int g_failed = 0;
void check(bool condition, const char* what)
{
    if (!condition) {
        ++g_failed;
        std::cerr << "FAIL: " << what << '\n';
    }
}

int probeLock(const fs::path& root)
{
    std::string status;
    auto lock = RuntimeRootOperationLock::tryAcquire(root, status);
    if (lock) return 0;
    return status == "runtime_root_busy" ? 4 : 5;
}

#ifdef _WIN32
// A separate process must independently open the lock; tests must not rely
// only on two objects in one process (which cannot prove process isolation).
int probeChild(const fs::path& root)
{
    wchar_t executable[32768]{};
    const DWORD size = GetModuleFileNameW(
        nullptr, executable, static_cast<DWORD>(std::size(executable)));
    if (size == 0 || size >= std::size(executable)) return -1;
    std::wstring command = L"\"";
    command += executable;
    command += L"\" --probe \"";
    command += root.wstring();
    command += L"\"";

    STARTUPINFOW startup{};
    startup.cb = sizeof(startup);
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(executable, command.data(), nullptr, nullptr, FALSE,
                        CREATE_NO_WINDOW, nullptr, nullptr, &startup, &process))
        return -1;
    const DWORD waited = WaitForSingleObject(process.hProcess, 10000);
    DWORD exitCode = 0;
    const bool ok = waited == WAIT_OBJECT_0
        && GetExitCodeProcess(process.hProcess, &exitCode) != 0;
    if (waited == WAIT_TIMEOUT) TerminateProcess(process.hProcess, 9);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
    return ok ? static_cast<int>(exitCode) : -1;
}
#else
int probeChild(const fs::path& root)
{
    const pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        // fork() creates a distinct process. tryAcquire() opens a distinct
        // file description and must fail even though the inherited parent
        // descriptor remains open. _exit models process death/release.
        _exit(probeLock(root));
    }
    int status = 0;
    if (waitpid(pid, &status, 0) != pid || !WIFEXITED(status))
        return -1;
    return WEXITSTATUS(status);
}
#endif

int run()
{
#ifdef _WIN32
    const auto pid = GetCurrentProcessId();
#else
    const auto pid = static_cast<unsigned long>(getpid());
#endif
    const auto root = fs::temp_directory_path()
        / ("huayan-s0-root-exclusive-" + std::to_string(pid));
    const auto other = fs::temp_directory_path()
        / ("huayan-s0-root-independent-" + std::to_string(pid));
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::remove_all(other, ec);
    fs::create_directories(root / "alias", ec);

    std::string status;
    auto first = RuntimeRootOperationLock::tryAcquire(root, status);
    check(static_cast<bool>(first) && status.empty(),
          "first process acquires root lock");
    check(fs::exists(root / ".runtime-package-operation.lock"),
          "lock file is a stable root-local inode");

    auto same = RuntimeRootOperationLock::tryAcquire(root, status);
    check(!same && status == "runtime_root_busy",
          "second independent handle to same root fails immediately");

    auto alias = RuntimeRootOperationLock::tryAcquire(root / "alias" / "..", status);
    check(!alias && status == "runtime_root_busy",
          "canonical path aliases cannot split one-root ownership");

    check(probeChild(root) == 4,
          "second OS process fails closed while first process holds lock");

    auto independent = RuntimeRootOperationLock::tryAcquire(other, status);
    check(static_cast<bool>(independent),
          "unrelated root can be operated independently");
    check(probeChild(other) == 4,
          "unrelated root is also protected from a second process");

    independent.reset();
    check(probeChild(other) == 0,
          "independent root lock is released when owning handle exits");

    first.reset();
    check(fs::exists(root / ".runtime-package-operation.lock"),
          "unlock does not delete/recreate stable inode");
    check(probeChild(root) == 0,
          "another process can acquire after previous lock release");

    auto again = RuntimeRootOperationLock::tryAcquire(root, status);
    check(static_cast<bool>(again),
          "root is reacquirable after competing processes exit");
    again.reset();

    // Unsafe alternate lock files must be rejected; never follow symlinks.
    const auto badRoot = fs::temp_directory_path()
        / ("huayan-s0-root-bad-lock-" + std::to_string(pid));
    fs::remove_all(badRoot, ec);
    fs::create_directories(badRoot, ec);
    const auto link = badRoot / ".runtime-package-operation.lock";
    ec.clear();
    fs::create_symlink(root / ".runtime-package-operation.lock", link, ec);
    if (!ec) {
        auto unsafe = RuntimeRootOperationLock::tryAcquire(badRoot, status);
        check(!unsafe && status == "runtime_root_lock_failed",
              "symlink lock file is rejected rather than followed");
    } // Windows without link privilege cannot create this fixture.
    fs::remove_all(root, ec);
    fs::remove_all(other, ec);
    fs::remove_all(badRoot, ec);
    std::cout << "RuntimeRootOperationLock: " << g_failed
              << " failures\n";
    return g_failed == 0 ? 0 : 1;
}

} // namespace

int main(int argc, char** argv)
{
#ifdef _WIN32
    // Always use the ordinary cross-toolchain main() entry. The Windows
    // process argument encoding is obtained directly from the Unicode OS
    // command line, just like the production Runtime operator.
    int wideArgc = 0;
    LPWSTR* wideArgs = CommandLineToArgvW(GetCommandLineW(), &wideArgc);
    if (!wideArgs) return 5;
    const bool probe = wideArgc == 3 && std::wstring(wideArgs[1]) == L"--probe";
    const fs::path root = probe ? fs::path(wideArgs[2]) : fs::path{};
    LocalFree(wideArgs);
    if (probe) return probeLock(root);
#else
    if (argc == 3 && std::string(argv[1]) == "--probe")
        return probeLock(fs::path(argv[2]));
#endif
    return run();
}
