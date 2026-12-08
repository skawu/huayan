#pragma once
#include <filesystem>
#include <system_error>
#include <utility>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__linux__)
#include <cerrno>
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif
namespace huayan::infrastructure::runtime {
inline std::error_code renameDirectoryNoReplace(const std::filesystem::path& from,
                                                const std::filesystem::path& to)
{
#ifdef _WIN32
    if (::MoveFileExW(from.c_str(), to.c_str(), 0)) return {};
    return {static_cast<int>(::GetLastError()), std::system_category()};
#elif defined(__linux__) && defined(SYS_renameat2)
    constexpr unsigned int noReplace = 1;
    if (::syscall(SYS_renameat2, AT_FDCWD, from.c_str(), AT_FDCWD, to.c_str(), noReplace) == 0)
        return {};
    return {errno, std::generic_category()};
#else
    return std::make_error_code(std::errc::operation_not_supported);
#endif
}
class OwnedPackageStage final {
public:
    explicit OwnedPackageStage(std::filesystem::path path, std::error_code& ec)
        : m_path(std::move(path))
    {
        m_owned = std::filesystem::create_directory(m_path, ec);
        if (!m_owned && !ec) ec = std::make_error_code(std::errc::file_exists);
    }
    ~OwnedPackageStage() noexcept
    {
        if (m_owned) {
            std::error_code ignored;
            std::filesystem::remove_all(m_path, ignored);
        }
    }
    OwnedPackageStage(const OwnedPackageStage&) = delete;
    OwnedPackageStage& operator=(const OwnedPackageStage&) = delete;
    void release() noexcept { m_owned = false; }
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return m_path; }
private:
    std::filesystem::path m_path;
    bool m_owned{false};
};
} // namespace huayan::infrastructure::runtime
