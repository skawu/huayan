#pragma once

#include <huayan/application/engineering/IDeploymentService.h>
#include <huayan/application/engineering/IDeploymentRepository.h>

#include <memory>
#include <string_view>

namespace huayan::service::engineeringdeployment {

class DeploymentServiceImpl final : public application::engineering::IDeploymentService {
public:
    DeploymentServiceImpl(
        std::unique_ptr<application::engineering::IDeploymentRepository> repository,
        std::unique_ptr<application::engineering::IPackageServiceClient> packageClient,
        std::unique_ptr<application::engineering::IDeploymentExecutor> executor);

    ~DeploymentServiceImpl() override = default;

    DeploymentServiceImpl(const DeploymentServiceImpl&) = delete;
    DeploymentServiceImpl& operator=(const DeploymentServiceImpl&) = delete;

    // ── IDeploymentService ────────────────────────────────

    domain::engineering::DeploymentProfile createDeploymentProfile(
        const domain::engineering::CreateDeploymentProfileRequest& request) override;

    std::optional<domain::engineering::DeploymentProfile> getDeploymentProfile(
        std::string_view profileId) const override;

    std::vector<domain::engineering::DeploymentProfile> listDeploymentProfiles() const override;

    domain::engineering::DeploymentPlan createDeploymentPlan(
        const domain::engineering::CreateDeploymentPlanRequest& request) override;

    domain::engineering::DeploymentValidationResult validateDeploymentPlan(
        std::string_view planId) const override;

    domain::engineering::DeploymentRecord executeDeploymentPlan(
        const domain::engineering::ExecuteDeploymentPlanRequest& request) override;

    domain::engineering::RollbackRecord rollbackDeployment(
        const domain::engineering::RollbackDeploymentRequest& request) override;

    std::optional<domain::engineering::DeploymentRecord> getDeploymentRecord(
        std::string_view deploymentId) const override;

    std::vector<domain::engineering::DeploymentRecord> listDeploymentRecords() const override;

    domain::engineering::DeploymentStatus getDeploymentStatus(
        std::string_view deploymentId) const override;

    std::vector<domain::engineering::ServiceInstance> listServiceInstances(
        const domain::engineering::ListServiceInstancesRequest& request) const override;

    domain::engineering::DeploymentArchiveResult archiveDeploymentRecord(
        std::string_view deploymentId,
        std::string_view archivedBy) override;

private:
    std::unique_ptr<application::engineering::IDeploymentRepository> m_repository;
    std::unique_ptr<application::engineering::IPackageServiceClient> m_packageClient;
    std::unique_ptr<application::engineering::IDeploymentExecutor> m_executor;

    static std::string generateId(std::string_view prefix);
    static std::string computePlanHash(const domain::engineering::DeploymentPlan& plan);
    static std::int64_t nowEpochSec();

    domain::engineering::DeploymentValidationResult runValidation(
        const domain::engineering::DeploymentPlan& plan) const;

    void updateInstances(const std::vector<domain::engineering::DeploymentStep>& steps,
                          const std::string& packageId,
                          const std::string& packageVersion,
                          const std::string& deploymentId,
                          const std::string& newStatus);

    void updateInstanceFromStep(const domain::engineering::DeploymentStep& step,
                                 const std::string& packageId,
                                 const std::string& packageVersion,
                                 const std::string& deploymentId,
                                 const std::string& newStatus);
};

}  // namespace huayan::service::engineeringdeployment
