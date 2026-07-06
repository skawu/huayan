#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeStateRepository {
public:
    explicit RuntimeStateRepository(std::filesystem::path valuesRoot, std::filesystem::path snapshotsRoot, std::filesystem::path subscriptionsRoot)
        , m_valuesRoot(std::move(valuesRoot)), , m_snapshotsRoot(std::move(snapshotsRoot)), , m_subscriptionsRoot(std::move(subscriptionsRoot))
    {
        std::filesystem::create_directories(m_valuesRoot);, std::filesystem::create_directories(m_snapshotsRoot);, std::filesystem::create_directories(m_subscriptionsRoot);
        loadFromDisk();
    }

    void save(const RuntimeState& obj) { m_data[obj.id()] = obj; }
    std::optional<RuntimeState> get(std::string_view id) const {
        auto it = m_data.find(std::string(id));
        if (it == m_data.end()) return std::nullopt;
        return it->second;
    }
    std::vector<RuntimeState> list() const {
        std::vector<RuntimeState> result;
        for (const auto& [_, v] : m_data) result.push_back(v);
        return result;
    }
    void remove(std::string_view id) { m_data.erase(std::string(id)); }

private:
    std::unordered_map<std::string, RuntimeState> m_data;
    std::filesystem::path m_valuesRoot, std::filesystem::path m_snapshotsRoot, std::filesystem::path m_subscriptionsRoot;

    void loadFromDisk() { m_data.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("STATE_PARAM_ERROR") + ": " + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("STATE_PARAM_ERROR") + ": " + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("STATE_PARAM_ERROR") + ": " + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("STATE_PARAM_ERROR") + ": " + label + " contains '..'");
    }

    std::filesystem::path valuesPath(std::string_view id) const { validateId(id, "id"); return m_valuesRoot / (std::string(id) + ".json"); }
    std::filesystem::path snapshotsPath(std::string_view id) const { validateId(id, "id"); return m_snapshotsRoot / (std::string(id) + ".json"); }
    std::filesystem::path subscriptionsPath(std::string_view id) const { validateId(id, "id"); return m_subscriptionsRoot / (std::string(id) + ".json"); }
};

}  // namespace huayan::infrastructure::runtime
