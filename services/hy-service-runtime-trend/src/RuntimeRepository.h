#include <optional>
#pragma once
#include <filesystem>
#include <string>
#include <unordered_map>
#include <huayan/domain/runtime/RuntimeModels.h>

namespace huayan::infrastructure::runtime {

class RuntimeTrendRepository {
public:
    explicit RuntimeTrendRepository(std::filesystem::path pointsRoot, std::filesystem::path samplesRoot, std::filesystem::path subscriptionsRoot)
        : m_pointsRoot(std::move(pointsRoot)), m_samplesRoot(std::move(samplesRoot)), m_subscriptionsRoot(std::move(subscriptionsRoot))
    { loadFromDisk(); }

    void savePoint(const domain::runtime::TrendPoint& p) { m_points[p.pointId] = p; }
    std::optional<domain::runtime::TrendPoint> getPoint(std::string_view id) const {
        validateId(id, "pointId"); auto it = m_points.find(std::string(id)); if (it == m_points.end()) return std::nullopt; return it->second;
    }

private:
    std::filesystem::path m_pointsRoot, m_samplesRoot, m_subscriptionsRoot;
    std::unordered_map<std::string, domain::runtime::TrendPoint> m_points;
    void loadFromDisk() { m_points.clear(); }
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("TREND_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("TREND_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("TREND_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("TREND_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::runtime
