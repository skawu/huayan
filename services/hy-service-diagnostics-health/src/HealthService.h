#pragma once

#include "HealthRepository.h"

namespace huayan::service::support {

class HealthService {
public:
    explicit HealthService(infrastructure::support::HealthRepository& repository) : m_repository(repository) {}

    domain::support::HealthSubject registerSubject(const domain::support::HealthSubject& subject) {
        m_repository.saveSubject(subject);
        return subject;
    }

    void reportStatus(const domain::support::HealthStatus& status) {
        m_repository.saveStatus(status);
    }

    std::optional<domain::support::HealthStatus> getStatus(std::string_view subjectId) const {
        return m_repository.getStatus(subjectId);
    }

private:
    infrastructure::support::HealthRepository& m_repository;
};

}  // namespace huayan::service::support
