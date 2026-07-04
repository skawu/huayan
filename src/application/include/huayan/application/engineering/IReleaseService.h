#pragma once

#include <huayan/domain/engineering/ReleaseModels.h>
#include <huayan/domain/engineering/PackageModels.h>
#include <huayan/domain/engineering/DeploymentModels.h>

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

/// 部署编排服务客户端抽象
class IDeploymentServiceClient {
public:
    virtual ~IDeploymentServiceClient() = default;

    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentProfile> getDeploymentProfile(
        std::string_view profileId) const = 0;

    [[nodiscard]] virtual domain::engineering::DeploymentPlan createDeploymentPlan(
        std::string_view packageId,
        std::string_view profileId,
        const std::vector<domain::engineering::DeploymentTargetRef>& targetRefs,
        std::string_view requestedBy) const = 0;

    [[nodiscard]] virtual domain::engineering::DeploymentRecord executeDeploymentPlan(
        std::string_view planId,
        std::string_view operator_,
        std::string_view reason) const = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::DeploymentRecord> getDeploymentRecord(
        std::string_view deploymentId) const = 0;
};

/// 发布编排服务接口
class IReleaseService {
public:
    virtual ~IReleaseService() = default;

    [[nodiscard]] virtual domain::engineering::ReleaseTicket createReleaseTicket(
        const domain::engineering::CreateReleaseTicketRequest& request) = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseTicket submitReleaseTicket(
        std::string_view releaseId, std::string_view submittedBy) = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseApproval approveReleaseTicket(
        const domain::engineering::ApproveReleaseTicketRequest& request) = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseApproval rejectReleaseTicket(
        const domain::engineering::ApproveReleaseTicketRequest& request) = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseTicket cancelReleaseTicket(
        std::string_view releaseId, std::string_view cancelledBy) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseTicket> getReleaseTicket(
        std::string_view releaseId) const = 0;

    [[nodiscard]] virtual std::vector<domain::engineering::ReleaseTicket> listReleaseTickets() const = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseBatch createReleaseBatch(
        const domain::engineering::CreateReleaseBatchRequest& request) = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseExecution executeReleaseBatch(
        const domain::engineering::ExecuteReleaseBatchRequest& request) = 0;

    [[nodiscard]] virtual std::optional<domain::engineering::ReleaseExecution> getReleaseExecution(
        std::string_view executionId) const = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseStatus getReleaseStatus(
        std::string_view releaseId) const = 0;

    [[nodiscard]] virtual domain::engineering::ReleaseArchiveRecord archiveReleaseTicket(
        std::string_view releaseId, std::string_view archivedBy) = 0;
};

}  // namespace huayan::application::engineering
