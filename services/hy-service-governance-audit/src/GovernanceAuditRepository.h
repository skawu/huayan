#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/governance/AuditModels.h>

namespace huayan::infrastructure::governance {

class GovernanceAuditRepository {
public:
    explicit GovernanceAuditRepository(std::filesystem::path recordRoot, std::filesystem::path eventRoot)
        : m_recordRoot(std::move(recordRoot)), m_eventRoot(std::move(eventRoot))
    { loadFromDisk(); }

    void saveRecord(const domain::governance::AuditRecord& v) { m_records[v.recordId] = v; }
    std::optional<domain::governance::AuditRecord> getRecord(std::string_view id) const {
        validateId(id, "recordId"); auto it = m_records.find(std::string(id)); if (it == m_records.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_recordRoot, m_eventRoot;
    std::unordered_map<std::string, domain::governance::AuditRecord> m_records;
    void loadFromDisk() { m_records.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::governance
