#pragma once

#include <huayan/infrastructure/assets/AssetPackageReader.h>

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

// 应用层只读资产查询接口（纯 C++，无 Qt / 无文件系统）。
//
// 职责：
//   - 把基础设施层（installation-state AssetPackage）的读取与校验封装为
//     稳定、只读、可查询的投影；
//   - 不暴露模型对象类型、方法、状态机、现场 Tag 或工程实例；
//   - 提供按 id/version 查询、错误分类、状态合成所需元数据的只读访问。
//
// 资源字节由调用方（Qt qrc 适配器）注入，本层不接触磁盘或 qrc。

namespace huayan::application::assets {

class AssetPackageQuery final {
public:
    explicit AssetPackageQuery(std::string packageRootQrcPrefix = ":/assets/primitives/industrial-assets")
        : packageRootQrcPrefix_(std::move(packageRootQrcPrefix))
    {
    }

    // 加载并校验一个位于 qrc 前缀下的包（packageRoot 指向含 catalog.json 的目录）。
    // resourceBytes 由调用方提供（通常从 QResource 读取）。
    void load(std::string_view packageId,
              std::string_view packageVersion,
              std::string_view catalogJson,
              huayan::infrastructure::assets::ResourceBytesProvider resourceBytes,
              const huayan::infrastructure::assets::AssetPackageReadOptions& options = {})
    {
        projection_ = huayan::infrastructure::assets::readAssetPackage(
            packageId, packageVersion, catalogJson, std::move(resourceBytes), options);
    }

    [[nodiscard]] const huayan::infrastructure::assets::AssetPackageProjection& projection() const noexcept { return projection_; }

    [[nodiscard]] bool ok() const noexcept
    {
        return projection_.errorCode == huayan::infrastructure::assets::AssetLoadErrorCode::None
               && projection_.loadState == huayan::infrastructure::assets::AssetLoadState::Ready;
    }

    // 按 id（可选 version）查询只读投影。
    [[nodiscard]] std::optional<huayan::infrastructure::assets::AssetProjection> find(std::string_view id,
                                                      std::string_view version = "") const
    {
        for (const auto& [key, p] : projection_.assets) {
            if (p.id != id) continue;
            if (!version.empty() && p.version != version) continue;
            return p;
        }
        return std::nullopt;
    }

    [[nodiscard]] std::vector<huayan::infrastructure::assets::AssetProjection> listByKind(huayan::infrastructure::assets::AssetKind kind) const
    {
        std::vector<huayan::infrastructure::assets::AssetProjection> out;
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
    std::string packageRootQrcPrefix_;
    huayan::infrastructure::assets::AssetPackageProjection projection_;
};

}  // namespace huayan::application::assets
