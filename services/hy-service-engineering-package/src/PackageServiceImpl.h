#pragma once

#include <huayan/application/engineering/IPackageService.h>
#include <huayan/application/engineering/IPackageRepository.h>

#include <memory>
#include <string_view>

namespace huayan::service::engineeringpackage {

class PackageServiceImpl final : public application::engineering::IPackageService {
public:
    PackageServiceImpl(
        std::unique_ptr<application::engineering::IPackageRepository> repository,
        std::unique_ptr<application::engineering::IProjectServiceClient> projectClient,
        std::unique_ptr<application::engineering::IAssetServiceClient> assetClient);

    ~PackageServiceImpl() override = default;

    PackageServiceImpl(const PackageServiceImpl&) = delete;
    PackageServiceImpl& operator=(const PackageServiceImpl&) = delete;

    // ── IPackageService ────────────────────────────────────

    domain::engineering::PackageBuildResult buildRuntimePackage(
        std::string_view snapshotId,
        std::string_view idempotencyKey,
        std::string_view createdBy) override;

    std::optional<domain::engineering::RuntimePackage> getRuntimePackage(
        std::string_view packageId) const override;

    std::vector<domain::engineering::RuntimePackage> listRuntimePackages() const override;

    domain::engineering::PackageValidationResult validateRuntimePackage(
        std::string_view packageId) const override;

    domain::engineering::PackageExportResult exportRuntimePackage(
        std::string_view packageId,
        std::string_view exportPath,
        std::string_view exportedBy) override;

    domain::engineering::RuntimePackage archiveRuntimePackage(
        std::string_view packageId,
        std::string_view baseVersion,
        std::string_view archivedBy) override;

private:
    std::unique_ptr<application::engineering::IPackageRepository> m_repository;
    std::unique_ptr<application::engineering::IProjectServiceClient> m_projectClient;
    std::unique_ptr<application::engineering::IAssetServiceClient> m_assetClient;

    static std::string generatePackageId();
    static std::string generateBuildId();
    static std::string computeContentHash(const std::string& data);
    static std::string bumpPatchVersion(std::string_view version);
    static std::int64_t nowEpochSec();

    domain::engineering::PackageValidationResult runValidation(
        const domain::engineering::RuntimePackage& pkg) const;

    std::string buildModelBundleJson(
        const domain::engineering::ProjectSnapshot& snapshot) const;
};

}  // namespace huayan::service::engineeringpackage
