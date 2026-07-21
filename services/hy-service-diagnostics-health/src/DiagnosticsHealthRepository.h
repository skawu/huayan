#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/diagnostics/DiagnosticsModels.h>

namespace huayan::infrastructure::diagnostics {

class DiagnosticsHealthRepository {
public:
    explicit DiagnosticsHealthRepository(std::filesystem::path healthRoot, std::filesystem::path connRoot, std::filesystem::path qualityRoot, std::filesystem::path eventRoot)
        : m_healthRoot(std::move(healthRoot)), m_connRoot(std::move(connRoot)), m_qualityRoot(std::move(qualityRoot)), m_eventRoot(std::move(eventRoot))
    { loadFromDisk(); }

    void saveHealth(const domain::diagnostics::ServiceHealth& v) { m_health[v.serviceName] = v; }
    std::optional<domain::diagnostics::ServiceHealth> getHealth(std::string_view id) const {
        validateId(id, "serviceName"); auto it = m_health.find(std::string(id)); if (it == m_health.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_healthRoot, m_connRoot, m_qualityRoot, m_eventRoot;
    std::unordered_map<std::string, domain::diagnostics::ServiceHealth> m_health;
    void loadFromDisk() { m_health.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("DIAG_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("DIAG_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("DIAG_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("DIAG_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::diagnostics
