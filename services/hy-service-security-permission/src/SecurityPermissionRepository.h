#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/security/SecurityModels.h>

namespace huayan::infrastructure::security {

class SecurityPermissionRepository {
public:
    explicit SecurityPermissionRepository(std::filesystem::path policyRoot, std::filesystem::path grantRoot, std::filesystem::path scopeRoot)
        : m_policyRoot(std::move(policyRoot)), m_grantRoot(std::move(grantRoot)), m_scopeRoot(std::move(scopeRoot))
    { loadFromDisk(); }

    void savePolicy(const domain::security::PermissionPolicy& v) { m_policies[v.policyId] = v; }
    std::optional<domain::security::PermissionPolicy> getPolicy(std::string_view id) const {
        validateId(id, "policyId"); auto it = m_policies.find(std::string(id)); if (it == m_policies.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_policyRoot, m_grantRoot, m_scopeRoot;
    std::unordered_map<std::string, domain::security::PermissionPolicy> m_policies;
    void loadFromDisk() { m_policies.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::security
