#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeActionRepository {
public:
    explicit RuntimeActionRepository(std::filesystem::path executionsRoot)
        , m_executionsRoot(std::move(executionsRoot))
    {
        std::filesystem::create_directories(m_executionsRoot);
        loadFromDisk();
    }

    void save(const RuntimeAction& obj) { m_data[obj.id()] = obj; }
    std::optional<RuntimeAction> get(std::string_view id) const {
        auto it = m_data.find(std::string(id));
        if (it == m_data.end()) return std::nullopt;
        return it->second;
    }
    std::vector<RuntimeAction> list() const {
        std::vector<RuntimeAction> result;
        for (const auto& [_, v] : m_data) result.push_back(v);
        return result;
    }
    void remove(std::string_view id) { m_data.erase(std::string(id)); }

private:
    std::unordered_map<std::string, RuntimeAction> m_data;
    std::filesystem::path m_executionsRoot;

    void loadFromDisk() { m_data.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("ACTION_PARAM_ERROR") + ": " + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("ACTION_PARAM_ERROR") + ": " + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("ACTION_PARAM_ERROR") + ": " + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("ACTION_PARAM_ERROR") + ": " + label + " contains '..'");
    }

    std::filesystem::path executionsPath(std::string_view id) const { validateId(id, "id"); return m_executionsRoot / (std::string(id) + ".json"); }
};

}  // namespace huayan::infrastructure::runtime
