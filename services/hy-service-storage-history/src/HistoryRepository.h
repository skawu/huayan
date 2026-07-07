#pragma once

#include <huayan/domain/support/SupportModels.h>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace huayan::infrastructure::support {

class HistoryRepository {
public:
    void savePoint(const domain::support::HistoryPoint& point) { m_points[point.pointId] = point; }
    std::optional<domain::support::HistoryPoint> getPoint(std::string_view id) const {
        validateId(id, "pointId");
        const auto it = m_points.find(std::string(id));
        if (it == m_points.end()) return std::nullopt;
        return it->second;
    }
    void saveSample(const domain::support::HistorySample& sample) { m_samples.push_back(sample); }
    std::vector<domain::support::HistorySample> listSamples() const { return m_samples; }

private:
    std::unordered_map<std::string, domain::support::HistoryPoint> m_points;
    std::vector<domain::support::HistorySample> m_samples;
    static void validateId(std::string_view id, const char* label) {
        if (id.empty()) throw std::runtime_error(std::string("HISTORY_PARAM_ERROR: ") + label + " is empty");
        if (id.find('/') != std::string_view::npos) throw std::runtime_error(std::string("HISTORY_PARAM_ERROR: ") + label + " contains '/'");
        if (id.find('\\') != std::string_view::npos) throw std::runtime_error(std::string("HISTORY_PARAM_ERROR: ") + label + " contains '\\'");
        if (id.find("..") != std::string_view::npos) throw std::runtime_error(std::string("HISTORY_PARAM_ERROR: ") + label + " contains '..'");
    }
};

}  // namespace huayan::infrastructure::support
