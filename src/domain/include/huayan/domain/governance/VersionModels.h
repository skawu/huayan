#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>

namespace huayan::domain::governance {

// ── 版本引用 ────────────────────────────────────────────

struct VersionRef {
    std::string componentType;
    std::string componentName;
    std::string version;
    std::string contractVersion;
};

// ── 版本记录 ────────────────────────────────────────────

struct VersionRecord {
    std::string versionId;
    std::string componentType;
    std::string componentName;
    std::string version;
    std::string versionScheme;
    std::string contractVersion;
    std::string buildId;
    std::string source;
    std::string status{"registered"};
    std::map<std::string, std::string> metadata;
    std::string idempotencyKey;
    std::string createdBy;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

// ── 版本约束 ────────────────────────────────────────────

struct VersionConstraint {
    std::string constraintId;
    std::string componentName;
    std::string minVersion;
    std::string maxVersion;
    std::string allowedRange;
    std::string blockedRange;
    std::string status{"active"};
    std::string createdBy;
    std::int64_t createdAt{0};
};

// ── 兼容规则 ────────────────────────────────────────────

struct CompatibilityRule {
    std::string ruleId;
    VersionRef sourceRef;
    VersionRef targetRef;
    std::string scenario;
    std::string level;     /// compatible | warning | deprecated | blocked
    int priority{0};
    std::string message;
    std::string status{"active"};
    std::string createdBy;
    std::int64_t createdAt{0};
    std::int64_t updatedAt{0};
};

// ── 兼容矩阵 ────────────────────────────────────────────

struct CompatibilityMatrix {
    std::string matrixId;
    std::string scenario;
    std::vector<CompatibilityRule> rules;
    std::int64_t updatedAt{0};
};

// ── 兼容性校验结果 ──────────────────────────────────────

struct CompatibilityResult {
    std::string checkId;
    VersionRef sourceRef;
    VersionRef targetRef;
    std::string scenario;
    bool passed{true};
    std::string level;
    std::vector<std::string> matchedRuleIds;
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::string summary;
    std::int64_t checkedAt{0};
};

// ── 升级约束结果 ────────────────────────────────────────

struct UpgradeConstraintResult {
    std::string checkId;
    std::string componentName;
    std::string currentVersion;
    std::string targetVersion;
    std::string scenario;
    bool passed{true};
    std::vector<std::string> errors;
    std::vector<std::string> warnings;
    std::string summary;
    std::int64_t checkedAt{0};
};

// ── 版本审计记录 ────────────────────────────────────────

struct VersionAuditRecord {
    std::string auditId;
    std::string action;
    std::string componentName;
    std::string version;
    std::string scenario;
    std::string result;
    std::string m_operator;
    std::int64_t createdAt{0};
};

// ── 归档记录 ────────────────────────────────────────────

struct VersionArchiveRecord {
    std::string archiveId;
    std::string versionId;
    std::string archivedBy;
    std::int64_t archivedAt{0};
    bool success{false};
};

// ── 请求对象 ────────────────────────────────────────────

struct RegisterVersionRequest {
    std::string componentType;
    std::string componentName;
    std::string version;
    std::string versionScheme;
    std::string contractVersion;
    std::string buildId;
    std::string source;
    std::map<std::string, std::string> metadata;
    std::string requestedBy;
    std::string idempotencyKey;
};

struct GetVersionRecordRequest {
    std::string versionId;
};

struct ListVersionRecordsRequest {
    std::string componentType;
    std::string componentName;
    std::string status;
};

struct UpdateVersionStatusRequest {
    std::string versionId;
    std::string newStatus;
    std::string m_operator;
};

struct CreateVersionConstraintRequest {
    std::string componentName;
    std::string minVersion;
    std::string maxVersion;
    std::string allowedRange;
    std::string blockedRange;
    std::string createdBy;
};

struct CreateCompatibilityRuleRequest {
    VersionRef sourceRef;
    VersionRef targetRef;
    std::string scenario;
    std::string level;
    int priority{0};
    std::string message;
    std::string createdBy;
};

struct UpdateCompatibilityRuleRequest {
    std::string ruleId;
    std::string newStatus;
    std::string m_operator;
};

struct GetCompatibilityMatrixRequest {
    std::string scenario;
};

struct CheckCompatibilityRequest {
    VersionRef sourceRef;
    VersionRef targetRef;
    std::string scenario;
    std::string requestedBy;
};

struct CheckUpgradeConstraintRequest {
    std::string componentName;
    std::string currentVersion;
    std::string targetVersion;
    std::string scenario;
    std::string m_operator;
};

struct ListVersionAuditRecordsRequest {
    std::string componentName;
    std::string action;
};

struct ArchiveVersionRecordRequest {
    std::string versionId;
    std::string archivedBy;
};

}  // namespace huayan::domain::governance
