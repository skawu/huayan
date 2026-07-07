#pragma once

#include "PermissionRepository.h"

namespace huayan::service::support {

class PermissionService {
public:
    explicit PermissionService(infrastructure::support::PermissionRepository& repository) : m_repository(repository) {}

    domain::support::PermissionRole createRole(const domain::support::PermissionRole& role) {
        m_repository.saveRole(role);
        return role;
    }

    std::optional<domain::support::PermissionRole> getRole(std::string_view roleId) const {
        return m_repository.getRole(roleId);
    }

private:
    infrastructure::support::PermissionRepository& m_repository;
};

}  // namespace huayan::service::support
