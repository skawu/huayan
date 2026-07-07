#pragma once

#include <huayan/domain/support/SupportModels.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace huayan::infrastructure::support {

class AuditRepository {
public:
    void saveEvent(const domain::support::AuditEvent& event) { m_events[event.eventId] = event; }
    std::optional<domain::support::AuditEvent> getEvent(std::string_view id) const {
        validateId(id, "eventId");
        const auto it = m_events.find(std::string(id));
        if (it == m_events.end()) return std::nullopt;
        return it->second;
    }
    std::vector<domain::support::AuditEvent> listEvents() const {
        std::vector<domain::support::AuditEvent> result;
        for (const auto& item : m_events) result.push_back(item.second);
        return result;
    }

private:
    std::unordered_map<std::string, domain::support::AuditEvent> m_events;
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string_view::npos) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string_view::npos) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string_view::npos) throw std::runtime_error(std::string("AUDIT_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::support
