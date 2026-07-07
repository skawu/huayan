#pragma once

#include <huayan/domain/support/SupportModels.h>
#include <optional>
#include <string_view>
#include <vector>

namespace huayan::application::support {

class IIdentityService {
public:
    virtual ~IIdentityService() = default;
    virtual domain::support::UserIdentity registerUserIdentity(const domain::support::UserIdentity& user) = 0;
    virtual domain::support::ServiceIdentity registerServiceIdentity(const domain::support::ServiceIdentity& service) = 0;
    virtual std::optional<domain::support::IdentitySubject> getIdentitySubject(std::string_view subjectId) const = 0;
    virtual std::vector<domain::support::IdentitySubject> listIdentitySubjects() const = 0;
};

class IPermissionService {
public:
    virtual ~IPermissionService() = default;
    virtual domain::support::PermissionRole createRole(const domain::support::PermissionRole& role) = 0;
    virtual std::optional<domain::support::PermissionRole> getRole(std::string_view roleId) const = 0;
    virtual std::vector<domain::support::PermissionRole> listRoles() const = 0;
    virtual domain::support::PermissionCheckResult checkPermission(const domain::support::PermissionCheckRequest& request) const = 0;
};

class IAuditService {
public:
    virtual ~IAuditService() = default;
    virtual domain::support::AuditEvent appendAuditEvent(const domain::support::AuditEvent& event) = 0;
    virtual std::optional<domain::support::AuditEvent> getAuditEvent(std::string_view eventId) const = 0;
    virtual std::vector<domain::support::AuditEvent> queryAuditEvents(const domain::support::AuditQuery& query) const = 0;
};

class IHistoryService {
public:
    virtual ~IHistoryService() = default;
    virtual domain::support::HistoryPoint registerHistoryPoint(const domain::support::HistoryPoint& point) = 0;
    virtual void appendHistorySample(const domain::support::HistorySample& sample) = 0;
    virtual std::vector<domain::support::HistorySample> queryHistorySamples(const domain::support::HistoryQuery& query) const = 0;
};

class IHealthService {
public:
    virtual ~IHealthService() = default;
    virtual domain::support::HealthSubject registerHealthSubject(const domain::support::HealthSubject& subject) = 0;
    virtual void reportHealthStatus(const domain::support::HealthStatus& status) = 0;
    virtual std::optional<domain::support::HealthStatus> getHealthStatus(std::string_view subjectId) const = 0;
};

}  // namespace huayan::application::support
