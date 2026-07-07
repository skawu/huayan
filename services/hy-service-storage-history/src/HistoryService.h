#pragma once

#include "HistoryRepository.h"

namespace huayan::service::support {

class HistoryService {
public:
    explicit HistoryService(infrastructure::support::HistoryRepository& repository) : m_repository(repository) {}

    domain::support::HistoryPoint registerPoint(const domain::support::HistoryPoint& point) {
        m_repository.savePoint(point);
        return point;
    }

    std::optional<domain::support::HistoryPoint> getPoint(std::string_view pointId) const {
        return m_repository.getPoint(pointId);
    }

    void appendSample(const domain::support::HistorySample& sample) {
        m_repository.saveSample(sample);
    }

private:
    infrastructure::support::HistoryRepository& m_repository;
};

}  // namespace huayan::service::support
