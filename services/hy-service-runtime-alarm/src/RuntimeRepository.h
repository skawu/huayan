#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeAlarmRepository {
public:
    explicit RuntimeAlarmRepository(std::filesystem::path statesRoot, std::filesystem::path eventsRoot)
        : m_statesRoot(std::move(statesRoot)), m_eventsRoot(std::move(eventsRoot))
    { loadFromDisk(); }

    void saveAlarmState(const domain::runtime::AlarmState& s) { m_states[s.alarmId] = s; }
    std::optional<domain::runtime::AlarmState> getAlarmState(std::string_view id) const {
        validateId(id, "alarmId"); auto it = m_states.find(std::string(id)); if (it == m_states.end()) return std::nullopt; return it->second;
    }
    std::vector<domain::runtime::AlarmState> listActiveAlarms() const {
        std::vector<domain::runtime::AlarmState> r; for (const auto& [_, s] : m_states) if (s.active) r.push_back(s); return r;
    }

private:
    std::filesystem::path m_statesRoot, m_eventsRoot;
    std::unordered_map<std::string, domain::runtime::AlarmState> m_states;
    void loadFromDisk() { m_states.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("ALARM_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("ALARM_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("ALARM_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("ALARM_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::runtime
