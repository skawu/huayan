#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/security/SecurityModels.h>

namespace huayan::infrastructure::security {

class SecurityIdentityRepository {
public:
    explicit SecurityIdentityRepository(std::filesystem::path userRoot, std::filesystem::path roleRoot, std::filesystem::path orgRoot, std::filesystem::path sessionRoot)
        : m_userRoot(std::move(userRoot)), m_roleRoot(std::move(roleRoot)), m_orgRoot(std::move(orgRoot)), m_sessionRoot(std::move(sessionRoot))
    { loadFromDisk(); }

    void saveUser(const domain::security::User& v) { m_users[v.userId] = v; }
    std::optional<domain::security::User> getUser(std::string_view id) const {
        validateId(id, "userId"); auto it = m_users.find(std::string(id)); if (it == m_users.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_userRoot, m_roleRoot, m_orgRoot, m_sessionRoot;
    std::unordered_map<std::string, domain::security::User> m_users;
    void loadFromDisk() { m_users.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("SECURITY_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::security
