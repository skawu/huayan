#pragma once

#include <huayan/application/assets/AssetTypes.h>

#include <optional>
#include <string>
#include <string_view>
#include <vector>

// 应用层只读资产查询接口与 Source 端口（纯 C++，无 Qt / QML / filesystem）。
//
// 分层（ADR-HY-012 / AT-03 最终整改）：
//   application 拥有查询接口、Source 端口与只读投影持有；
//   infrastructure 实现 Source 与校验器，并依赖本层端口与 DTO；
//   Designer Qt adapter 装配 infrastructure + application。
//
// 本文件不得 include <huayan/infrastructure/**>。

namespace huayan::application::assets {

// 只读 AssetPackage Source 端口：由 infrastructure 实现具体来源
// （文件系统 / QRC / 测试内存桩），本层不关心字节从哪来。
struct AssetPackageSource {
    virtual ~AssetPackageSource() = default;

    // 枚举包内全部普通文件的相对路径。
    [[nodiscard]] virtual std::vector<std::string> listFiles() const = 0;
    // 按包内相对路径读取文件字节；不存在返回 nullopt。
    [[nodiscard]] virtual std::optional<std::string> readFile(std::string_view relativePath) const = 0;
    // 判断包内相对路径是否存在。
    [[nodiscard]] virtual bool exists(std::string_view relativePath) const = 0;
};

// 读取/校验选项（input DTO，属于应用层契约）。
struct AssetPackageReadOptions {
    bool requireDigest{true};                // 校验资源 sha256
    bool failOnUnlistedFile{true};           // 包内存在未登记普通文件 → 失败（必须实际生效）
    bool requireLicense{true};               // 资源条目必须登记 license 与 origin
    std::string expectCompatibility{"huayan-asset-1.0"};  // 兼容性契约
};

// 按 id（可选 version）从已加载投影查询；不拥有加载能力。
class AssetPackageQuery final {
public:
    void assign(AssetPackageProjection proj) noexcept { projection_ = std::move(proj); }

    [[nodiscard]] const AssetPackageProjection& projection() const noexcept { return projection_; }

    [[nodiscard]] bool ok() const noexcept
    {
        return projection_.errorCode == AssetLoadErrorCode::None
               && projection_.loadState == AssetLoadState::Ready;
    }

    [[nodiscard]] std::optional<AssetProjection> find(std::string_view id,
                                                      std::string_view version = "") const
    {
        for (const auto& [key, p] : projection_.assets) {
            if (p.id != id) continue;
            if (!version.empty() && p.version != version) continue;
            return p;
        }
        return std::nullopt;
    }

    [[nodiscard]] std::vector<AssetProjection> listByKind(AssetKind kind) const
    {
        std::vector<AssetProjection> out;
        for (const auto& [key, p] : projection_.assets) {
            if (p.kind == kind) out.push_back(p);
        }
        return out;
    }

    [[nodiscard]] std::vector<std::string> ids() const
    {
        std::vector<std::string> out;
        for (const auto& [key, p] : projection_.assets) out.push_back(p.id);
        return out;
    }

private:
    AssetPackageProjection projection_;
};

}  // namespace huayan::application::assets
