#include "ReleaseServiceImpl.h"

#include <chrono>
#include <sstream>
#include <stdexcept>

namespace huayan::service::engineeringrelease {

namespace {

void requireNotEmpty(std::string_view value, const char* code)
{
    if (value.empty()) throw std::runtime_error(code);
}

std::string randomId(std::string_view prefix)
{
    auto now = std::chrono::system_clock::now().time_since_epoch().count();
    auto h = std::hash<decltype(now)>{}(now);
    std::ostringstream out;
    out << prefix << '-' << std::hex << h;
    return out.str();
}

}  // namespace

ReleaseServiceImpl::ReleaseServiceImpl(
    std::unique_ptr<application::engineering::IReleaseRepository> repository,
    std::unique_ptr<application::engineering::IPackageServiceClient> packageClient,
    std::unique_ptr<application::engineering::IDeploymentServiceClient> deploymentClient)
    : m_repository(std::move(repository))
    , m_packageClient(std::move(packageClient))
    , m_deploymentClient(std::move(deploymentClient))
{
    if (!m_repository) throw std::invalid_argument("RELEASE_PARAM_ERROR: repository is null");
    if (!m_packageClient) throw std::invalid_argument("RELEASE_PARAM_ERROR: packageClient is null");
    if (!m_deploymentClient) throw std::invalid_argument("RELEASE_PARAM_ERROR: deploymentClient is null");
}

std::int64_t ReleaseServiceImpl::nowEpochSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

std::string ReleaseServiceImpl::generateId(std::string_view prefix)
{
    return randomId(prefix);
}

// ═══════════════════════════════════════════════════════════════════
//  CreateReleaseTicket
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseTicket ReleaseServiceImpl::createReleaseTicket(
    const domain::engineering::CreateReleaseTicketRequest& request)
{
    requireNotEmpty(request.releaseName, "RELEASE_PARAM_ERROR: releaseName is empty");
    requireNotEmpty(request.packageId, "RELEASE_PARAM_ERROR: packageId is empty");
    requireNotEmpty(request.profileId, "RELEASE_PARAM_ERROR: profileId is empty");
    requireNotEmpty(request.requestedBy, "RELEASE_PARAM_ERROR: requestedBy is empty");
    requireNotEmpty(request.idempotencyKey, "RELEASE_PARAM_ERROR: idempotencyKey is empty");

    if (request.targetRefs.empty())
        throw std::runtime_error("RELEASE_TARGET_INVALID: targetRefs is empty");

    // 校验发布窗口
    if (!request.releaseWindow.windowId.empty()) {
        if (request.releaseWindow.startAt <= 0 || request.releaseWindow.endAt <= 0)
            throw std::runtime_error("RELEASE_WINDOW_INVALID: startAt/endAt must be positive");
        if (request.releaseWindow.endAt <= request.releaseWindow.startAt)
            throw std::runtime_error("RELEASE_WINDOW_INVALID: endAt must be after startAt");
    }

    // 幂等性
    if (!request.idempotencyKey.empty()) {
        auto existing = m_repository->findTicketByIdempotencyKey(request.idempotencyKey);
        if (existing.has_value()) return *existing;
    }

    // 获取并校验发布包
    auto pkg = m_packageClient->getRuntimePackage(request.packageId);
    if (!pkg.has_value())
        throw std::runtime_error("RELEASE_PACKAGE_NOT_FOUND: package not found");

    auto pkgValidation = m_packageClient->validateRuntimePackage(request.packageId);
    if (!pkgValidation.passed)
        throw std::runtime_error("RELEASE_PACKAGE_INVALID: package validation failed");

    // 校验部署配置
    auto profile = m_deploymentClient->getDeploymentProfile(request.profileId);
    if (!profile.has_value())
        throw std::runtime_error("RELEASE_PROFILE_NOT_FOUND: deployment profile not found");

    // 校验目标
    for (const auto& ref : request.targetRefs) {
        bool found = false;
        for (const auto& node : profile->nodes) {
            if (node.nodeId == ref) { found = true; break; }
        }
        if (!found)
            throw std::runtime_error("RELEASE_TARGET_INVALID: node " + ref + " not found in profile");
    }

    const auto now = nowEpochSec();

    domain::engineering::ReleaseTicket ticket;
    ticket.releaseId = generateId("release");
    ticket.releaseName = request.releaseName;
    ticket.packageId = request.packageId;
    ticket.packageVersion = pkg->packageVersion;
    ticket.profileId = request.profileId;
    ticket.targetRefs = request.targetRefs;
    ticket.releaseWindow = request.releaseWindow;
    ticket.strategy = request.strategy;
    ticket.status = "draft";
    ticket.requestedBy = request.requestedBy;
    ticket.reason = request.reason;
    ticket.idempotencyKey = request.idempotencyKey;
    ticket.createdAt = now;
    ticket.updatedAt = now;

    m_repository->saveReleaseTicket(ticket);
    return ticket;
}

// ═══════════════════════════════════════════════════════════════════
//  SubmitReleaseTicket
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseTicket ReleaseServiceImpl::submitReleaseTicket(
    std::string_view releaseId, std::string_view submittedBy)
{
    requireNotEmpty(submittedBy, "RELEASE_PARAM_ERROR: submittedBy is empty");

    auto ticket = m_repository->getReleaseTicket(releaseId);
    if (!ticket.has_value())
        throw std::runtime_error("RELEASE_TICKET_NOT_FOUND: release not found");

    if (ticket->status != "draft")
        throw std::runtime_error("RELEASE_TICKET_STATUS_INVALID: can only submit draft tickets");

    ticket->status = "pending_approval";
    ticket->updatedAt = nowEpochSec();
    m_repository->saveReleaseTicket(*ticket);
    return *ticket;
}

// ═══════════════════════════════════════════════════════════════════
//  ApproveReleaseTicket
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseApproval ReleaseServiceImpl::approveReleaseTicket(
    const domain::engineering::ApproveReleaseTicketRequest& request)
{
    requireNotEmpty(request.releaseId, "RELEASE_PARAM_ERROR: releaseId is empty");
    requireNotEmpty(request.approver, "RELEASE_PARAM_ERROR: approver is empty");

    auto ticket = m_repository->getReleaseTicket(request.releaseId);
    if (!ticket.has_value())
        throw std::runtime_error("RELEASE_TICKET_NOT_FOUND: release not found");

    if (ticket->status != "pending_approval")
        throw std::runtime_error("RELEASE_TICKET_STATUS_INVALID: can only approve pending tickets");

    const auto now = nowEpochSec();
    domain::engineering::ReleaseApproval approval;
    approval.approvalId = generateId("approval");
    approval.releaseId = std::string(request.releaseId);
    approval.decision = "approved";
    approval.approver = std::string(request.approver);
    approval.approvalComment = request.approvalComment;
    approval.createdAt = now;

    ticket->status = "approved";
    ticket->updatedAt = now;
    m_repository->saveReleaseTicket(*ticket);
    m_repository->saveReleaseApproval(approval);
    return approval;
}

// ═══════════════════════════════════════════════════════════════════
//  RejectReleaseTicket
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseApproval ReleaseServiceImpl::rejectReleaseTicket(
    const domain::engineering::ApproveReleaseTicketRequest& request)
{
    requireNotEmpty(request.releaseId, "RELEASE_PARAM_ERROR: releaseId is empty");
    requireNotEmpty(request.approver, "RELEASE_PARAM_ERROR: approver is empty");

    auto ticket = m_repository->getReleaseTicket(request.releaseId);
    if (!ticket.has_value())
        throw std::runtime_error("RELEASE_TICKET_NOT_FOUND: release not found");

    if (ticket->status != "pending_approval")
        throw std::runtime_error("RELEASE_TICKET_STATUS_INVALID: can only reject pending tickets");

    const auto now = nowEpochSec();
    domain::engineering::ReleaseApproval approval;
    approval.approvalId = generateId("approval");
    approval.releaseId = std::string(request.releaseId);
    approval.decision = "rejected";
    approval.approver = std::string(request.approver);
    approval.approvalComment = request.approvalComment;
    approval.createdAt = now;

    ticket->status = "rejected";
    ticket->updatedAt = now;
    m_repository->saveReleaseTicket(*ticket);
    m_repository->saveReleaseApproval(approval);
    return approval;
}

// ═══════════════════════════════════════════════════════════════════
//  CancelReleaseTicket
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseTicket ReleaseServiceImpl::cancelReleaseTicket(
    std::string_view releaseId, std::string_view cancelledBy)
{
    requireNotEmpty(cancelledBy, "RELEASE_PARAM_ERROR: cancelledBy is empty");

    auto ticket = m_repository->getReleaseTicket(releaseId);
    if (!ticket.has_value())
        throw std::runtime_error("RELEASE_TICKET_NOT_FOUND: release not found");

    if (ticket->status == "released" || ticket->status == "archived" || ticket->status == "cancelled")
        throw std::runtime_error("RELEASE_TICKET_STATUS_INVALID: cannot cancel in current state");

    ticket->status = "cancelled";
    ticket->updatedAt = nowEpochSec();
    m_repository->saveReleaseTicket(*ticket);
    return *ticket;
}

// ═══════════════════════════════════════════════════════════════════
//  Query
// ═══════════════════════════════════════════════════════════════════

std::optional<domain::engineering::ReleaseTicket> ReleaseServiceImpl::getReleaseTicket(
    std::string_view releaseId) const
{
    return m_repository->getReleaseTicket(releaseId);
}

std::vector<domain::engineering::ReleaseTicket> ReleaseServiceImpl::listReleaseTickets() const
{
    return m_repository->listReleaseTickets();
}

// ═══════════════════════════════════════════════════════════════════
//  CreateReleaseBatch
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseBatch ReleaseServiceImpl::createReleaseBatch(
    const domain::engineering::CreateReleaseBatchRequest& request)
{
    requireNotEmpty(request.releaseId, "RELEASE_PARAM_ERROR: releaseId is empty");
    requireNotEmpty(request.batchName, "RELEASE_PARAM_ERROR: batchName is empty");
    requireNotEmpty(request.m_operator, "RELEASE_PARAM_ERROR: operator is empty");

    if (request.targetRefs.empty())
        throw std::runtime_error("RELEASE_TARGET_INVALID: targetRefs is empty");

    auto ticket = m_repository->getReleaseTicket(request.releaseId);
    if (!ticket.has_value())
        throw std::runtime_error("RELEASE_TICKET_NOT_FOUND: release not found");

    if (ticket->status != "approved")
        throw std::runtime_error("RELEASE_TICKET_STATUS_INVALID: release must be approved to create batches");

    const auto now = nowEpochSec();

    // 生成或使用已有的 DeploymentPlan
    std::string deploymentPlanId = request.deploymentPlanId;
    if (deploymentPlanId.empty()) {
        // 通过 deployment client 创建部署计划
        std::vector<domain::engineering::DeploymentTargetRef> targetRefs;
        for (const auto& nodeRef : request.targetRefs) {
            domain::engineering::DeploymentTargetRef ref;
            ref.nodeId = nodeRef;
            targetRefs.push_back(std::move(ref));
        }
        try {
            auto plan = m_deploymentClient->createDeploymentPlan(
                ticket->packageId, ticket->profileId, targetRefs, request.m_operator);
            deploymentPlanId = plan.planId;
        } catch (const std::exception&) {
            throw std::runtime_error("RELEASE_DEPLOYMENT_PLAN_FAILED: failed to create deployment plan");
        }
    }

    domain::engineering::ReleaseBatch batch;
    batch.batchId = generateId("batch");
    batch.releaseId = std::string(request.releaseId);
    batch.batchName = request.batchName;
    batch.deploymentPlanId = deploymentPlanId;
    batch.targetRefs = request.targetRefs;
    batch.status = "ready";
    batch.m_operator = std::string(request.m_operator);
    batch.createdAt = now;
    batch.updatedAt = now;

    ticket->status = "batching";
    ticket->updatedAt = now;
    m_repository->saveReleaseTicket(*ticket);
    m_repository->saveReleaseBatch(batch);
    return batch;
}

// ═══════════════════════════════════════════════════════════════════
//  ExecuteReleaseBatch
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseExecution ReleaseServiceImpl::executeReleaseBatch(
    const domain::engineering::ExecuteReleaseBatchRequest& request)
{
    requireNotEmpty(request.batchId, "RELEASE_PARAM_ERROR: batchId is empty");
    requireNotEmpty(request.m_operator, "RELEASE_PARAM_ERROR: operator is empty");

    auto batch = m_repository->getReleaseBatch(request.batchId);
    if (!batch.has_value())
        throw std::runtime_error("RELEASE_BATCH_NOT_FOUND: batch not found");

    if (batch->status != "ready")
        throw std::runtime_error("RELEASE_BATCH_STATUS_INVALID: batch is not ready");

    const auto now = nowEpochSec();

    // 更新批次状态
    batch->status = "executing";
    batch->updatedAt = now;
    m_repository->saveReleaseBatch(*batch);

    // 更新发布单状态
    auto ticket = m_repository->getReleaseTicket(batch->releaseId);
    if (ticket.has_value() && ticket->status != "executing") {
        ticket->status = "executing";
        ticket->updatedAt = now;
        m_repository->saveReleaseTicket(*ticket);
    }

    // 通过 deployment client 执行绑定的 DeploymentPlan
    domain::engineering::ReleaseExecution execution;
    execution.executionId = generateId("exec");
    execution.releaseId = batch->releaseId;
    execution.batchId = std::string(request.batchId);
    execution.startedAt = now;

    try {
        auto deployRecord = m_deploymentClient->executeDeploymentPlan(
            batch->deploymentPlanId, request.m_operator, request.reason);

        execution.deploymentId = deployRecord.deploymentId;

        if (deployRecord.status == "succeeded") {
            execution.status = "succeeded";
            execution.finishedAt = nowEpochSec();

            batch->status = "succeeded";
            m_repository->saveReleaseBatch(*batch);

            if (ticket.has_value()) {
                ticket->status = "released";
                ticket->updatedAt = now;
                m_repository->saveReleaseTicket(*ticket);
            }
        } else {
            execution.status = "failed";
            execution.errorCode = "RELEASE_EXECUTION_FAILED";
            execution.message = "deployment " + deployRecord.deploymentId + " failed with status " + deployRecord.status;
            execution.finishedAt = nowEpochSec();

            batch->status = "failed";
            m_repository->saveReleaseBatch(*batch);

            if (ticket.has_value()) {
                ticket->status = "failed";
                ticket->updatedAt = now;
                m_repository->saveReleaseTicket(*ticket);
            }
        }
    } catch (...) {
        execution.status = "failed";
        execution.errorCode = "RELEASE_EXECUTION_FAILED";
        execution.message = "deployment execution threw exception";
        execution.finishedAt = nowEpochSec();

        batch->status = "failed";
        m_repository->saveReleaseBatch(*batch);

        if (ticket.has_value()) {
            ticket->status = "failed";
            ticket->updatedAt = now;
            m_repository->saveReleaseTicket(*ticket);
        }
    }

    m_repository->saveReleaseExecution(execution);

    // 保存结果
    domain::engineering::ReleaseResult result;
    result.releaseId = batch->releaseId;
    result.status = execution.status;
    result.summary = "batch " + batch->batchName + " " + execution.status;
    result.finishedAt = execution.finishedAt;
    domain::engineering::ReleaseBatchResult br;
    br.batchId = batch->batchId;
    br.status = batch->status;
    br.executionId = execution.executionId;
    br.errorCode = execution.errorCode;
    br.message = execution.message;
    result.batchResults.push_back(std::move(br));
    m_repository->saveReleaseResult(result);

    return execution;
}

// ═══════════════════════════════════════════════════════════════════
//  GetReleaseExecution
// ═══════════════════════════════════════════════════════════════════

std::optional<domain::engineering::ReleaseExecution> ReleaseServiceImpl::getReleaseExecution(
    std::string_view executionId) const
{
    return m_repository->getReleaseExecution(executionId);
}

// ═══════════════════════════════════════════════════════════════════
//  getReleaseStatus
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseStatus ReleaseServiceImpl::getReleaseStatus(
    std::string_view releaseId) const
{
    domain::engineering::ReleaseStatus status;
    auto ticket = m_repository->getReleaseTicket(releaseId);
    if (ticket.has_value()) {
        status.releaseId = ticket->releaseId;
        status.status = ticket->status;
        status.updatedAt = ticket->updatedAt;
        if (ticket->status == "released" || ticket->status == "failed") {
            status.progress = 100;
        } else if (ticket->status == "executing" || ticket->status == "batching") {
            status.progress = 50;
        }
    } else {
        status.releaseId = std::string(releaseId);
        status.status = "not_found";
    }
    return status;
}

// ═══════════════════════════════════════════════════════════════════
//  ArchiveReleaseTicket
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ReleaseArchiveRecord ReleaseServiceImpl::archiveReleaseTicket(
    std::string_view releaseId, std::string_view archivedBy)
{
    requireNotEmpty(archivedBy, "RELEASE_PARAM_ERROR: archivedBy is empty");

    auto ticket = m_repository->getReleaseTicket(releaseId);
    if (!ticket.has_value())
        throw std::runtime_error("RELEASE_TICKET_NOT_FOUND: release not found");

    if (ticket->status != "released" && ticket->status != "cancelled" && ticket->status != "failed")
        throw std::runtime_error("RELEASE_TICKET_STATUS_INVALID: can only archive released/cancelled/failed tickets");

    const auto now = nowEpochSec();
    ticket->status = "archived";
    ticket->updatedAt = now;
    m_repository->saveReleaseTicket(*ticket);

    domain::engineering::ReleaseArchiveRecord record;
    record.archiveId = generateId("archive");
    record.releaseId = std::string(releaseId);
    record.archivedBy = std::string(archivedBy);
    record.archivedAt = now;
    record.success = true;

    m_repository->saveReleaseArchiveRecord(record);
    return record;
}

}  // namespace huayan::service::engineeringrelease
