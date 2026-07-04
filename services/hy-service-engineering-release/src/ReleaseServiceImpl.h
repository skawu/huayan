#pragma once

#include <huayan/application/engineering/IReleaseService.h>
#include <huayan/application/engineering/IReleaseRepository.h>

#include <memory>
#include <string_view>

namespace huayan::service::engineeringrelease {

class ReleaseServiceImpl final : public application::engineering::IReleaseService {
public:
    ReleaseServiceImpl(
        std::unique_ptr<application::engineering::IReleaseRepository> repository,
        std::unique_ptr<application::engineering::IPackageServiceClient> packageClient,
        std::unique_ptr<application::engineering::IDeploymentServiceClient> deploymentClient);

    ~ReleaseServiceImpl() override = default;

    ReleaseServiceImpl(const ReleaseServiceImpl&) = delete;
    ReleaseServiceImpl& operator=(const ReleaseServiceImpl&) = delete;

    domain::engineering::ReleaseTicket createReleaseTicket(
        const domain::engineering::CreateReleaseTicketRequest& request) override;

    domain::engineering::ReleaseTicket submitReleaseTicket(
        std::string_view releaseId, std::string_view submittedBy) override;

    domain::engineering::ReleaseApproval approveReleaseTicket(
        const domain::engineering::ApproveReleaseTicketRequest& request) override;

    domain::engineering::ReleaseApproval rejectReleaseTicket(
        const domain::engineering::ApproveReleaseTicketRequest& request) override;

    domain::engineering::ReleaseTicket cancelReleaseTicket(
        std::string_view releaseId, std::string_view cancelledBy) override;

    std::optional<domain::engineering::ReleaseTicket> getReleaseTicket(
        std::string_view releaseId) const override;

    std::vector<domain::engineering::ReleaseTicket> listReleaseTickets() const override;

    domain::engineering::ReleaseBatch createReleaseBatch(
        const domain::engineering::CreateReleaseBatchRequest& request) override;

    domain::engineering::ReleaseExecution executeReleaseBatch(
        const domain::engineering::ExecuteReleaseBatchRequest& request) override;

    std::optional<domain::engineering::ReleaseExecution> getReleaseExecution(
        std::string_view executionId) const override;

    domain::engineering::ReleaseStatus getReleaseStatus(
        std::string_view releaseId) const override;

    domain::engineering::ReleaseArchiveRecord archiveReleaseTicket(
        std::string_view releaseId, std::string_view archivedBy) override;

private:
    std::unique_ptr<application::engineering::IReleaseRepository> m_repository;
    std::unique_ptr<application::engineering::IPackageServiceClient> m_packageClient;
    std::unique_ptr<application::engineering::IDeploymentServiceClient> m_deploymentClient;

    static std::string generateId(std::string_view prefix);
    static std::int64_t nowEpochSec();
};

}  // namespace huayan::service::engineeringrelease
