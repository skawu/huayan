#pragma once

#include <string>

namespace huayan::domain::alarm {

struct AlarmEvent {
    std::string id;
    std::string ruleId;
    std::string tagId;
    std::string message;
};

[[nodiscard]] inline bool isValidAlarmEvent(const AlarmEvent& event)
{
    return !event.id.empty() && !event.ruleId.empty() && !event.tagId.empty();
}

}  // namespace huayan::domain::alarm
