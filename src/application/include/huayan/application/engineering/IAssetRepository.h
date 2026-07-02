#pragma once

#include <huayan/domain/engineering/AssetModels.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

class IAssetRepository {
public:
    virtual ~IAssetRepository() = default;

    [[nodiscard]] virtual domain::engineering::EngineeringAsset createAsset(
        const domain::engineering::EngineeringAsset& asset) = 0;

    [[nodiscard]] virtual domain::engineering::EngineeringAsset saveAsset(
        const domain::engineering::EngineeringAsset& asset,
        std::string_view baseVersion) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::EngineeringAsset> getAsset(
        std::string_view assetId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::EngineeringAsset> listAssets() const = 0;

    [[nodiscard]] virtual domain::engineering::AssetPackage createAssetPackage(
        const domain::engineering::AssetPackage& package) = 0;

    [[nodiscard]] virtual domain::engineering::AssetPackage saveAssetPackage(
        const domain::engineering::AssetPackage& package,
        std::string_view baseVersion) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::AssetPackage> getAssetPackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::AssetPackage> listAssetPackages() const = 0;
};

}  // namespace huayan::application::engineering
