#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace huayan::domain::support {

struct IdentitySubject {
    std::string subjectId;
    std::string subjectType;
    std::string displayName;
    std::string status{"active"};
    std::int64_t createdAt{0};
};

struct UserIdentity {
    std::string userId;
    std::string username;
    std::string displayName;
    std::string status{"active"};
};

struct ServiceIdentity {
    std::string serviceId;
    std::string serviceName;
    std::string status{"active"};
};

struct LoginSession {
    std::string sessionId;
    std::string subjectId;
    std::string status{"active"};
    std::int64_t createdAt{0};
    std::int64_t expiresAt{0};
};

struct AccessToken {
    std::string tokenId;
    std::string subjectId;
    std::string status{"active"};
    std::int64_t issuedAt{0};
    std::int64_t expiresAt{0};
};

struct IdentityStatus {
    std::string subjectId;
    std::string status;
    std::int64_t updatedAt{0};
};

struct PermissionSubject {
    std::string subjectId;
    std::string subjectType;
};

struct PermissionRole {
    std::string roleId;
    std::string roleName;
    std::string status{"active"};
};

struct PermissionGrant {
    std::string grantId;
    std::string subjectId;
    std::string roleId;
    std::string permission;
    std::string resource;
};

struct PermissionPolicyRef {
    std::string policyRefId;
    std::string policyName;
    std::string status{"active"};
};

struct PermissionCheckRequest {
    std::string subjectId;
    std::string permission;
    std::string resource;
};

struct PermissionCheckResult {
    bool allowed{false};
    std::string reason;
};

struct AuditActor {
    std::string actorId;
    std::string actorType;
    std::string displayName;
};

struct AuditTarget {
    std::string targetId;
    std::string targetType;
    std::string resource;
};

struct AuditResult {
    bool success{true};
    std::string code;
    std::string message;
};

struct AuditEvent {
    std::string eventId;
    AuditActor actor;
    AuditTarget target;
    AuditResult result;
    std::string action;
    std::int64_t occurredAt{0};
};

struct AuditQuery {
    std::string actorId;
    std::string targetType;
    std::int64_t fromTime{0};
    std::int64_t toTime{0};
    int limit{100};
};

struct AuditArchiveRecord {
    std::string archiveId;
    std::int64_t archivedAt{0};
    int eventCount{0};
};

struct HistoryPoint {
    std::string pointId;
    std::string name;
    std::string valueType;
    std::string unit;
};

struct HistorySample {
    std::string pointId;
    std::string value;
    std::int64_t timestamp{0};
};

struct HistoryEvent {
    std::string eventId;
    std::string source;
    std::string eventType;
    std::string payload;
    std::int64_t occurredAt{0};
};

struct HistoryQuery {
    std::string pointId;
    std::int64_t fromTime{0};
    std::int64_t toTime{0};
    int limit{100};
};

struct HistoryQueryResult {
    std::vector<HistorySample> samples;
    std::vector<HistoryEvent> events;
};

struct HistoryRetentionPolicy {
    std::string policyId;
    std::string targetType;
    int retentionDays{30};
};

struct HealthSubject {
    std::string subjectId;
    std::string subjectType;
    std::string name;
};

struct HealthStatus {
    std::string subjectId;
    std::string status{"unknown"};
    std::string message;
    std::int64_t updatedAt{0};
};

struct HealthCheckResult {
    bool healthy{true};
    std::string code;
    std::string message;
};

struct DependencyHealth {
    std::string dependencyId;
    std::string status{"unknown"};
    std::string message;
};

struct HealthSnapshot {
    std::string snapshotId;
    std::vector<HealthStatus> statuses;
    std::int64_t createdAt{0};
};

struct DiagnosticEvent {
    std::string eventId;
    std::string source;
    std::string level;
    std::string message;
    std::int64_t occurredAt{0};
};

}  // namespace huayan::domain::support
