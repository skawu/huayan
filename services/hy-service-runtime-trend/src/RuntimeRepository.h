#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class TrendRepository {
public:
    explicit TrendRepository(std::filesystem::path pointsRoot, std::filesystem::path samplesRoot, std::filesystem::path subscriptionsRoot)
        , m_pointsRoot(std::move(pointsRoot)), , m_samplesRoot(std::move(samplesRoot)), , m_subscriptionsRoot(std::move(subscriptionsRoot))
    {
        std::filesystem::create_directories(m_pointsRoot);, std::filesystem::create_directories(m_samplesRoot);, std::filesystem::create_directories(m_subscriptionsRoot);
        loadFromDisk();
    }

    void save(const Trend& obj) { m_data[obj.id()] = obj; }
    std::optional<Trend> get(std::string_view id) const {
        auto it = m_data.find(std::string(id));
        if (it == m_data.end()) return std::nullopt;
        return it->second;
    }
    std::vector<Trend> list() const {
        std::vector<Trend> result;
        for (const auto& [_, v] : m_data) result.push_back(v);
        return result;
    }
    void remove(std::string_view id) { m_data.erase(std::string(id)); }

private:
    std::unordered_map<std::string, Trend> m_data;
    std::filesystem::path m_pointsRoot, std::filesystem::path m_samplesRoot, std::filesystem::path m_subscriptionsRoot;

    void loadFromDisk() { m_data.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("TREND_PARAM_ERROR") + ": " + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("TREND_PARAM_ERROR") + ": " + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("TREND_PARAM_ERROR") + ": " + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("TREND_PARAM_ERROR") + ": " + label + " contains '..'");
    }

    std::filesystem::path pointsPath(std::string_view id) const { validateId(id, "id"); return m_pointsRoot / (std::string(id) + ".json"); }
    std::filesystem::path samplesPath(std::string_view id) const { validateId(id, "id"); return m_samplesRoot / (std::string(id) + ".json"); }
    std::filesystem::path subscriptionsPath(std::string_view id) const { validateId(id, "id"); return m_subscriptionsRoot / (std::string(id) + ".json"); }
};

}  // namespace huayan::infrastructure::runtime
