#pragma once

#include "hyphysicalpreflight.h"

#include <huayan/application/engineering/IAssetRepository.h>
#include <huayan/application/engineering/IAssetService.h>

#include <memory>
#include <string_view>

namespace huayan::service::engineeringasset {

class AssetServiceImpl final : public application::engineering::IAssetService {
public:
    explicit AssetServiceImpl(
        std::unique_ptr<application::engineering::IAssetRepository> repository,
        std::shared_ptr<const DevPhysicalPreflightContext> physical = {});

    ~AssetServiceImpl() override = default;

    AssetServiceImpl(const AssetServiceImpl&) = delete;
    AssetServiceImpl& operator=(const AssetServiceImpl&) = delete;

    domain::engineering::EngineeringAsset createAsset(
        std::string_view assetName,
        std::string_view assetType,
        std::string_view modelPayloadJson,
        std::string_view createdBy) override;

    domain::engineering::EngineeringAsset updateAsset(
        std::string_view assetId,
        std::string_view baseVersion,
        std::string_view modelPayloadJson,
        std::string_view updatedBy,
        std::string_view changeSummary) override;

    std::optional<domain::engineering::EngineeringAsset> getAsset(
        std::string_view assetId) const override;

    std::vector<domain::engineering::EngineeringAsset> listAssets() const override;

    domain::engineering::EngineeringAsset releaseAsset(
        std::string_view assetId,
        std::string_view baseVersion,
        std::string_view releasedBy) override;

    domain::engineering::EngineeringAsset deprecateAsset(
        std::string_view assetId,
        std::string_view baseVersion,
        std::string_view reason,
        std::string_view deprecatedBy) override;

    domain::engineering::AssetPackage createAssetPackage(
        std::string_view packageName,
        std::string_view packageType,
        const std::vector<domain::engineering::AssetManifestItem>& assetRefs,
        std::string_view createdBy) override;

    std::optional<domain::engineering::AssetPackage> getAssetPackage(
        std::string_view packageId) const override;

    std::vector<domain::engineering::AssetPackage> listAssetPackages() const override;

    domain::engineering::AssetPackageValidationResult validateAssetPackage(
        std::string_view packageId) const override;

    // Internal physical read-only DEV intent; a record validation never invokes it.
    [[nodiscard]] PhysicalPreflightResult preflightPhysicalAssetPackage(std::string_view opaqueGrantId) const noexcept;

    domain::engineering::AssetInstantiationResult instantiateAssetPackage(
        std::string_view packageId,
        std::string_view packageVersion,
        std::string_view targetProjectId,
        std::string_view requestedBy) const override;

private:
    std::unique_ptr<application::engineering::IAssetRepository> m_repository;
    std::shared_ptr<const DevPhysicalPreflightContext> m_physical;

    static std::string generateAssetId();
    static std::string generatePackageId();
    static std::string bumpPatchVersion(std::string_view version);
    static std::int64_t nowEpochSec();

    domain::engineering::AssetPackageValidationResult runPackageValidation(
        const domain::engineering::AssetPackage& package) const;
};

}  // namespace huayan::service::engineeringasset
