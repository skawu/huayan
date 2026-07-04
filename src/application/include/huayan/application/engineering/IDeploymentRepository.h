#pragma once

#include <huayan/domain/engineering/DeploymentModels.h>

#include <filesystem>
#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::engineering {

class IDeploymentRepository {
public:
    virtual ~IDeploymentRepository() = default;

    // ── DeploymentProfile ─────────────────────────────────

    virtual void saveDeploymentProfile(const domain::engineering::DeploymentProfile& profile) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentProfile> getDeploymentProfile(
        std::string_view profileId) const = 0;
    [[nodiscard]] virtual std::vector<domain::engineering::DeploymentProfile> listDeploymentProfiles() const = 0;

    // ── DeploymentPlan + RollbackPlan ─────────────────────

    virtual void saveDeploymentPlan(const domain::engineering::DeploymentPlan& plan) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentPlan> getDeploymentPlan(
        std::string_view planId) const = 0;
    [[nodiscard]] virtual std::vector<domain::engineering::DeploymentPlan> listDeploymentPlans() const = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentPlan> findPlanByIdempotencyKey(
        std::string_view idempotencyKey) const = 0;

    virtual void saveRollbackPlan(const domain::engineering::RollbackPlan& plan) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::RollbackPlan> getRollbackPlan(
        std::string_view rollbackPlanId) const = 0;

    virtual void saveValidationResult(
        std::string_view planId,
        const domain::engineering::DeploymentValidationResult& result) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentValidationResult> getValidationResult(
        std::string_view planId) const = 0;

    // ── DeploymentRecord ──────────────────────────────────

    virtual void saveDeploymentRecord(const domain::engineering::DeploymentRecord& record) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentRecord> getDeploymentRecord(
        std::string_view deploymentId) const = 0;
    [[nodiscard]] virtual std::vector<domain::engineering::DeploymentRecord> listDeploymentRecords() const = 0;
    virtual void archiveDeploymentRecord(std::string_view deploymentId) = 0;

    // ── RollbackRecord ────────────────────────────────────

    virtual void saveRollbackRecord(const domain::engineering::RollbackRecord& record) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::RollbackRecord> getRollbackRecord(
        std::string_view rollbackId) const = 0;

    // ── ServiceInstance ───────────────────────────────────

    virtual void saveServiceInstance(const domain::engineering::ServiceInstance& instance) = 0;
    [[nodiscard]] virtual std::optional<domain::engineering::ServiceInstance> getServiceInstance(
        std::string_view instanceId) const = 0;
    [[nodiscard]] virtual std::vector<domain::engineering::ServiceInstance> listServiceInstances(
        std::string_view profileId,
        std::string_view nodeId,
        std::string_view serviceName,
        std::string_view status) const = 0;
};

}  // namespace huayan::application::engineering
