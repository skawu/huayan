#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::domain::storage {

enum class RecordType : int {
    alarm  = 0,
    trend  = 1,
    action = 2,
};

inline const char* toString(RecordType t) {
    switch (t) {
        case RecordType::alarm:  return "alarm";
        case RecordType::trend:  return "trend";
        case RecordType::action: return "action";
    }
    return "unknown";
}

struct HistoryRecord {
    std::string recordId;
    std::string instanceId;
    std::string sourceId;
    RecordType  type      = RecordType::alarm;
    std::string payload;
    std::int64_t createdAt = 0;
};

struct HistoryQuery {
    std::string instanceId;
    RecordType  type  = RecordType::alarm;
    std::int64_t from  = 0;
    std::int64_t to    = 0;
    int         limit = 100;
};

}  // namespace huayan::domain::storage
