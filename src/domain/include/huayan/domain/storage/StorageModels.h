#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::storage {

// ═══════════════════════════════════════════════════════════════════
//  Storage — 历史数据 / 归档
//  负责历史数据、趋势数据、事件数据、告警记录归档、查询、降采样
// ═══════════════════════════════════════════════════════════════════

struct HistoryRecord {
    std::string recordId;
    std::string entityType;     /// tag | object | page | rule | alarm | action
    std::string entityId;
    std::string payload;
    std::int64_t timestamp{0};
};

struct TrendSample {
    std::int64_t t{0};
    double v{0.0};
};

struct TrendArchive {
    std::string pointId;
    std::string name;
    std::string unit;
    std::vector<TrendSample> samples;
    std::int64_t startTime{0};
    std::int64_t endTime{0};
};

struct EventArchive {
    std::string eventId;
    std::string eventType;      /// change | alarm | action | system
    std::string source;
    std::string detail;
    std::int64_t timestamp{0};
};

struct AlarmRecordArchive {
    std::string alarmId;
    std::string instanceId;
    std::string message;
    std::string severity;
    std::int64_t raisedAt{0};
    std::int64_t recoveredAt{0};
};

}  // namespace huayan::domain::storage
