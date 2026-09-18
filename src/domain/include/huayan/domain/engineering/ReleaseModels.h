#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

// ── 发布窗口 ────────────────────────────────────────────

struct ReleaseWindow {
    std::string windowId;
    std::int64_t startAt{0};
    std::int64_t endAt{0};
    std::string timezone;
    std::string policy;
};

// ── 发布策略 ────────────────────────────────────────────

struct ReleaseStrategy {
    std::string strategyType;
    std::string batchMode;
    std::string failurePolicy;
    bool approvalRequired{true};
    bool rollbackRequired{true};
};

// ── 发布单 ──────────────────────────────────────────────

struct ReleaseTicket {
    std::string releaseId;
    std::string releaseName;
    std::string packageId;
    std::string packageVersion;
    std::string profileId;
    std::vector<std::string> targetRefs;          /// nodeId
    ReleaseWindow releaseWindow;
    ReleaseStrategy strategy;
    std::string status{"draft"};   /// draft | pending_approval | approved | rejected | batching | executing | released | failed | cancelled | archived
    std::string requestedBy;
    std::string reason;
    std::string idempotencyKey;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

// ── 发布审批 ────────────────────────────────────────────

struct ReleaseApproval {
    std::string approvalId;
    std::string releaseId;
    std::string decision;          /// approved | rejected
    std::string approver;
    std::string approvalComment;
    std::int64_t createdAt{0};
};

// ── 发布批次 ────────────────────────────────────────────

struct ReleaseBatch {
    std::string batchId;
    std::string releaseId;
    std::string batchName;
    std::string deploymentPlanId;
    std::vector<std::string> targetRefs;
    std::string status{"ready"};   /// ready | executing | succeeded | failed | cancelled | archived
    std::string m_operator;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

// ── 发布执行 ────────────────────────────────────────────

struct ReleaseExecution {
    std::string executionId;
    std::string releaseId;
    std::string batchId;
    std::string deploymentId;
    std::string status;            /// executing | succeeded | failed | cancelled
    std::string errorCode;
    std::string message;
    std::int64_t startedAt{0};
    std::int64_t finishedAt{0};
};

// ── 发布结果 ────────────────────────────────────────────

struct ReleaseBatchResult {
    std::string batchId;
    std::string status;
    std::string executionId;
    std::string errorCode;
    std::string message;
};

struct ReleaseResult {
    std::string releaseId;
    std::string status;
    std::vector<ReleaseBatchResult> batchResults;
    std::string summary;
    std::int64_t finishedAt{0};
};

// ── 归档记录 ────────────────────────────────────────────

struct ReleaseArchiveRecord {
    std::string archiveId;
    std::string releaseId;
    std::string archivedBy;
    std::int64_t archivedAt{0};
    bool success{false};
};

// ── 发布状态 ────────────────────────────────────────────

struct ReleaseStatus {
    std::string releaseId;
    std::string status;
    std::string currentBatchId;
    std::string currentExecutionId;
    int progress{0};
    std::int64_t updatedAt{0};
};

// ── 校验结果 ────────────────────────────────────────────

struct ReleaseValidationItem {
    std::string severity;
    std::string code;
    std::string message;
    std::string sourceId;
};

struct ReleaseValidationResult {
    std::string releaseId;
    bool passed{true};
    std::vector<ReleaseValidationItem> blockers;
    std::vector<ReleaseValidationItem> errors;
    std::vector<ReleaseValidationItem> warnings;
    std::string summary;
};

// ── 请求对象 ────────────────────────────────────────────

struct CreateReleaseTicketRequest {
    std::string releaseName;
    std::string packageId;
    std::string profileId;
    std::vector<std::string> targetRefs;
    ReleaseWindow releaseWindow;
    ReleaseStrategy strategy;
    std::string requestedBy;
    std::string reason;
    std::string idempotencyKey;
};

struct ApproveReleaseTicketRequest {
    std::string releaseId;
    std::string approver;
    std::string approvalComment;
};

struct CreateReleaseBatchRequest {
    std::string releaseId;
    std::string batchName;
    std::vector<std::string> targetRefs;
    std::string deploymentPlanId;
    std::string m_operator;
};

struct ExecuteReleaseBatchRequest {
    std::string batchId;
    std::string m_operator;
    std::string reason;
};

}  // namespace huayan::domain::engineering
