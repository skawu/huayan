/// Huayan V0.5.2.0 — AlarmManager implementation.
///
/// Uses fcntl file locking for JSON persistence (same pattern as marketplace storage).
/// Rule evaluation: HI (value > threshold), HI_HI (value > higher threshold),
/// ROC (rate of change exceeds limit).

#include "AlarmManager.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QDateTime>
#include <cmath>

#ifndef Q_OS_WIN
#include <fcntl.h>
#include <unistd.h>
#endif

namespace huayan {
namespace alarm {

// ══════════════════════════════════════════════════════════════════
// Construction / Destruction
// ══════════════════════════════════════════════════════════════════

AlarmManager::AlarmManager(QObject *parent)
    : QObject(parent)
{
    qInfo() << "AlarmManager initialized, storage:" << m_storagePath;
}

AlarmManager::~AlarmManager()
{
    saveToDisk();
    qInfo() << "AlarmManager shut down, active alarms:" << m_activeEvents.size()
            << "history:" << m_eventHistory.size();
}

// ══════════════════════════════════════════════════════════════════
// Rule Management
// ══════════════════════════════════════════════════════════════════

QString AlarmManager::addRule(const QString &tagId, const QString &type,
                               double threshold, const QString &description,
                               const QString &severity, double deadband)
{
    auto optType = stringToAlarmType(type);
    if (!optType.has_value()) {
        qWarning() << "AlarmManager: unknown rule type:" << type;
        return {};
    }

    AlarmSeverity sev = stringToSeverity(severity);
    if (sev == AlarmSeverity::None) sev = AlarmSeverity::Warning;

    auto rule = AlarmRule::create(tagId, optType.value(), threshold,
                                   description, sev, deadband);

    {
        QMutexLocker lock(&m_mutex);
        m_rules.append(rule);
        persistRules();
    }

    emit alarmRulesChanged();
    qInfo() << "AlarmManager: added rule" << rule.id
            << "type:" << type << "tag:" << tagId
            << "threshold:" << threshold;

    return rule.id;
}

bool AlarmManager::removeRule(const QString &ruleId)
{
    QMutexLocker lock(&m_mutex);
    for (int i = 0; i < m_rules.size(); ++i) {
        if (m_rules[i].id == ruleId) {
            m_rules.removeAt(i);
            persistRules();
            lock.unlock();
            emit alarmRulesChanged();
            return true;
        }
    }
    return false;
}

bool AlarmManager::setRuleEnabled(const QString &ruleId, bool enabled)
{
    QMutexLocker lock(&m_mutex);
    for (auto &rule : m_rules) {
        if (rule.id == ruleId) {
            if (rule.enabled == enabled) return true;
            rule.enabled = enabled;
            rule.updatedAt = QDateTime::currentSecsSinceEpoch();
            persistRules();
            lock.unlock();
            emit alarmRulesChanged();
            return true;
        }
    }
    return false;
}

bool AlarmManager::updateRule(const QString &ruleId, const QString &tagId,
                               const QString &type, double threshold,
                               const QString &description,
                               const QString &severity, double deadband)
{
    auto optType = stringToAlarmType(type);
    if (!optType.has_value()) return false;

    AlarmSeverity sev = stringToSeverity(severity);
    if (sev == AlarmSeverity::None) sev = AlarmSeverity::Warning;

    QMutexLocker lock(&m_mutex);
    for (auto &rule : m_rules) {
        if (rule.id == ruleId) {
            rule.tagId = tagId;
            rule.type = optType.value();
            rule.threshold = threshold;
            rule.description = description;
            rule.severity = sev;
            rule.deadband = deadband;
            rule.updatedAt = QDateTime::currentSecsSinceEpoch();
            // Re-evaluate active alarms for this rule
            persistRules();
            lock.unlock();
            emit alarmRulesChanged();
            return true;
        }
    }
    return false;
}

QVariantList AlarmManager::allRules() const
{
    return alarmRulesAsVariant();
}

QVariantList AlarmManager::rulesForTag(const QString &tagId) const
{
    QMutexLocker lock(&m_mutex);
    QVariantList result;
    for (const auto &rule : m_rules) {
        if (rule.tagId == tagId) {
            result.append(rule.toJson().toVariantMap());
        }
    }
    return result;
}

// ══════════════════════════════════════════════════════════════════
// Alarm Event Management
// ══════════════════════════════════════════════════════════════════

bool AlarmManager::acknowledgeAlarm(const QString &eventId)
{
    QMutexLocker lock(&m_mutex);

    // Check active events
    for (auto &evt : m_activeEvents) {
        if (evt.id == eventId && !evt.acknowledged) {
            evt.acknowledged = true;
            evt.acknowledgedAt = QDateTime::currentSecsSinceEpoch();

            // Also update in history
            for (auto &h : m_eventHistory) {
                if (h.id == eventId) {
                    h.acknowledged = true;
                    h.acknowledgedAt = evt.acknowledgedAt;
                    break;
                }
            }

            persistEvents();
            lock.unlock();
            emit activeAlarmsChanged();
            emit alarmAcknowledged(eventId, evt.tagId);
            return true;
        }
    }
    return false;
}

int AlarmManager::acknowledgeAll()
{
    QMutexLocker lock(&m_mutex);
    int count = 0;
    qint64 now = QDateTime::currentSecsSinceEpoch();

    for (auto &evt : m_activeEvents) {
        if (!evt.acknowledged) {
            evt.acknowledged = true;
            evt.acknowledgedAt = now;
            count++;
        }
    }

    // Update history
    for (auto &h : m_eventHistory) {
        if (!h.acknowledged) {
            h.acknowledged = true;
            h.acknowledgedAt = now;
        }
    }

    if (count > 0) {
        persistEvents();
        lock.unlock();
        emit activeAlarmsChanged();
    }

    return count;
}

bool AlarmManager::clearAlarm(const QString &eventId)
{
    QMutexLocker lock(&m_mutex);
    qint64 now = QDateTime::currentSecsSinceEpoch();

    for (int i = 0; i < m_activeEvents.size(); ++i) {
        if (m_activeEvents[i].id == eventId) {
            m_activeEvents[i].cleared = true;
            m_activeEvents[i].clearedAt = now;

            // Update history
            for (auto &h : m_eventHistory) {
                if (h.id == eventId) {
                    h.cleared = true;
                    h.clearedAt = now;
                    break;
                }
            }

            m_activeEvents.removeAt(i);
            persistEvents();
            lock.unlock();
            emit activeAlarmsChanged();
            emit alarmCleared(eventId, QString());
            return true;
        }
    }
    return false;
}

// ══════════════════════════════════════════════════════════════════
// Tag-driven evaluation
// ══════════════════════════════════════════════════════════════════

QStringList AlarmManager::evaluateTag(const QString &tagPath, double value,
                                       qint64 timestamp)
{
    QStringList raisedIds;

    // Find matching rules
    QVector<AlarmRule> matchingRules;
    {
        QMutexLocker lock(&m_mutex);
        for (const auto &rule : m_rules) {
            if (rule.enabled && rule.tagId == tagPath) {
                matchingRules.append(rule);
            }
        }
    }

    if (matchingRules.isEmpty()) return raisedIds;

    for (const auto &rule : matchingRules) {
        bool triggered = false;
        QString message;
        AlarmSeverity severity = rule.severity;

        switch (rule.type) {
            case AlarmType::HI:
                if (value > rule.threshold) {
                    triggered = true;
                    message = QString("%1 HI: value %2 exceeds %3")
                        .arg(rule.description)
                        .arg(value, 0, 'f', 2)
                        .arg(rule.threshold, 0, 'f', 2);
                }
                break;

            case AlarmType::HI_HI:
                if (value > rule.threshold) {
                    triggered = true;
                    severity = AlarmSeverity::Emergency;
                    message = QString("%1 HI_HI: value %2 exceeds %3 (EMERGENCY)")
                        .arg(rule.description)
                        .arg(value, 0, 'f', 2)
                        .arg(rule.threshold, 0, 'f', 2);
                }
                break;

            case AlarmType::ROC: {
                // Rate of change: |(current - previous) / delta_t|
                RocState &state = m_rocStates[tagPath];
                if (state.initialized && timestamp > state.previousTimestamp) {
                    double deltaT = static_cast<double>(timestamp - state.previousTimestamp);
                    if (deltaT > 0) {
                        double rate = std::abs((value - state.previousValue) / deltaT);
                        if (rate > rule.threshold) {
                            triggered = true;
                            message = QString("%1 ROC: rate %2 exceeds %3 per second")
                                .arg(rule.description)
                                .arg(rate, 0, 'f', 4)
                                .arg(rule.threshold, 0, 'f', 4);
                        }
                    }
                }
                // Always update ROC state
                state.previousValue = value;
                state.previousTimestamp = timestamp;
                state.initialized = true;
                break;
            }

            default:
                break;
        }

        if (triggered) {
            // Check if already active for this rule (avoid duplicate)
            bool alreadyActive = false;
            QString existingEventId;
            {
                QMutexLocker lock(&m_mutex);
                for (const auto &evt : m_activeEvents) {
                    if (evt.ruleId == rule.id && !evt.cleared) {
                        // Check deadband: if within deadband, don't re-alarm
                        if (rule.deadband > 0.0 &&
                            std::abs(evt.tagValue - value) < rule.deadband) {
                            alreadyActive = true;
                            break;
                        }
                        // Update the existing active event's value
                        alreadyActive = true;
                        existingEventId = evt.id;
                        break;
                    }
                }
            }

            if (!alreadyActive) {
                raiseAlarm(rule, value, message, severity);
                raisedIds.append(rule.id);
            }
        } else {
            // Condition returned to normal — clear active alarm for this rule
            clearAlarmForRule(rule.id);
        }
    }

    return raisedIds;
}

// ══════════════════════════════════════════════════════════════════
// Properties
// ══════════════════════════════════════════════════════════════════

int AlarmManager::unacknowledgedCount() const
{
    QMutexLocker lock(&m_mutex);
    int count = 0;
    for (const auto &evt : m_activeEvents) {
        if (!evt.acknowledged) count++;
    }
    return count;
}

int AlarmManager::totalAlarmCount() const
{
    QMutexLocker lock(&m_mutex);
    return m_eventHistory.size();
}

int AlarmManager::activeAlarmCount() const
{
    QMutexLocker lock(&m_mutex);
    return m_activeEvents.size();
}

QVariantList AlarmManager::alarmRulesAsVariant() const
{
    QMutexLocker lock(&m_mutex);
    QVariantList result;
    for (const auto &rule : m_rules) {
        result.append(rule.toJson().toVariantMap());
    }
    return result;
}

QVariantList AlarmManager::activeAlarmsAsVariant() const
{
    QMutexLocker lock(&m_mutex);
    QVariantList result;
    for (const auto &evt : m_activeEvents) {
        result.append(evt.toJson().toVariantMap());
    }
    return result;
}

QVariantList AlarmManager::alarmHistoryAsVariant() const
{
    QMutexLocker lock(&m_mutex);
    QVariantList result;
    for (const auto &evt : m_eventHistory) {
        result.append(evt.toJson().toVariantMap());
    }
    return result;
}

// ══════════════════════════════════════════════════════════════════
// Persistence
// ══════════════════════════════════════════════════════════════════

void AlarmManager::loadFromDisk()
{
    loadRules();
    loadEvents();
}

void AlarmManager::saveToDisk()
{
    persistRules();
    persistEvents();
}

void AlarmManager::setStoragePath(const QString &path)
{
    if (m_storagePath == path) return;
    m_storagePath = path;
    emit storagePathChanged();
}

void AlarmManager::persistRules()
{
    if (m_storagePath.isEmpty()) return;

    QJsonArray arr;
    for (const auto &rule : m_rules) {
        arr.append(rule.toJson());
    }
    QJsonDocument doc(arr);
    writeJsonFile(rulesFilePath(), doc);
}

void AlarmManager::persistEvents()
{
    if (m_storagePath.isEmpty()) return;

    QJsonObject root;
    QJsonArray active;
    for (const auto &evt : m_activeEvents) {
        active.append(evt.toJson());
    }
    QJsonArray history;
    for (const auto &evt : m_eventHistory) {
        history.append(evt.toJson());
    }
    root["activeAlarms"] = active;
    root["alarmHistory"] = history;
    QJsonDocument doc(root);
    writeJsonFile(eventsFilePath(), doc);
}

void AlarmManager::loadRules()
{
    QJsonDocument doc = readJsonFile(rulesFilePath());
    if (doc.isNull() || !doc.isArray()) return;

    QMutexLocker lock(&m_mutex);
    m_rules.clear();
    QJsonArray arr = doc.array();
    for (const auto &val : arr) {
        if (val.isObject()) {
            m_rules.append(AlarmRule::fromJson(val.toObject()));
        }
    }
    qInfo() << "AlarmManager: loaded" << m_rules.size() << "rules";
}

void AlarmManager::loadEvents()
{
    QJsonDocument doc = readJsonFile(eventsFilePath());
    if (doc.isNull() || !doc.isObject()) return;

    QMutexLocker lock(&m_mutex);
    m_activeEvents.clear();
    m_eventHistory.clear();

    QJsonObject root = doc.object();

    QJsonArray active = root.value("activeAlarms").toArray();
    for (const auto &val : active) {
        if (val.isObject()) {
            m_activeEvents.append(AlarmEvent::fromJson(val.toObject()));
        }
    }

    QJsonArray history = root.value("alarmHistory").toArray();
    for (const auto &val : history) {
        if (val.isObject()) {
            m_eventHistory.append(AlarmEvent::fromJson(val.toObject()));
        }
    }

    qInfo() << "AlarmManager: loaded" << m_activeEvents.size()
            << "active," << m_eventHistory.size() << "history events";
}

bool AlarmManager::writeJsonFile(const QString &filePath, const QJsonDocument &doc)
{
    // Ensure directory exists
    QDir dir = QFileInfo(filePath).absoluteDir();
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    // Write to temp file first, then atomic rename
    QString tmpPath = filePath + ".tmp";
    QFile tmpFile(tmpPath);
    if (!tmpFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "AlarmManager: cannot write" << tmpPath;
        return false;
    }

#ifndef Q_OS_WIN
    // Advisory lock for POSIX platforms.
    int fd = tmpFile.handle();
    struct flock fl;
    fl.l_type = F_WRLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start = 0;
    fl.l_len = 0;
    if (fcntl(fd, F_SETLK, &fl) == -1) {
        qWarning() << "AlarmManager: fcntl lock failed for" << tmpPath;
        // Continue anyway — non-blocking advisory
    }
#endif

    tmpFile.write(doc.toJson(QJsonDocument::Indented));
    tmpFile.flush();

#ifndef Q_OS_WIN
    fl.l_type = F_UNLCK;
    fcntl(fd, F_SETLK, &fl);
#endif
    tmpFile.close();

    // Atomic rename
    QFile::remove(filePath);
    if (!QFile::rename(tmpPath, filePath)) {
        qWarning() << "AlarmManager: rename failed" << tmpPath << "->" << filePath;
        return false;
    }

    return true;
}

QJsonDocument AlarmManager::readJsonFile(const QString &filePath)
{
    QFile file(filePath);
    if (!file.exists()) {
        return QJsonDocument();
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "AlarmManager: cannot read" << filePath;
        return QJsonDocument();
    }

#ifndef Q_OS_WIN
    int fd = file.handle();
    struct flock fl;
    fl.l_type = F_RDLCK;
    fl.l_whence = SEEK_SET;
    fl.l_start = 0;
    fl.l_len = 0;
    fcntl(fd, F_SETLK, &fl);
#endif

    QByteArray data = file.readAll();

#ifndef Q_OS_WIN
    fl.l_type = F_UNLCK;
    fcntl(fd, F_SETLK, &fl);
#endif
    file.close();

    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "AlarmManager: JSON parse error in" << filePath
                   << ":" << err.errorString();
        return QJsonDocument();
    }

