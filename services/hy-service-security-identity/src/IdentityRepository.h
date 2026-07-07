#pragma once

#include <huayan/domain/support/SupportModels.h>

#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace huayan::infrastructure::support {

class IdentityRepository {
public:
    void saveSubject(const domain::support::IdentitySubject& subject) { m_subjects[subject.subjectId] = subject; }
    std::optional<domain::support::IdentitySubject> getSubject(std::string_view id) const {
        validateId(id, "subjectId");
        const auto it = m_subjects.find(std::string(id));
        if (it == m_subjects.end()) return std::nullopt;
        return it->second;
    }
    std::vector<domain::support::IdentitySubject> listSubjects() const {
        std::vector<domain::support::IdentitySubject> result;
        for (const auto& item : m_subjects) result.push_back(item.second);
        return result;
    }
    void saveSession(const domain::support::LoginSession& session) { m_sessions[session.sessionId] = session; }
    std::optional<domain::support::LoginSession> getSession(std::string_view id) const {
        validateId(id, "sessionId");
        const auto it = m_sessions.find(std::string(id));
        if (it == m_sessions.end()) return std::nullopt;
        return it->second;
    }

private:
    std::unordered_map<std::string, domain::support::IdentitySubject> m_subjects;
    std::unordered_map<std::string, domain::support::LoginSession> m_sessions;
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("IDENTITY_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string_view::npos) throw std::runtime_error(std::string("IDENTITY_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string_view::npos) throw std::runtime_error(std::string("IDENTITY_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string_view::npos) throw std::runtime_error(std::string("IDENTITY_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::support
