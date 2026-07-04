#pragma once

#include <huayan/domain/engineering/DeploymentModels.h>
#include <huayan/domain/engineering/AssetModels.h>  // for EngineeringAsset
#include <huayan/domain/engineering/PackageModels.h> // for RuntimePackage

#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

/// 发布包服务客户端抽象
class IPackageServiceClient {
public:
    virtual ~IPackageServiceClient() = default;

    [[nodiscard]] virtual std::optional<domain::engineering::RuntimePackage> getRuntimePackage(
        std::string_view packageId) const = 0;

    [[nodiscard]] virtual domain::engineering::PackageValidationResult validateRuntimePackage(
        std::string_view packageId) const = 0;
};

/// 部署执行适配器抽象
class IDeploymentExecutor {
public:
    virtual ~IDeploymentExecutor() = default;

    /// 执行单个部署步骤，返回步骤记录
    [[nodiscard]] virtual domain::engineering::DeploymentStepRecord executeStep(
        const domain::engineering::DeploymentStep& step) const = 0;
};

/// 部署编排服务接口
class IDeploymentService {
public:
    virtual ~IDeploymentService() = default;

    // ── DeploymentProfile ─────────────────────────────────

    [[nodiscard]] virtual domain::engineering::DeploymentProfile createDeploymentProfile(
        const domain::engineering::CreateDeploymentProfileRequest& request) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentProfile> getDeploymentProfile(
        std::string_view profileId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::DeploymentProfile> listDeploymentProfiles() const = 0;

    // ── DeploymentPlan ────────────────────────────────────

    [[nodiscard]] virtual domain::engineering::DeploymentPlan createDeploymentPlan(
        const domain::engineering::CreateDeploymentPlanRequest& request) = 0;

    [[nodiscard]] virtual domain::engineering::DeploymentValidationResult validateDeploymentPlan(
        std::string_view planId) const = 0;

    [[nodiscard]] virtual domain::engineering::DeploymentRecord executeDeploymentPlan(
        const domain::engineering::ExecuteDeploymentPlanRequest& request) = 0;

    [[nodiscard]] virtual domain::engineering::RollbackRecord rollbackDeployment(
        const domain::engineering::RollbackDeploymentRequest& request) = 0;

    // ── DeploymentRecord ──────────────────────────────────

    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentRecord> getDeploymentRecord(
        std::string_view deploymentId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::DeploymentRecord> listDeploymentRecords() const = 0;

    // ── Status & Instances ────────────────────────────────

    [[nodiscard]] virtual domain::engineering::DeploymentStatus getDeploymentStatus(
        std::string_view deploymentId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::ServiceInstance> listServiceInstances(
        const domain::engineering::ListServiceInstancesRequest& request) const = 0;

    // ── Archive ───────────────────────────────────────────

    [[nodiscard]] virtual domain::engineering::DeploymentArchiveResult archiveDeploymentRecord(
        std::string_view deploymentId,
        std::string_view archivedBy) = 0;
};

}  // namespace huayan::application::engineering