    return doc;
}

QString AlarmManager::rulesFilePath() const
{
    return m_storagePath + "/alarm_rules.json";
}

QString AlarmManager::eventsFilePath() const
{
    return m_storagePath + "/alarm_events.json";
}

// ══════════════════════════════════════════════════════════════════
// Private helpers
// ══════════════════════════════════════════════════════════════════

void AlarmManager::raiseAlarm(const AlarmRule &rule, double value,
                                const QString &message, AlarmSeverity severity)
{
    auto event = AlarmEvent::create(rule.id, rule.tagId, value, severity, message);

    {
        QMutexLocker lock(&m_mutex);
        m_activeEvents.prepend(event);
        m_eventHistory.prepend(event);
        persistEvents();
    }

    emit activeAlarmsChanged();
    emit alarmRaised(event.id, event.tagId, severityToString(severity), message);

    qInfo() << "AlarmManager: RAISED" << severityToString(severity)
            << "alarm for" << rule.tagId
            << "value=" << value
            << "-" << message;
}

void AlarmManager::clearAlarmForRule(const QString &ruleId)
{
    bool changed = false;
    qint64 now = QDateTime::currentSecsSinceEpoch();

    {
        QMutexLocker lock(&m_mutex);
        for (int i = 0; i < m_activeEvents.size(); ++i) {
            if (m_activeEvents[i].ruleId == ruleId && !m_activeEvents[i].cleared) {
                m_activeEvents[i].cleared = true;
                m_activeEvents[i].clearedAt = now;

                // Update history
                for (auto &h : m_eventHistory) {
                    if (h.id == m_activeEvents[i].id) {
                        h.cleared = true;
                        h.clearedAt = now;
                        break;
                    }
                }

                auto tagId = m_activeEvents[i].tagId;
                auto eventId = m_activeEvents[i].id;
                m_activeEvents.removeAt(i);
                changed = true;
                lock.unlock();
                persistEvents();
                emit alarmCleared(eventId, tagId);
                emit activeAlarmsChanged();
                return;
            }
        }
    }
}

} // namespace alarm
} // namespace huayan
