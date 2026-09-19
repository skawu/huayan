#ifndef HUAYAN_CORE_AUDIT_RUNTIMEAUDITLOG_H
#define HUAYAN_CORE_AUDIT_RUNTIMEAUDITLOG_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QVector>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QMutex>
#include <QHash>

namespace huayan {
namespace audit {

/// @brief A single audit log entry recording an action event.
///
/// Captures action identity, type, outcome, source, and wall-clock time
/// to support non-repudiation and post-incident traceability.
struct AuditEntry {
    QString actionId;           ///< Unique action identifier (UUID or model id)
    qint64 timestamp = 0;       ///< Epoch seconds (UTC)
    QString actionType;         ///< "toggle", "setpoint", "writeTag", "setProperty", "switchPage", …
    bool success = false;       ///< Whether the action completed successfully
    QString sourceComponent;    ///< Originating component: "dashboard", "control", "alarm", etc.
};

/// @brief In-memory ring-buffer audit log for Runtime action execution.
///
/// Stores up to kMaxEntries (1000) entries in a fixed-size ring buffer.
/// All public mutation and query methods are thread-safe via QMutex.
///
/// The static watchActionExecutor() helper connects to either the
/// huayan::control::DeviceActionExecutor (runtime) or the shared ActionExecutor
/// (IActionExecutor) signals and automatically records audit entries.
class HUAYANSHARED_EXPORT RuntimeAuditLog : public QObject
{
    Q_OBJECT

public:
    explicit RuntimeAuditLog(QObject *parent = nullptr);
    ~RuntimeAuditLog() override = default;

    /// @brief Record a single audit entry.
    /// @param entry  The entry to record.
    ///
    /// If the ring buffer is full, the oldest entry is discarded.
    void recordEntry(const AuditEntry &entry);

    // ── Query methods ───────────────────────────────────────────

    /// @brief Return all entries.
    QVector<AuditEntry> queryAll() const;

    /// @brief Return entries whose timestamp falls in [fromTime, toTime] (epoch seconds).
    QVector<AuditEntry> queryByTimeRange(qint64 fromTime, qint64 toTime) const;

    /// @brief Return entries matching the given action type.
    QVector<AuditEntry> queryByActionType(const QString &type) const;

    // ── Export / management ─────────────────────────────────────

    /// @brief Serialize all entries as a JSON array.
    QJsonArray exportJson() const;

    /// @brief Remove all entries.
    void clear();

    /// @brief Current number of stored entries.
    int count() const;

    /// @brief Maximum capacity of the ring buffer.
    int capacity() const { return kMaxEntries; }

    // ── Integration helper ──────────────────────────────────────

    /// @brief Watch an action executor's signals and automatically record audit entries.
    ///
    /// Supports both:
    ///   - huayan::control::DeviceActionExecutor (runtime device control)
    ///     signals: actionCompleted, actionSubmitted, actionFailed
    ///   - IActionExecutor (shared data-flow executor)
    ///     signals: actionExecuting, actionExecuted, actionFailed
    ///
    /// Signal detection is based on QMetaObject lookup, so no casts are required.
    ///
    /// @param executor  The action executor QObject to watch.
    /// @param parent    Optional parent for the created RuntimeAuditLog.
    /// @return A pointer to the created RuntimeAuditLog instance.
    static RuntimeAuditLog *watchActionExecutor(QObject *executor, QObject *parent = nullptr);

private slots:
    // Slots for huayan::control::DeviceActionExecutor (runtime)
    void onActionSubmitted(const QString &actionId, const QString &type, const QString &tagPath);
    void onActionCompleted(const QString &actionId, bool success, const QString &message);

    // Slots for IActionExecutor (shared)
    void onActionExecuted(const QString &actionId, const QString &type);
    void onActionExecuting(const QString &actionId, const QString &type);

    // Common slot (both executors emit actionFailed)
    void onActionFailed(const QString &actionId, const QString &errorMessage);

private:
    static constexpr int kMaxEntries = 1000;

    /// @brief Internal helper to record with an auto-generated timestamp.
    void recordEntry(const QString &actionId, const QString &actionType,
                     bool success, const QString &sourceComponent);

    QVector<AuditEntry> m_entries;        ///< Ring-buffer storage
    mutable QMutex m_mutex;               ///< Thread-safety guard
    QHash<QString, QString> m_typeCache;  ///< actionId → actionType (for completed/failed lookups)
};

} // namespace audit
} // namespace huayan

#endif // HUAYAN_CORE_AUDIT_RUNTIMEAUDITLOG_H
