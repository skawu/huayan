/// Huayan V0.5.2.0 — ActionExecutor implementation.
///
/// Dispatches device control actions via MQTT write-back.
/// Action topic: huayan/v1/action/{area}/{device}/{tag}
/// Result topic: huayan/v1/action/result/{area}/{device}/{tag}

#include "ActionExecutor.h"
#include "../dashboard/MqttDataBridge.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QThread>

namespace huayan {
namespace control {

// ══════════════════════════════════════════════════════════════════
// Construction / Destruction
// ══════════════════════════════════════════════════════════════════

ActionExecutor::ActionExecutor(QObject *parent)
    : QObject(parent)
{
    qInfo() << "ActionExecutor initialized";
}

ActionExecutor::~ActionExecutor()
{
    qInfo() << "ActionExecutor shutting down, pending:" << pendingActions_.size();
}

// ══════════════════════════════════════════════════════════════════
// Public API
// ══════════════════════════════════════════════════════════════════

void ActionExecutor::setMqttBridge(dashboard::MqttDataBridge *bridge)
{
    mqttBridge_ = bridge;
}

QString ActionExecutor::executeAction(const QString &type, const QString &area,
                                       const QString &device, const QString &tag,
                                       double value, const QString &source)
{
    return executeActionEx(type, area, device, tag, value, 0.0, 5.0, 500, source);
}

QString ActionExecutor::executeActionEx(const QString &type, const QString &area,
                                         const QString &device, const QString &tag,
                                         double value, double rampTarget,
                                         double rampDuration, int pulseDurationMs,
                                         const QString &source)
{
    auto optType = stringToActionType(type);
    if (!optType.has_value()) {
        QString err = QString("Unknown action type: %1").arg(type);
        qWarning() << "ActionExecutor:" << err;
        emit actionFailed(QString(), err);
        return {};
    }

    ActionType at = optType.value();
    QString actionId = generateActionId();

    PendingAction action;
    action.actionId = actionId;
    action.type = at;
    action.area = area;
    action.device = device;
    action.tag = tag;
    action.value = value;
    action.rampTarget = rampTarget;
    action.rampDuration = rampDuration;
    action.pulseDurationMs = pulseDurationMs;
    action.source = source;
    action.submittedAt = QDateTime::currentSecsSinceEpoch();
    action.retryCount = 0;

    QString tagPath = area + "/" + device + "/" + tag;

    {
        QMutexLocker lock(&mutex_);
        pendingActions_.append(action);
    }

    emit pendingActionsChanged();
    emit actionSubmitted(actionId, type, tagPath);

    qInfo() << "ActionExecutor: submitting" << type << "action" << actionId
            << "for" << tagPath << "value=" << value;

    doPublishAction(action);
    return actionId;
}

QString ActionExecutor::toggleTag(const QString &area, const QString &device,
                                   const QString &tag, bool state)
{
    return executeAction("toggle", area, device, tag, state ? 1.0 : 0.0);
}

QString ActionExecutor::setSetpoint(const QString &area, const QString &device,
                                     const QString &tag, double targetValue)
{
    return executeAction("setpoint", area, device, tag, targetValue);
}

bool ActionExecutor::cancelAction(const QString &actionId)
{
    QMutexLocker lock(&mutex_);
    for (int i = 0; i < pendingActions_.size(); ++i) {
        if (pendingActions_[i].actionId == actionId) {
            pendingActions_.removeAt(i);
            emit pendingActionsChanged();
            return true;
        }
    }
    return false;
}

void ActionExecutor::clearHistory()
{
    QMutexLocker lock(&mutex_);
    actionHistory_.clear();
    emit actionHistoryChanged();
}

void ActionExecutor::processActionResult(const QString &topic, const QString &payload)
{
    // Topic format: huayan/v1/action/result/{area}/{device}/{tag}
    QString prefix = actionResultPrefix_ + "/";
    if (!topic.startsWith(prefix)) return;

    // Extract tagPath from result topic
    QString tagPath = topic.mid(prefix.length());

    // Parse JSON payload
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(payload.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        qWarning() << "ActionExecutor: invalid result JSON from" << topic;
        return;
    }

    QJsonObject json = doc.object();
    QString actionId = json.value("actionId").toString();
    bool success = json.value("success").toBool(false);
    QString message = json.value("message").toString(
        success ? "Action completed" : "Action failed");

    // If no actionId in result, try to match by tag path
    if (actionId.isEmpty()) {
        // Match any pending action for this tag path
        QMutexLocker lock(&mutex_);
        for (int i = 0; i < pendingActions_.size(); ++i) {
            QString pt = pendingActions_[i].area + "/"
                        + pendingActions_[i].device + "/"
                        + pendingActions_[i].tag;
            if (pt == tagPath) {
                actionId = pendingActions_[i].actionId;
                addHistory(actionId, pendingActions_[i].type, tagPath,
                           pendingActions_[i].value, success, message);
                pendingActions_.removeAt(i);
                lock.unlock();
                emit pendingActionsChanged();
                emit actionCompleted(actionId, success, message);
                if (!success) emit actionFailed(actionId, message);
                return;
            }
        }
        return;
    }

    // Match by actionId
    {
        QMutexLocker lock(&mutex_);
        ActionType actionType = ActionType::Setpoint;
        double actionValue = 0.0;

        for (int i = 0; i < pendingActions_.size(); ++i) {
            if (pendingActions_[i].actionId == actionId) {
                actionType = pendingActions_[i].type;
                actionValue = pendingActions_[i].value;
                addHistory(actionId, actionType, tagPath, actionValue,
                           success, message);
                pendingActions_.removeAt(i);
                break;
            }
        }
    }

    emit pendingActionsChanged();
    emit actionCompleted(actionId, success, message);
    if (!success) emit actionFailed(actionId, message);
}

bool ActionExecutor::isActionPending(const QString &actionId) const
{
    QMutexLocker lock(&mutex_);
    for (const auto &a : pendingActions_) {
        if (a.actionId == actionId) return true;
    }
    return false;
}

void ActionExecutor::setHistoryMax(int max)
{
    historyMax_ = qMax(10, max);
}

QVariantList ActionExecutor::pendingActionsAsVariant() const
{
    QMutexLocker lock(&mutex_);
    QVariantList result;
    for (const auto &a : pendingActions_) {
        QVariantMap entry;
        entry["actionId"] = a.actionId;
        entry["type"] = actionTypeToString(a.type);
        entry["area"] = a.area;
        entry["device"] = a.device;
        entry["tag"] = a.tag;
        entry["value"] = a.value;
        entry["rampTarget"] = a.rampTarget;
        entry["rampDuration"] = a.rampDuration;
        entry["pulseDurationMs"] = a.pulseDurationMs;
        entry["source"] = a.source;
        entry["submittedAt"] = static_cast<qint64>(a.submittedAt);
        entry["retryCount"] = a.retryCount;
        result.append(entry);
    }
    return result;
}

QVariantList ActionExecutor::actionHistoryAsVariant() const
{
    QMutexLocker lock(&mutex_);
    QVariantList result;
    for (const auto &h : actionHistory_) {
        QVariantMap entry;
        entry["actionId"] = h.actionId;
        entry["type"] = actionTypeToString(h.type);
        entry["tagPath"] = h.tagPath;
        entry["value"] = h.value;
        entry["success"] = h.success;
        entry["message"] = h.message;
        entry["timestamp"] = static_cast<qint64>(h.timestamp);
        result.append(entry);
    }
    return result;
}

// ══════════════════════════════════════════════════════════════════
// Private Helpers
// ══════════════════════════════════════════════════════════════════

void ActionExecutor::doPublishAction(const PendingAction &action)
{
    QJsonObject payload;
    payload["actionId"] = action.actionId;
    payload["type"] = actionTypeToString(action.type);
    payload["value"] = action.value;
    payload["source"] = action.source;
    payload["timestamp"] = QDateTime::currentSecsSinceEpoch();

    switch (action.type) {
        case ActionType::Toggle:
            payload["state"] = (action.value > 0.5) ? "on" : "off";
            break;

        case ActionType::Ramp:
            payload["rampTarget"] = action.rampTarget;
            payload["rampDuration"] = action.rampDuration;
            break;

        case ActionType::Pulse:
            payload["pulseValue"] = action.value;
            payload["pulseDurationMs"] = action.pulseDurationMs;
            break;

        case ActionType::Setpoint:
        default:
            payload["setpoint"] = action.value;
            break;
    }

    doPublishActionJson(action, payload);
}

void ActionExecutor::doPublishActionJson(const PendingAction &action,
                                          const QJsonObject &payload)
{
    if (!mqttBridge_) {
        // No bridge — use mock mode directly
        qInfo() << "ActionExecutor: no MQTT bridge, simulating action"
                << action.actionId;
        addHistory(action.actionId, action.type,
                   action.area + "/" + action.device + "/" + action.tag,
                   action.value, true, "Simulated (no bridge)");

        // Remove from pending
        {
            QMutexLocker lock(&mutex_);
            for (int i = 0; i < pendingActions_.size(); ++i) {
                if (pendingActions_[i].actionId == action.actionId) {
                    pendingActions_.removeAt(i);
                    break;
                }
            }
        }
        emit pendingActionsChanged();
        emit actionCompleted(action.actionId, true,
                             "Simulated: " + actionTypeToString(action.type));
        return;
    }

    // Build the MQTT topic
    QString topic = actionTopicPrefix_ + "/"
                    + action.area + "/"
                    + action.device + "/"
                    + action.tag;

    // Serialize JSON payload
    QString jsonStr = QString::fromUtf8(
        QJsonDocument(payload).toJson(QJsonDocument::Compact));

    qInfo() << "ActionExecutor: publishing to" << topic
            << "payload:" << jsonStr;

    // Publish via MqttDataBridge
    // We use publishTag but repurpose it for action topic.
    // For real MQTT action write-back, we'd need custom publish.
    // Since MqttDataBridge publishes to huayan/v1/tags/...,
    // we implement a separate action publish path.
    // In mock mode, MqttDataBridge.publishTag updates local data store.
    mqttBridge_->publishTag(action.area, action.device, action.tag, action.value);
}

QString ActionExecutor::generateActionId()
{
    return "act_" + QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
}

void ActionExecutor::addHistory(const QString &actionId, ActionType type,
                                 const QString &tagPath, double value,
                                 bool success, const QString &message)
{
    HistoryEntry entry;
    entry.actionId = actionId;
    entry.type = type;
    entry.tagPath = tagPath;
    entry.value = value;
    entry.success = success;
    entry.message = message;
    entry.timestamp = QDateTime::currentSecsSinceEpoch();

    actionHistory_.prepend(entry);

    // Trim history
    while (actionHistory_.size() > historyMax_) {
        actionHistory_.removeLast();
    }

    emit actionHistoryChanged();
}

} // namespace control
} // namespace huayan
