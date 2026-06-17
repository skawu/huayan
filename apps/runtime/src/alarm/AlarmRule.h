#pragma once
/// Huayan V0.5.2.0 — Alarm Rule and Event Models.
///
/// Data structures for alarm rule configuration and alarm event lifecycle.
/// Alarm types: HI (high), HI_HI (high-high), ROC (rate of change)

#include <QString>
#include <QDateTime>
#include <QUuid>
#include <QJsonObject>
#include <QJsonArray>
#include <optional>
#include <vector>

namespace huayan {
namespace alarm {

/// Alarm severity levels
enum class AlarmSeverity : int {
    None     = 0,
    Warning  = 1,
    Critical = 2,
    Emergency = 3
};

inline QString severityToString(AlarmSeverity s) {
    switch (s) {
        case AlarmSeverity::Warning:   return QStringLiteral("warning");
        case AlarmSeverity::Critical:  return QStringLiteral("critical");
        case AlarmSeverity::Emergency: return QStringLiteral("emergency");
        default:                       return QStringLiteral("none");
    }
}

inline AlarmSeverity stringToSeverity(const QString &str) {
    auto s = str.toLower().trimmed();
    if (s == "warning")  return AlarmSeverity::Warning;
    if (s == "critical") return AlarmSeverity::Critical;
    if (s == "emergency") return AlarmSeverity::Emergency;
    return AlarmSeverity::None;
}

/// Alarm rule types
enum class AlarmType : int {
    HI       = 0,  ///< High alarm (value > threshold)
    HI_HI    = 1,  ///< High-high alarm (value > higher threshold)
    ROC      = 2,  ///< Rate of change alarm (|dv/dt| > threshold)
    LO       = 3,  ///< Low alarm (value < threshold, reserved)
    LO_LO    = 4,  ///< Low-low alarm (value < lower threshold, reserved)
    Digital  = 5   ///< Digital/state alarm (value == state, reserved)
};

inline QString alarmTypeToString(AlarmType t) {
    switch (t) {
        case AlarmType::HI:      return QStringLiteral("HI");
        case AlarmType::HI_HI:   return QStringLiteral("HI_HI");
        case AlarmType::ROC:     return QStringLiteral("ROC");
        case AlarmType::LO:      return QStringLiteral("LO");
        case AlarmType::LO_LO:   return QStringLiteral("LO_LO");
        case AlarmType::Digital: return QStringLiteral("Digital");
    }
    return QStringLiteral("unknown");
}

inline std::optional<AlarmType> stringToAlarmType(const QString &str) {
    auto s = str.toUpper().trimmed();
    if (s == "HI")      return AlarmType::HI;
    if (s == "HI_HI")   return AlarmType::HI_HI;
    if (s == "ROC")     return AlarmType::ROC;
    if (s == "LO")      return AlarmType::LO;
    if (s == "LO_LO")   return AlarmType::LO_LO;
    if (s == "DIGITAL") return AlarmType::Digital;
    return std::nullopt;
}

/// Alarm rule: defines conditions that trigger alarm events
struct AlarmRule {
    QString id;             ///< Unique rule ID (UUID)
    QString tagId;          ///< Tag path (area/device/tag)
    AlarmType type = AlarmType::HI;  ///< Alarm type
    double threshold = 0.0; ///< Threshold value
    QString description;    ///< Human-readable description
    AlarmSeverity severity = AlarmSeverity::Warning; ///< Severity level
    bool enabled = true;    ///< Whether the rule is active
    double deadband = 0.0;  ///< Hysteresis/deadband (avoid flapping)
    qint64 createdAt = 0;   ///< Creation timestamp
    qint64 updatedAt = 0;   ///< Last modification timestamp

    // ROC-specific parameters
    double rocInterval = 10.0; ///< Time window in seconds for ROC evaluation

