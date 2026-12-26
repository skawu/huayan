#pragma once

#include "ialarmservice.h"
#include <QtGlobal>
#include <optional>

namespace huayan::runtime::alarm {

// Six canonical numeric comparisons. Runtime and Designer's isolated
// condition trial use the same comparison (including Qt fuzzy equality).
inline std::optional<AlarmCondition> basicAlarmCondition(const QString& symbol)
{
    if (symbol == QLatin1String(">")) return AlarmCondition::GreaterThan;
    if (symbol == QLatin1String("<")) return AlarmCondition::LessThan;
    if (symbol == QLatin1String(">=")) return AlarmCondition::GreaterOrEqual;
    if (symbol == QLatin1String("<=")) return AlarmCondition::LessOrEqual;
    if (symbol == QLatin1String("==")) return AlarmCondition::Equal;
    if (symbol == QLatin1String("!=")) return AlarmCondition::NotEqual;
    return std::nullopt;
}

inline std::optional<bool> evaluateBasicAlarmCondition(
    AlarmCondition condition, double value, double threshold)
{
    switch (condition) {
    case AlarmCondition::GreaterThan: return value > threshold;
    case AlarmCondition::LessThan: return value < threshold;
    case AlarmCondition::GreaterOrEqual: return value >= threshold;
    case AlarmCondition::LessOrEqual: return value <= threshold;
    case AlarmCondition::Equal: return qFuzzyCompare(value, threshold);
    case AlarmCondition::NotEqual: return !qFuzzyCompare(value, threshold);
    default: return std::nullopt;
    }
}

} // namespace huayan::runtime::alarm
