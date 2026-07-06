#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeRuleRepository {
public:
    explicit RuntimeRuleRepository(std::filesystem::path evaluationsRoot)
        , m_evaluationsRoot(std::move(evaluationsRoot))
    {
        std::filesystem::create_directories(m_evaluationsRoot);
        loadFromDisk();
    }

    void save(const RuntimeRule& obj) { m_data[obj.id()] = obj; }
    std::optional<RuntimeRule> get(std::string_view id) const {
        auto it = m_data.find(std::string(id));
        if (it == m_data.end()) return std::nullopt;
        return it->second;
    }
    std::vector<RuntimeRule> list() const {
        std::vector<RuntimeRule> result;
        for (const auto& [_, v] : m_data) result.push_back(v);
        return result;
    }
    void remove(std::string_view id) { m_data.erase(std::string(id)); }

private:
    std::unordered_map<std::string, RuntimeRule> m_data;
    std::filesystem::path m_evaluationsRoot;

    void loadFromDisk() { m_data.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("RULE_PARAM_ERROR") + ": " + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("RULE_PARAM_ERROR") + ": " + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("RULE_PARAM_ERROR") + ": " + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("RULE_PARAM_ERROR") + ": " + label + " contains '..'");
    }

    std::filesystem::path evaluationsPath(std::string_view id) const { validateId(id, "id"); return m_evaluationsRoot / (std::string(id) + ".json"); }
};

}  // namespace huayan::infrastructure::runtime
