#pragma once

#include "IdentityRepository.h"

namespace huayan::service::support {

class IdentityService {
public:
    explicit IdentityService(infrastructure::support::IdentityRepository& repository) : m_repository(repository) {}

    domain::support::IdentitySubject registerSubject(const domain::support::IdentitySubject& subject) {
        m_repository.saveSubject(subject);
        return subject;
    }

    std::optional<domain::support::IdentitySubject> getSubject(std::string_view subjectId) const {
        return m_repository.getSubject(subjectId);
    }

private:
    infrastructure::support::IdentityRepository& m_repository;
};

}  // namespace huayan::service::support
