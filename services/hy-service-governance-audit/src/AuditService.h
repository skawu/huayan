#pragma once

#include "AuditRepository.h"

namespace huayan::service::support {

class AuditService {
public:
    explicit AuditService(infrastructure::support::AuditRepository& repository) : m_repository(repository) {}

    domain::support::AuditEvent appendEvent(const domain::support::AuditEvent& event) {
        m_repository.saveEvent(event);
        return event;
    }

    std::optional<domain::support::AuditEvent> getEvent(std::string_view eventId) const {
        return m_repository.getEvent(eventId);
    }

private:
    infrastructure::support::AuditRepository& m_repository;
};

}  // namespace huayan::service::support
