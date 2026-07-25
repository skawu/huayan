#pragma once
#include "HistoryRepository.h"
#include <memory>
#include <string_view>

namespace huayan::infrastructure::storage {

class HistoryServiceImpl {
public:
    explicit HistoryServiceImpl(std::shared_ptr<HistoryRepository> repo) : m_repo(std::move(repo)) {}

    void recordAlarm(std::string_view instanceId, std::string_view alarmId, std::string_view payload);
    void recordTrend(std::string_view instanceId, std::string_view pointId, std::string_view payload);
    void recordAction(std::string_view instanceId, std::string_view actionId, std::string_view payload);
    std::vector<domain::storage::HistoryRecord> query(const domain::storage::HistoryQuery& q);

private:
    std::shared_ptr<HistoryRepository> m_repo;
};

}  // namespace huayan::infrastructure::storage
