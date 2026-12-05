#include "RuntimeStoreLock.h"

#include <system_error>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <fcntl.h>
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
    m_fd = ::open(m_lockPath.c_str(), O_CREAT | O_EXCL | O_RDWR, 0600);
    if (m_fd < 0) {
        m_error = "store root is already owned or lock file cannot be created";
        return;
    }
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
        std::error_code ignored;
        std::filesystem::remove(m_lockPath, ignored);
    }
#endif
}

} // namespace huayan::infrastructure::runtime
