#pragma once

#include <huayan/domain/support/SupportModels.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace huayan::infrastructure::support {

class PermissionRepository {
public:
    void saveRole(const domain::support::PermissionRole& role) { m_roles[role.roleId] = role; }
    std::optional<domain::support::PermissionRole> getRole(std::string_view id) const {
        validateId(id, "roleId");
        const auto it = m_roles.find(std::string(id));
        if (it == m_roles.end()) return std::nullopt;
        return it->second;
    }
    std::vector<domain::support::PermissionRole> listRoles() const {
        std::vector<domain::support::PermissionRole> result;
        for (const auto& item : m_roles) result.push_back(item.second);
        return result;
    }

private:
    std::unordered_map<std::string, domain::support::PermissionRole> m_roles;
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("PERMISSION_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string_view::npos) throw std::runtime_error(std::string("PERMISSION_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string_view::npos) throw std::runtime_error(std::string("PERMISSION_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string_view::npos) throw std::runtime_error(std::string("PERMISSION_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::support
