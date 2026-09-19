#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

// ── 部署节点 ────────────────────────────────────────────

struct DeploymentNode {
    std::string nodeId;
    std::string nodeName;
    std::string nodeType;
    std::string runtimeVersion;
    std::string platform;
    std::string status{"ready"};
};

struct DeploymentTargetRef {
    std::string targetId;
    std::string nodeId;
    std::string instanceId;
    std::string serviceName;
    std::string role;
};

// ── 部署配置 ────────────────────────────────────────────

struct DeploymentDirectories {
    std::string runtimeRoot;
    std::string packageRoot;
    std::string logRoot;
    std::string tempRoot;
};

struct DeploymentPorts {
    std::string servicePortRange;
    std::string adminPortRange;
};

struct DeploymentResourceLimits {
    std::string maxCpu;
    std::string maxMemoryMb;
    std::string maxDiskMb;
    std::string maxProcesses;
};

struct DeploymentProfile {
    std::string profileId;
    std::string profileName;
    std::vector<DeploymentNode> nodes;
    std::vector<DeploymentTargetRef> serviceInstances;
    DeploymentDirectories directories;
    DeploymentPorts ports;
    DeploymentResourceLimits resourceLimits;
    std::string createdBy;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

// ── 部署步骤 ────────────────────────────────────────────

struct DeploymentStep {
    std::string stepId;
    std::string stepType;
    std::string nodeId;
    std::string instanceId;
    std::string packageId;
    std::string targetPath;
    std::int64_t timeoutSec{300};
    std::vector<std::string> dependsOn;
};

// ── 部署计划 ────────────────────────────────────────────

struct DeploymentPlan {
    std::string planId;
    std::string packageId;
    std::string packageVersion;
    std::string profileId;
    std::vector<DeploymentTargetRef> targetRefs;
    std::vector<DeploymentStep> steps;
    std::string rollbackPlanId;
    std::string planHash;
    std::string idempotencyKey;
    std::string status{"planning"};  /// planning | ready | invalid | executing | succeeded | failed | archived
    std::string createdBy;
    std::int64_t createdAt{0};
};

// ── 回滚计划 ────────────────────────────────────────────

struct RollbackPlan {
    std::string rollbackPlanId;
    std::string planId;
    std::string deploymentId;
    std::vector<DeploymentStep> steps;
    std::int64_t createdAt{0};
};

// ── 部署步骤记录 ────────────────────────────────────────

struct DeploymentStepRecord {
    std::string stepId;
    std::string stepType;
    std::string nodeId;
    std::string instanceId;
    std::string status;
    std::string errorCode;
    std::string message;
    std::int64_t startedAt{0};
    std::int64_t finishedAt{0};
};

// ── 部署记录 ────────────────────────────────────────────

struct DeploymentRecord {
    std::string deploymentId;
    std::string planId;
    std::string packageId;
    std::string profileId;
    std::string status;  /// executing | succeeded | failed | rollback_required | rolled_back | archived
    std::vector<DeploymentStepRecord> stepRecords;
    std::string m_operator;
    std::string errorCode;
    std::string message;
    std::int64_t startedAt{0};
    std::int64_t finishedAt{0};
};

// ── 回滚记录 ────────────────────────────────────────────

struct RollbackRecord {
    std::string rollbackId;
    std::string deploymentId;
    std::string rollbackPlanId;
    std::string status;  /// rolling_back | rolled_back | failed
    std::vector<DeploymentStepRecord> stepRecords;
    std::string m_operator;
    std::string errorCode;
    std::string message;
    std::int64_t startedAt{0};
    std::int64_t finishedAt{0};
};

// ── 服务实例 ────────────────────────────────────────────

struct ServiceInstance {
    std::string instanceId;
    std::string serviceName;
    std::string nodeId;
    std::string packageId;
    std::string packageVersion;
    std::string status;       /// planned | deploying | deployed | failed | rollbacking | rolled_back | offline
    std::string health;
    std::string lastDeploymentId;
    std::string profileId;
    std::int64_t updatedAt{0};
};

// ── 校验结果 ────────────────────────────────────────────

struct DeploymentValidationItem {
    std::string severity;  /// blocker | error | warning
    std::string code;
    std::string message;
    std::string sourceId;
};

struct DeploymentValidationResult {
    std::string planId;
    bool passed{true};
    std::vector<DeploymentValidationItem> blockers;
    std::vector<DeploymentValidationItem> errors;
    std::vector<DeploymentValidationItem> warnings;
    std::string summary;
};

// ── 部署状态 ────────────────────────────────────────────

struct DeploymentStatus {
    std::string deploymentId;
    std::string planId;
    std::string status;
    std::string currentStepId;
    int progress{0};
    std::int64_t updatedAt{0};
};

// ── 归档结果 ────────────────────────────────────────────

struct DeploymentArchiveResult {
    std::string deploymentId;
    bool success{false};
    std::int64_t archivedAt{0};
};

// ── 请求对象 ────────────────────────────────────────────

struct CreateDeploymentProfileRequest {
    std::string profileName;
    std::vector<DeploymentNode> nodes;
    std::vector<DeploymentTargetRef> serviceInstances;
    DeploymentDirectories directories;
    DeploymentPorts ports;
    DeploymentResourceLimits resourceLimits;
    std::string createdBy;
};

struct CreateDeploymentPlanRequest {
    std::string packageId;
    std::string profileId;
    std::vector<DeploymentTargetRef> targetRefs;
    std::string requestedBy;
    std::string idempotencyKey;
};

struct ExecuteDeploymentPlanRequest {
    std::string planId;
    std::string m_operator;
    std::string reason;
};

struct RollbackDeploymentRequest {
    std::string deploymentId;
    std::string rollbackPlanId;
    std::string m_operator;
    std::string reason;
};

struct ListServiceInstancesRequest {
    std::string profileId;
    std::string nodeId;
    std::string serviceName;
    std::string status;
};

}  // namespace huayan::domain::engineering
