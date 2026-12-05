#include "RuntimeAuditLog.h"

#include <QJsonDocument>
#include <QMetaObject>
#include <QMetaMethod>
#include <QDebug>

namespace huayan {
namespace audit {

// ═══════════════════════════════════════════════════════════════════
// Construction
// ═══════════════════════════════════════════════════════════════════

RuntimeAuditLog::RuntimeAuditLog(QObject *parent)
    : QObject(parent)
{
    m_entries.reserve(kMaxEntries);
}

// ═══════════════════════════════════════════════════════════════════
// Recording
// ═══════════════════════════════════════════════════════════════════

void RuntimeAuditLog::recordEntry(const AuditEntry &entry)
{
    const QMutexLocker lock(&m_mutex);

    if (m_entries.size() >= kMaxEntries) {
        m_entries.removeFirst();
    }
    m_entries.append(entry);
}

void RuntimeAuditLog::recordEntry(const QString &actionId, const QString &actionType,
                                  bool success, const QString &sourceComponent)
{
    AuditEntry entry;
    entry.actionId = actionId;
    entry.timestamp = QDateTime::currentSecsSinceEpoch();
    entry.actionType = actionType;
    entry.success = success;
    entry.sourceComponent = sourceComponent;
    recordEntry(entry);
}

// ═══════════════════════════════════════════════════════════════════
// Query methods
// ═══════════════════════════════════════════════════════════════════

QVector<AuditEntry> RuntimeAuditLog::queryAll() const
{
    const QMutexLocker lock(&m_mutex);
    return m_entries;
}

QVector<AuditEntry> RuntimeAuditLog::queryByTimeRange(qint64 fromTime, qint64 toTime) const
{
    const QMutexLocker lock(&m_mutex);
    QVector<AuditEntry> result;
    result.reserve(m_entries.size());
    for (const auto &e : m_entries) {
        if (e.timestamp >= fromTime && e.timestamp <= toTime) {
            result.append(e);
        }
    }
    return result;
}

QVector<AuditEntry> RuntimeAuditLog::queryByActionType(const QString &type) const
{
    const QMutexLocker lock(&m_mutex);
    QVector<AuditEntry> result;
    result.reserve(m_entries.size());
    for (const auto &e : m_entries) {
        if (e.actionType == type) {
            result.append(e);
        }
    }
    return result;
}

// ═══════════════════════════════════════════════════════════════════
// Export / management
// ═══════════════════════════════════════════════════════════════════

QJsonArray RuntimeAuditLog::exportJson() const
{
    const QMutexLocker lock(&m_mutex);
    QJsonArray arr;
    for (const auto &e : m_entries) {
        QJsonObject obj;
        obj[QStringLiteral("actionId")]       = e.actionId;
        obj[QStringLiteral("timestamp")]      = e.timestamp;
        obj[QStringLiteral("actionType")]     = e.actionType;
        obj[QStringLiteral("success")]        = e.success;
        obj[QStringLiteral("sourceComponent")]= e.sourceComponent;
        arr.append(obj);
    }
    return arr;
}

void RuntimeAuditLog::clear()
{
    const QMutexLocker lock(&m_mutex);
    m_entries.clear();
    m_typeCache.clear();
}

int RuntimeAuditLog::count() const
{
    const QMutexLocker lock(&m_mutex);
    return m_entries.size();
}

// ═══════════════════════════════════════════════════════════════════
// Signal-driven slots
// ═══════════════════════════════════════════════════════════════════

void RuntimeAuditLog::onActionSubmitted(const QString &actionId, const QString &type,
                                        const QString &tagPath)
{
    Q_UNUSED(tagPath);
    // Submitted is not a successful completion. Recording success=true here
    // left a false audit trail for actions that later failed. Only cache the
    // type; the terminal completed/failed signal records the outcome.
    {
        const QMutexLocker lock(&m_mutex);
        m_typeCache[actionId] = type;
    }
}

void RuntimeAuditLog::onActionCompleted(const QString &actionId, bool success,
                                        const QString &message)
{
    Q_UNUSED(message);
    QString type;
    {
        const QMutexLocker lock(&m_mutex);
        type = m_typeCache.value(actionId);
        m_typeCache.remove(actionId);
    }
    recordEntry(actionId, type, success, QStringLiteral("control"));
}

void RuntimeAuditLog::onActionExecuted(const QString &actionId, const QString &type)
{
    {
        const QMutexLocker lock(&m_mutex);
        m_typeCache[actionId] = type;
    }
    recordEntry(actionId, type, true, QStringLiteral("dataflow"));
}

void RuntimeAuditLog::onActionExecuting(const QString &actionId, const QString &type)
{
    // Executing is not a terminal success either; cache only.
    const QMutexLocker lock(&m_mutex);
    m_typeCache[actionId] = type;
}

void RuntimeAuditLog::onActionFailed(const QString &actionId, const QString &errorMessage)
{
    Q_UNUSED(errorMessage);
    QString type;
    {
        const QMutexLocker lock(&m_mutex);
        type = m_typeCache.value(actionId);
        m_typeCache.remove(actionId);
    }
    recordEntry(actionId, type, false, QStringLiteral("control"));
}

// ═══════════════════════════════════════════════════════════════════
// Static integration helper
// ═══════════════════════════════════════════════════════════════════

RuntimeAuditLog *RuntimeAuditLog::watchActionExecutor(QObject *executor, QObject *parent)
{
    if (!executor) {
        qWarning().noquote() << "[AuditLog] watchActionExecutor: executor is null";
        return nullptr;
    }

    auto *log = new RuntimeAuditLog(parent);
    const QMetaObject *mo = executor->metaObject();

    // ── Connect to huayan::control::DeviceActionExecutor signals ──

    // actionCompleted(QString, bool, QString)
    if (mo->indexOfSignal(QMetaObject::normalizedSignature("actionCompleted(QString,bool,QString)").constData()) >= 0) {
        QObject::connect(executor, SIGNAL(actionCompleted(QString,bool,QString)),
                         log, SLOT(onActionCompleted(QString,bool,QString)));
        qInfo().noquote() << "[AuditLog] connected to actionCompleted";
    }

    // actionSubmitted(QString, QString, QString)
    if (mo->indexOfSignal(QMetaObject::normalizedSignature("actionSubmitted(QString,QString,QString)").constData()) >= 0) {
        QObject::connect(executor, SIGNAL(actionSubmitted(QString,QString,QString)),
                         log, SLOT(onActionSubmitted(QString,QString,QString)));
        qInfo().noquote() << "[AuditLog] connected to actionSubmitted";
    }

    // ── Connect to IActionExecutor / shared ActionExecutor signals ──

    // actionExecuted(QString, QString)
    if (mo->indexOfSignal(QMetaObject::normalizedSignature("actionExecuted(QString,QString)").constData()) >= 0) {
        QObject::connect(executor, SIGNAL(actionExecuted(QString,QString)),
                         log, SLOT(onActionExecuted(QString,QString)));
        qInfo().noquote() << "[AuditLog] connected to actionExecuted";
    }

    // actionExecuting(QString, QString)
    if (mo->indexOfSignal(QMetaObject::normalizedSignature("actionExecuting(QString,QString)").constData()) >= 0) {
        QObject::connect(executor, SIGNAL(actionExecuting(QString,QString)),
                         log, SLOT(onActionExecuting(QString,QString)));
        qInfo().noquote() << "[AuditLog] connected to actionExecuting";
    }

    // ── actionFailed is common to both interfaces ───────────

    if (mo->indexOfSignal(QMetaObject::normalizedSignature("actionFailed(QString,QString)").constData()) >= 0) {
        QObject::connect(executor, SIGNAL(actionFailed(QString,QString)),
                         log, SLOT(onActionFailed(QString,QString)));
        qInfo().noquote() << "[AuditLog] connected to actionFailed";
    }

    return log;
}

} // namespace audit
} // namespace huayan
