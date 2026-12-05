#pragma once

#include <huayan/domain/engineering/AssetModels.h>
#include <huayan/domain/engineering/ModelValidationResult.h>
#include <huayan/domain/engineering/PackageModels.h>
#include <huayan/domain/engineering/ProjectSnapshot.h>

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::service::engineeringpackage {
struct ReleaseApprovalRecord;  // defined in ReleaseAuthority.h
}

namespace huayan::application::engineering {

/// 工程模型服务客户端抽象
class IProjectServiceClient {
public:
    virtual ~IProjectServiceClient() = default;

    [[nodiscard]] virtual domain::engineering::ProjectSnapshot getSnapshot(
        std::string_view snapshotId) const = 0;

    [[nodiscard]] virtual domain::engineering::ModelValidationResult validateProject(
        std::string_view projectId) const = 0;
};

/// 工程资产服务客户端抽象
class IAssetServiceClient {
public:
    virtual ~IAssetServiceClient() = default;

    [[nodiscard]] virtual std::optional<domain::engineering::EngineeringAsset> getAsset(
        std::string_view assetId) const = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::AssetPackage> getAssetPackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual domain::engineering::AssetPackageValidationResult validateAssetPackage(
        std::string_view packageId) const = 0;
};

/// 发布包服务接口
class IPackageService {
public:
    virtual ~IPackageService() = default;

    [[nodiscard]] virtual domain::engineering::PackageBuildResult buildRuntimePackage(
        std::string_view snapshotId,
        std::string_view idempotencyKey,
        std::string_view createdBy) = 0;

    // P0-D (B.5): produce a formal RuntimePackage from the canonical project source
    // in memory, persisting a RuntimePackage record with the native #2966 packageDigest.
    // B1 (P0-G): the release is authorized only by an explicit, attributable approval
    // record (approver / decision / policy / timestamp) — never auto-approved.
    [[nodiscard]] virtual domain::engineering::PackageBuildResult buildFormalRuntimePackage(
        std::string_view canonicalSourceJson,
        std::string_view outputDir,
        const huayan::service::engineeringpackage::ReleaseApprovalRecord& approval) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::RuntimePackage> getRuntimePackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::RuntimePackage> listRuntimePackages() const = 0;

    [[nodiscard]] virtual domain::engineering::PackageValidationResult validateRuntimePackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual domain::engineering::PackageExportResult exportRuntimePackage(
        std::string_view packageId,
        std::string_view exportPath,
        std::string_view exportedBy) = 0;

    [[nodiscard]] virtual domain::engineering::RuntimePackage archiveRuntimePackage(
        std::string_view packageId,
        std::string_view baseVersion,
        std::string_view archivedBy) = 0;
};

}  // namespace huayan::application::engineering
