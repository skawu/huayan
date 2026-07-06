#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeAlarmRepository {
public:
    explicit RuntimeAlarmRepository(std::filesystem::path statesRoot, std::filesystem::path eventsRoot)
        , m_statesRoot(std::move(statesRoot)), , m_eventsRoot(std::move(eventsRoot))
    {
        std::filesystem::create_directories(m_statesRoot);, std::filesystem::create_directories(m_eventsRoot);
        loadFromDisk();
    }

    void save(const RuntimeAlarm& obj) { m_data[obj.id()] = obj; }
    std::optional<RuntimeAlarm> get(std::string_view id) const {
        auto it = m_data.find(std::string(id));
        if (it == m_data.end()) return std::nullopt;
        return it->second;
    }
    std::vector<RuntimeAlarm> list() const {
        std::vector<RuntimeAlarm> result;
        for (const auto& [_, v] : m_data) result.push_back(v);
        return result;
    }
    void remove(std::string_view id) { m_data.erase(std::string(id)); }

private:
    std::unordered_map<std::string, RuntimeAlarm> m_data;
    std::filesystem::path m_statesRoot, std::filesystem::path m_eventsRoot;

    void loadFromDisk() { m_data.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("ALARM_PARAM_ERROR") + ": " + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("ALARM_PARAM_ERROR") + ": " + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("ALARM_PARAM_ERROR") + ": " + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("ALARM_PARAM_ERROR") + ": " + label + " contains '..'");
    }

    std::filesystem::path statesPath(std::string_view id) const { validateId(id, "id"); return m_statesRoot / (std::string(id) + ".json"); }
    std::filesystem::path eventsPath(std::string_view id) const { validateId(id, "id"); return m_eventsRoot / (std::string(id) + ".json"); }
};

}  // namespace huayan::infrastructure::runtime
