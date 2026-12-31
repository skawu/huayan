#pragma once

#include <huayan/application/engineering/IAssetRepository.h>

#include <filesystem>
#include <mutex>
#include <string>
#include <unordered_map>

namespace huayan::infrastructure::engineering {

class AssetRepository final : public application::engineering::IAssetRepository {
public:
    explicit AssetRepository(std::filesystem::path storageRoot);
    ~AssetRepository() override = default;

    [[nodiscard]] domain::engineering::EngineeringAsset createAsset(
        const domain::engineering::EngineeringAsset& asset) override;

    [[nodiscard]] domain::engineering::EngineeringAsset saveAsset(
        const domain::engineering::EngineeringAsset& asset,
        std::string_view baseVersion) override;

    [[nodiscard]] std::optional<domain::engineering::EngineeringAsset> getAsset(
        std::string_view assetId) const override;

    [[nodiscard]] std::vector<domain::engineering::EngineeringAsset> listAssets() const override;

    // ZT-123: inspect exact historical records under the existing repository
    // mutex; no acceptance/publish, no latest fallback, no filesystem writes.
    struct VersionImpact {
        std::string status;
        std::optional<domain::engineering::EngineeringAsset> oldRecord, proposedRecord;
        std::vector<domain::engineering::AssetValidationItem> risks;
        bool payloadChanged{false};
    };
    [[nodiscard]] VersionImpact inspectAssetVersions(std::string_view assetId,
        std::string_view oldVersion, std::string_view proposedVersion) const;

    [[nodiscard]] domain::engineering::AssetPackage createAssetPackage(
        const domain::engineering::AssetPackage& package) override;

    [[nodiscard]] domain::engineering::AssetPackage saveAssetPackage(
        const domain::engineering::AssetPackage& package,
        std::string_view baseVersion) override;

    [[nodiscard]] std::optional<domain::engineering::AssetPackage> getAssetPackage(
        std::string_view packageId) const override;

    [[nodiscard]] std::vector<domain::engineering::AssetPackage> listAssetPackages() const override;

    static std::string escapeJson(const std::string& value);
    static std::string unescapeJson(const std::string& value);

private:
    std::filesystem::path m_storageRoot;
    std::unordered_map<std::string, domain::engineering::EngineeringAsset> m_assets;
    std::unordered_map<std::string, domain::engineering::AssetPackage> m_packages;

    mutable std::mutex m_mutex;

    [[nodiscard]] std::filesystem::path assetDir(std::string_view assetId) const;
    [[nodiscard]] std::filesystem::path assetJsonPath(std::string_view assetId) const;
    [[nodiscard]] std::filesystem::path assetVersionPath(std::string_view assetId, std::string_view version) const;
    [[nodiscard]] std::filesystem::path packageDir(std::string_view packageId) const;
    [[nodiscard]] std::filesystem::path packageJsonPath(std::string_view packageId) const;
    [[nodiscard]] std::filesystem::path packageManifestPath(std::string_view packageId) const;

    void loadFromDisk();
    void flushAsset(const domain::engineering::EngineeringAsset& asset) const;
    void flushAssetVersion(const domain::engineering::EngineeringAsset& asset) const;
    void flushAssetPackage(const domain::engineering::AssetPackage& package) const;
    void atomicWrite(const std::filesystem::path& path, const std::string& content) const;

    static std::string serializeAsset(const domain::engineering::EngineeringAsset& asset);
    static domain::engineering::EngineeringAsset deserializeAsset(const std::string& json);
    static std::string serializeAssetPackage(const domain::engineering::AssetPackage& package);
    static domain::engineering::AssetPackage deserializeAssetPackage(const std::string& json);
    static std::string serializeManifest(const domain::engineering::AssetManifest& manifest);
};

}  // namespace huayan::infrastructure::engineering
