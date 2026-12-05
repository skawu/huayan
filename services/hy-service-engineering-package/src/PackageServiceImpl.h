#pragma once

#include <huayan/application/engineering/IPackageService.h>
#include <huayan/application/engineering/IPackageRepository.h>

#include "FormalRuntimePackageProducer.h"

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

    // P0-D (B.5): production entry point for the conforming formal RuntimePackage
    // Producer. Supplies the canonical project source in memory (as the release
    // command already holds it) and persists a RuntimePackage record whose
    // packageDigest is the native #2966 digest accepted by the independent Runtime.
    // This is wired into the production service, not only under HUAYAN_BUILD_TESTS.
    // B1 (P0-G): a caller-supplied ReleaseApprovalRecord is only a LABEL, not an
    // authorization. This interface method is a deliberate fail-closed gate; the
    // positive publish flow must supply a bundle signed by the controlled signer.
    domain::engineering::PackageBuildResult buildFormalRuntimePackage(
        std::string_view canonicalSourceJson,
        std::string_view outputDir,
        const ReleaseApprovalRecord& approval) override;

    // B1 positive flow: consume a release bundle produced by the CONTROLLED SIGNER
    // (verify-only here; this service never loads a signing private key). The signed
    // revision/approval facts are re-verified by the Producer's freeze() and by the
    // independent native RuntimePackageAdmission before the package is persisted.
    // Non-virtual extension: the frozen IPackageService contract stays unchanged.
    domain::engineering::PackageBuildResult buildFormalRuntimePackageFromSignedBundle(
        std::string_view canonicalSourceJson,
        std::string_view outputDir,
        const ReleaseAuthorityBundle& bundle);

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

    FormalRuntimePackageProducer m_formalProducer;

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