    static AlarmRule create(const QString &tagId, AlarmType type,
                             double threshold, const QString &description,
                             AlarmSeverity severity = AlarmSeverity::Warning,
                             double deadband = 0.0)
    {
        AlarmRule rule;
        rule.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        rule.tagId = tagId;
        rule.type = type;
        rule.threshold = threshold;
        rule.description = description;
        rule.severity = severity;
        rule.enabled = true;
        rule.deadband = deadband;
        rule.createdAt = QDateTime::currentSecsSinceEpoch();
        rule.updatedAt = rule.createdAt;
        return rule;
    }

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["id"] = id;
        obj["tagId"] = tagId;
        obj["type"] = alarmTypeToString(type);
        obj["threshold"] = threshold;
        obj["description"] = description;
        obj["severity"] = severityToString(severity);
        obj["enabled"] = enabled;
        obj["deadband"] = deadband;
        obj["createdAt"] = static_cast<double>(createdAt);
        obj["updatedAt"] = static_cast<double>(updatedAt);
        obj["rocInterval"] = rocInterval;
        return obj;
    }

    static AlarmRule fromJson(const QJsonObject &obj) {
        AlarmRule rule;
        rule.id = obj.value("id").toString();
        rule.tagId = obj.value("tagId").toString();
        rule.type = stringToAlarmType(obj.value("type").toString()).value_or(AlarmType::HI);
        rule.threshold = obj.value("threshold").toDouble();
        rule.description = obj.value("description").toString();
        rule.severity = stringToSeverity(obj.value("severity").toString());
        rule.enabled = obj.value("enabled").toBool(true);
        rule.deadband = obj.value("deadband").toDouble(0.0);
        rule.createdAt = static_cast<qint64>(obj.value("createdAt").toDouble());
        rule.updatedAt = static_cast<qint64>(obj.value("updatedAt").toDouble());
        rule.rocInterval = obj.value("rocInterval").toDouble(10.0);
        return rule;
    }
};

/// Alarm event: a single alarm occurrence
struct AlarmEvent {
    QString id;              ///< Unique event ID (UUID)
    QString ruleId;          ///< Reference to AlarmRule.id
    QString tagId;           ///< Tag path
    double tagValue = 0.0;   ///< Tag value at time of alarm
    AlarmSeverity severity = AlarmSeverity::Warning; ///< Severity
    QString message;         ///< Alarm message
    qint64 timestamp = 0;    ///< When the alarm was raised
    bool acknowledged = false; ///< Whether operator acknowledged
    qint64 acknowledgedAt = 0; ///< When acknowledged
    bool cleared = false;      ///< Whether the alarm condition cleared
    qint64 clearedAt = 0;      ///< When cleared

    static AlarmEvent create(const QString &ruleId, const QString &tagId,
                              double tagValue, AlarmSeverity severity,
                              const QString &message)
    {
        AlarmEvent event;
        event.id = "evt_" + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
        event.ruleId = ruleId;
        event.tagId = tagId;
        event.tagValue = tagValue;
        event.severity = severity;
        event.message = message;
        event.timestamp = QDateTime::currentSecsSinceEpoch();
        event.acknowledged = false;
        event.acknowledgedAt = 0;
        event.cleared = false;
        event.clearedAt = 0;
        return event;
    }

    QJsonObject toJson() const {
        QJsonObject obj;
        obj["id"] = id;
        obj["ruleId"] = ruleId;
        obj["tagId"] = tagId;
        obj["tagValue"] = tagValue;
        obj["severity"] = severityToString(severity);
        obj["message"] = message;
        obj["timestamp"] = static_cast<double>(timestamp);
        obj["acknowledged"] = acknowledged;
        obj["acknowledgedAt"] = static_cast<double>(acknowledgedAt);
        obj["cleared"] = cleared;
        obj["clearedAt"] = static_cast<double>(clearedAt);
        return obj;
    }

    static AlarmEvent fromJson(const QJsonObject &obj) {
        AlarmEvent event;
        event.id = obj.value("id").toString();
        event.ruleId = obj.value("ruleId").toString();
        event.tagId = obj.value("tagId").toString();
        event.tagValue = obj.value("tagValue").toDouble();
        event.severity = stringToSeverity(obj.value("severity").toString());
        event.message = obj.value("message").toString();
        event.timestamp = static_cast<qint64>(obj.value("timestamp").toDouble());
        event.acknowledged = obj.value("acknowledged").toBool();
        event.acknowledgedAt = static_cast<qint64>(obj.value("acknowledgedAt").toDouble());
        event.cleared = obj.value("cleared").toBool();
        event.clearedAt = static_cast<qint64>(obj.value("clearedAt").toDouble());
        return event;
    }
};

} // namespace alarm
} // namespace huayan
