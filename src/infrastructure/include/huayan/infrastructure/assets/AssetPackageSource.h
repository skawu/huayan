#pragma once

// 只读 AssetPackage Source 实现（infrastructure）。
//
// 分层（ADR-HY-012 / AT-03 最终整改）：
//   infrastructure 实现 application::assets::AssetPackageSource 端口；
//   Designer QRC Source 与测试内存桩在各自层实现同一端口。
//
// 本文件依赖 application 端口（允许：infrastructure 可依赖 application 的
// 接口和 DTO）。

#include <huayan/application/assets/AssetPackageQuery.h>

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::assets {

// 标准文件系统 Source：用于安装态目录、完整路径安全与符号链接逃逸测试。
class FileSystemAssetPackageSource final : public huayan::application::assets::AssetPackageSource {
public:
    explicit FileSystemAssetPackageSource(std::filesystem::path root)
        : root_(std::move(root))
    {
    }

    [[nodiscard]] const std::filesystem::path& root() const noexcept { return root_; }

    [[nodiscard]] std::vector<std::string> listFiles() const override
    {
        std::vector<std::string> out;
        if (!std::filesystem::is_directory(root_)) return out;
        for (const auto& entry : std::filesystem::recursive_directory_iterator(root_)) {
            if (!entry.is_regular_file()) continue;
            out.push_back(
                std::filesystem::relative(entry.path(), root_).generic_string());
        }
        std::sort(out.begin(), out.end());
        return out;
    }

    [[nodiscard]] std::optional<std::string> readFile(std::string_view relativePath) const override
    {
        const std::filesystem::path full = root_ / std::filesystem::path(std::string(relativePath));
        if (!std::filesystem::is_regular_file(full)) return std::nullopt;
        std::ifstream stream(full, std::ios::binary);
        if (!stream) return std::nullopt;
        std::ostringstream buffer;
        buffer << stream.rdbuf();
        return buffer.str();
    }

    [[nodiscard]] bool exists(std::string_view relativePath) const override
    {
        return std::filesystem::is_regular_file(
            root_ / std::filesystem::path(std::string(relativePath)));
    }

private:
    std::filesystem::path root_;
};

}  // namespace huayan::infrastructure::assets
