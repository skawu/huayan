#pragma once
/// Huayan V0.5.2.0 — Alarm Manager header.
///
/// Central alarm management:
/// - Manages alarm rule configuration (CRUD)
/// - Evaluates tag values against rules to generate alarm events
/// - Supports acknowledge/clear lifecycle
/// - Persists rules and events via fcntl-locked JSON files
/// - Exposes alarm data to QML via Q_PROPERTY + signals

#include <QObject>
#include <QString>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMutex>
#include <QVector>
#include <QHash>
#include <QVariantList>
#include <QVariantMap>
#include <memory>

#include "AlarmRule.h"

namespace huayan {
namespace alarm {

class AlarmManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList alarmRules READ alarmRulesAsVariant NOTIFY alarmRulesChanged)
    Q_PROPERTY(QVariantList activeAlarms READ activeAlarmsAsVariant NOTIFY activeAlarmsChanged)
    Q_PROPERTY(QVariantList alarmHistory READ alarmHistoryAsVariant NOTIFY alarmHistoryChanged)
    Q_PROPERTY(int unacknowledgedCount READ unacknowledgedCount NOTIFY activeAlarmsChanged)
    Q_PROPERTY(QString storagePath READ storagePath WRITE setStoragePath NOTIFY storagePathChanged)

public:
    explicit AlarmManager(QObject *parent = nullptr);
    ~AlarmManager() override;

    AlarmManager(const AlarmManager&) = delete;
    AlarmManager& operator=(const AlarmManager&) = delete;

    // ── Rule Management (QML accessible) ─────────────────────────

    /// Add a new alarm rule. Returns the rule ID.
    Q_INVOKABLE QString addRule(const QString &tagId, const QString &type,
                                 double threshold, const QString &description,
                                 const QString &severity = "warning",
                                 double deadband = 0.0);

    /// Remove an alarm rule by ID.
    Q_INVOKABLE bool removeRule(const QString &ruleId);

    /// Enable or disable a rule.
    Q_INVOKABLE bool setRuleEnabled(const QString &ruleId, bool enabled);

    /// Update an existing rule's parameters.
    Q_INVOKABLE bool updateRule(const QString &ruleId, const QString &tagId,
                                 const QString &type, double threshold,
                                 const QString &description,
                                 const QString &severity = "warning",
                                 double deadband = 0.0);

    /// Get all rules.
    Q_INVOKABLE QVariantList allRules() const;

    /// Find rules for a specific tag path.
    Q_INVOKABLE QVariantList rulesForTag(const QString &tagId) const;

    // ── Alarm Event Management (QML accessible) ─────────────────

    /// Acknowledge a single alarm event by ID.
    Q_INVOKABLE bool acknowledgeAlarm(const QString &eventId);

    /// Acknowledge all active (unacknowledged) alarms.
    Q_INVOKABLE int acknowledgeAll();

    /// Get all active (un-acked, un-cleared) alarms.
    Q_INVOKABLE QVariantList activeAlarmsAsVariant() const;

    /// Get alarm history (including cleared).
    Q_INVOKABLE QVariantList alarmHistoryAsVariant() const;

    /// Get alarm rules as variant list.
    Q_INVOKABLE QVariantList alarmRulesAsVariant() const;

    /// Clear an alarm (condition returned to normal).
    Q_INVOKABLE bool clearAlarm(const QString &eventId);

    // ── Tag-driven evaluation ────────────────────────────────────

    /// Evaluate a tag value against all matching rules.
    /// Called by MqttDataBridge when a tag value changes.
    /// Returns list of newly raised alarm event IDs.
    QStringList evaluateTag(const QString &tagPath, double value, qint64 timestamp);

    // ── Persistence ─────────────────────────────────────────────

    /// Load rules and events from disk.
    Q_INVOKABLE void loadFromDisk();

    /// Save rules and events to disk.
    Q_INVOKABLE void saveToDisk();

    /// Set storage directory path.
    Q_INVOKABLE void setStoragePath(const QString &path);

    QString storagePath() const { return m_storagePath; }

    // ── Statistics ──────────────────────────────────────────────

    int unacknowledgedCount() const;
    int totalAlarmCount() const;
    int activeAlarmCount() const;

signals:
    /// Emitted when alarm rules change.
    void alarmRulesChanged();

    /// Emitted when active alarms list changes (new alarm or ack/clear).
    void activeAlarmsChanged();

    /// Emitted when alarm history changes.
    void alarmHistoryChanged();

    /// Emitted when a new alarm is raised.
    void alarmRaised(const QString &eventId, const QString &tagPath,
                     const QString &severity, const QString &message);

    /// Emitted when an alarm is acknowledged by operator.
    void alarmAcknowledged(const QString &eventId, const QString &tagPath);

    /// Emitted when an alarm is cleared (condition returned to normal).
    void alarmCleared(const QString &eventId, const QString &tagPath);

    /// Emitted when storage path changes.
    void storagePathChanged();

private:
    void persistRules();
    void persistEvents();
    void loadRules();
    void loadEvents();
    bool writeJsonFile(const QString &filePath, const QJsonDocument &doc);
    QJsonDocument readJsonFile(const QString &filePath);
    QString rulesFilePath() const;
    QString eventsFilePath() const;

    void raiseAlarm(const AlarmRule &rule, double value,
                    const QString &message, AlarmSeverity severity);
    void clearAlarmForRule(const QString &ruleId);

    // ── State ───────────────────────────────────────────────────
    mutable QMutex m_mutex;

    QVector<AlarmRule> m_rules;
    QVector<AlarmEvent> m_activeEvents;   // Un-cleared alarms
    QVector<AlarmEvent> m_eventHistory;   // All events (including cleared)

    // ROC tracking: tagPath -> {previous value, previous timestamp}
    struct RocState {
        double previousValue = 0.0;
        qint64 previousTimestamp = 0;
        bool initialized = false;
    };
    QHash<QString, RocState> m_rocStates;

    QString m_storagePath = "./alarm_data";
};

} // namespace alarm
} // namespace huayan
