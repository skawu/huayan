#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeEngineRepository {
public:
    explicit RuntimeEngineRepository(std::filesystem::path instancesRoot, std::filesystem::path contextsRoot)
        , m_instancesRoot(std::move(instancesRoot)), , m_contextsRoot(std::move(contextsRoot))
    {
        std::filesystem::create_directories(m_instancesRoot);, std::filesystem::create_directories(m_contextsRoot);
        loadFromDisk();
    }

    void save(const RuntimeEngine& obj) { m_data[obj.id()] = obj; }
    std::optional<RuntimeEngine> get(std::string_view id) const {
        auto it = m_data.find(std::string(id));
        if (it == m_data.end()) return std::nullopt;
        return it->second;
    }
    std::vector<RuntimeEngine> list() const {
        std::vector<RuntimeEngine> result;
        for (const auto& [_, v] : m_data) result.push_back(v);
        return result;
    }
    void remove(std::string_view id) { m_data.erase(std::string(id)); }

private:
    std::unordered_map<std::string, RuntimeEngine> m_data;
    std::filesystem::path m_instancesRoot, std::filesystem::path m_contextsRoot;

    void loadFromDisk() { m_data.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR") + ": " + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR") + ": " + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR") + ": " + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("ENGINE_PARAM_ERROR") + ": " + label + " contains '..'");
    }

    std::filesystem::path instancesPath(std::string_view id) const { validateId(id, "id"); return m_instancesRoot / (std::string(id) + ".json"); }
    std::filesystem::path contextsPath(std::string_view id) const { validateId(id, "id"); return m_contextsRoot / (std::string(id) + ".json"); }
};

}  // namespace huayan::infrastructure::runtime
