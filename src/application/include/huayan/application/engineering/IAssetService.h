#pragma once

#include <huayan/domain/engineering/AssetModels.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

class IAssetService {
public:
    virtual ~IAssetService() = default;

    [[nodiscard]] virtual domain::engineering::EngineeringAsset createAsset(
        std::string_view assetName,
        std::string_view assetType,
        std::string_view modelPayloadJson,
        std::string_view createdBy) = 0;

    [[nodiscard]] virtual domain::engineering::EngineeringAsset updateAsset(
        std::string_view assetId,
        std::string_view baseVersion,
        std::string_view modelPayloadJson,
        std::string_view updatedBy,
        std::string_view changeSummary) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::EngineeringAsset> getAsset(
        std::string_view assetId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::EngineeringAsset> listAssets() const = 0;

    [[nodiscard]] virtual domain::engineering::EngineeringAsset releaseAsset(
        std::string_view assetId,
        std::string_view baseVersion,
        std::string_view releasedBy) = 0;

    [[nodiscard]] virtual domain::engineering::EngineeringAsset deprecateAsset(
        std::string_view assetId,
        std::string_view baseVersion,
        std::string_view reason,
        std::string_view deprecatedBy) = 0;

    [[nodiscard]] virtual domain::engineering::AssetPackage createAssetPackage(
        std::string_view packageName,
        std::string_view packageType,
        const std::vector<domain::engineering::AssetManifestItem>& assetRefs,
        std::string_view createdBy) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::AssetPackage> getAssetPackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::AssetPackage> listAssetPackages() const = 0;

    [[nodiscard]] virtual domain::engineering::AssetPackageValidationResult validateAssetPackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual domain::engineering::AssetInstantiationResult instantiateAssetPackage(
        std::string_view packageId,
        std::string_view packageVersion,
        std::string_view targetProjectId,
        std::string_view requestedBy) const = 0;
};

}  // namespace huayan::application::engineering
