#pragma once

#include <huayan/domain/support/SupportModels.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace huayan::infrastructure::support {

class HealthRepository {
public:
    void saveSubject(const domain::support::HealthSubject& subject) { m_subjects[subject.subjectId] = subject; }
    std::optional<domain::support::HealthSubject> getSubject(std::string_view id) const {
        validateId(id, "subjectId");
        const auto it = m_subjects.find(std::string(id));
        if (it == m_subjects.end()) return std::nullopt;
        return it->second;
    }
    void saveStatus(const domain::support::HealthStatus& status) { m_statuses[status.subjectId] = status; }
    std::optional<domain::support::HealthStatus> getStatus(std::string_view id) const {
        validateId(id, "subjectId");
        const auto it = m_statuses.find(std::string(id));
        if (it == m_statuses.end()) return std::nullopt;
        return it->second;
    }
    std::vector<domain::support::HealthStatus> listStatuses() const {
        std::vector<domain::support::HealthStatus> result;
        for (const auto& item : m_statuses) result.push_back(item.second);
        return result;
    }

private:
    std::unordered_map<std::string, domain::support::HealthSubject> m_subjects;
    std::unordered_map<std::string, domain::support::HealthStatus> m_statuses;
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("HEALTH_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string_view::npos) throw std::runtime_error(std::string("HEALTH_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string_view::npos) throw std::runtime_error(std::string("HEALTH_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string_view::npos) throw std::runtime_error(std::string("HEALTH_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::support
