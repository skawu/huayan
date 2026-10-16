#pragma once

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <string>

namespace huayan::infrastructure::runtime {

// Read one site-local, already-persisted Runtime record. Existing state files
// are untrusted input: a stat-only size check is insufficient if a file grows
// while being read. Reject symlinks, unreadable records and excessive *actual*
// bytes. The caller owns the record-specific limit and recovery semantics.
// This helper does not authorize activation, environment selection or writes.
inline std::optional<std::string> readBoundedPersistentState(
    const std::filesystem::path& path, std::uintmax_t maxBytes)
{
    std::error_code ec;
    if (!std::filesystem::is_regular_file(path, ec) || ec
        || std::filesystem::is_symlink(path, ec) || ec)
        return std::nullopt;

    const auto initialSize = std::filesystem::file_size(path, ec);
    if (ec || initialSize > maxBytes)
        return std::nullopt;

    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;

    std::string bytes;
    bytes.reserve(static_cast<std::size_t>(initialSize));
    std::array<char, 8192> chunk{};
    for (;;) {
        in.read(chunk.data(), static_cast<std::streamsize>(chunk.size()));
        const auto read = in.gcount();
        if (read > 0) {
            if (static_cast<std::uintmax_t>(read) > maxBytes - bytes.size())
                return std::nullopt;
            bytes.append(chunk.data(), static_cast<std::size_t>(read));
        }
        if (in.eof()) break;
        if (!in) return std::nullopt;
    }
    return bytes;
}

} // namespace huayan::infrastructure::runtime
