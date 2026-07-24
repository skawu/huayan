#include "HistoryServiceImpl.h"

namespace huayan::infrastructure::storage {

void HistoryServiceImpl::recordAlarm(std::string_view instanceId, std::string_view alarmId,
                                      std::string_view payload)
{
    domain::storage::HistoryRecord rec;
    rec.instanceId = std::string(instanceId);
    rec.sourceId   = std::string(alarmId);
    rec.type       = domain::storage::RecordType::alarm;
    rec.payload    = std::string(payload);
    m_repo->write(rec);
}

void HistoryServiceImpl::recordTrend(std::string_view instanceId, std::string_view pointId,
                                      std::string_view payload)
{
    domain::storage::HistoryRecord rec;
    rec.instanceId = std::string(instanceId);
    rec.sourceId   = std::string(pointId);
    rec.type       = domain::storage::RecordType::trend;
    rec.payload    = std::string(payload);
    m_repo->write(rec);
}

void HistoryServiceImpl::recordAction(std::string_view instanceId, std::string_view actionId,
                                       std::string_view payload)
{
    domain::storage::HistoryRecord rec;
    rec.instanceId = std::string(instanceId);
    rec.sourceId   = std::string(actionId);
    rec.type       = domain::storage::RecordType::action;
    rec.payload    = std::string(payload);
    m_repo->write(rec);
}

std::vector<domain::storage::HistoryRecord> HistoryServiceImpl::query(
    const domain::storage::HistoryQuery& q)
{
    return m_repo->query(q);
}

}  // namespace huayan::infrastructure::storage
