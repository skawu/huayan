/// Huayan V0.5.2.0 — DeviceActionExecutor implementation.
///
/// Dispatches device control actions through the protocol-neutral runtime
/// command port (#1187).  Topic construction, payload encoding and
/// acknowledgement belong to the MQTT Adapter boundary; this layer owns only
/// action id/pending/history presentation.

#include "ActionExecutor.h"

#include <huayan/runtime/messaging/IRuntimeMessagingPort.h>

#include <QDebug>
#include <QMetaObject>
#include <QThread>

namespace msg = huayan::runtime::messaging;

namespace huayan {
namespace control {

// ══════════════════════════════════════════════════════════════════
// Construction / Destruction
// ══════════════════════════════════════════════════════════════════

DeviceActionExecutor::DeviceActionExecutor(QObject *parent)
    : QObject(parent)
{
    qInfo() << "DeviceActionExecutor initialized";
}

DeviceActionExecutor::~DeviceActionExecutor()
{
    qInfo() << "DeviceActionExecutor shutting down, pending:" << m_pendingActions.size();
    // #1187 packet 008: invalidate the current binding identity FIRST, so even a
    // completion already queued for this object's owner thread can no longer
    // apply once it is dequeued.
    consumerBindingEpoch_.fetch_add(1, std::memory_order_acq_rel);
    // #1187 packet 007: unregister the controlled completion projection BEFORE
    // any member/base destruction.  The port's null setter waits for its own
    // quiescence, so once this returns no callback holding this object's
    // `[this]` sink can still begin or run — the adapter can therefore never
    // dereference a half-destroyed consumer.
    detachOutcomeSink();
}

// ══════════════════════════════════════════════════════════════════
// Public API
// ══════════════════════════════════════════════════════════════════

void DeviceActionExecutor::setMessagingPort(
    std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> port)
{
    // #1187 packet 008: mint the binding identity for the NEW port first, which
    // invalidates the previous binding.  A completion admitted under the old
    // binding — including one already queued for this object's owner thread —
    // is therefore dropped instead of completing an action the new binding
    // never admitted.
    const std::uint64_t bindingEpoch =
        consumerBindingEpoch_.fetch_add(1, std::memory_order_acq_rel) + 1;

    // #1187 packet 007: the OLD port must be detached (and left to quiesce)
    // BEFORE the handle is replaced.  Overwriting the shared_ptr alone would
    // leave the previous port holding a `[this]` sink it could still invoke
    // after this executor is gone.
    if (m_port)
        detachOutcomeSink();

    m_port = std::move(port);
    if (m_port) {
        // Controlled completion projection (#1187 req. 5), delivered through the
        // owner-thread handoff so no transport thread touches executor state.
        m_port->setActionOutcomeSink(
            [this, bindingEpoch](const msg::ActionOutcome &outcome) {
                deliverOutcomeToOwnerThread(outcome, bindingEpoch);
            });
    }
}

void DeviceActionExecutor::detachOutcomeSink()
{
    if (!m_port)
        return;
    m_port->setActionOutcomeSink({});
}

void DeviceActionExecutor::deliverOutcomeToOwnerThread(const msg::ActionOutcome &outcome,
                                                 std::uint64_t bindingEpoch)
{
    // #1187 packet 008: a completion admitted by a superseded port binding is
    // dropped here, on the transport thread, before it can even be queued.
    if (bindingEpoch != consumerBindingEpoch_.load(std::memory_order_acquire))
        return;

    if (QThread::currentThread() == thread()) {
        onActionOutcome(outcome, bindingEpoch);   // already on the owner thread
        return;
    }

    // Context-bound queued handoff: the completion is copied into the owner
    // thread's event loop, bound to this QObject as the delivery context.  Qt
    // discards a still-pending invocation when this object is destroyed, so the
    // transport thread never dereferences a torn-down consumer.
    const std::string actionId = outcome.actionId;
    const std::string correlationId = outcome.correlationId;
    const std::string message = outcome.message;
    const bool success = outcome.success;
    const std::int64_t generation = outcome.generation;
    QMetaObject::invokeMethod(
        this,
        [this, bindingEpoch, actionId, correlationId, message, success,
         generation] {
            // #1187 packet 008: re-check the binding AFTER the handoff.  A port
            // replacement may have happened while this completion sat in the
            // owner event queue; it must then be dropped rather than complete an
            // action the new binding never admitted.
            if (bindingEpoch
                != consumerBindingEpoch_.load(std::memory_order_acquire))
                return;
            msg::ActionOutcome copy;
            copy.actionId = actionId;
            copy.correlationId = correlationId;
            copy.success = success;
            copy.message = message;
            copy.generation = generation;
            onActionOutcome(copy, bindingEpoch);
        },
        Qt::QueuedConnection);
}

QString DeviceActionExecutor::executeAction(const QString &type, const QString &area,
                                       const QString &device, const QString &tag,
                                       double value, const QString &source)
{
    return executeActionEx(type, area, device, tag, value, 0.0, 5.0, 500, source);
}

QString DeviceActionExecutor::executeActionEx(const QString &type, const QString &area,
                                         const QString &device, const QString &tag,
                                         double value, double rampTarget,
                                         double rampDuration, int pulseDurationMs,
                                         const QString &source)
{
    auto optType = stringToActionType(type);
    if (!optType.has_value()) {
        QString err = QString("Unknown action type: %1").arg(type);
        qWarning() << "DeviceActionExecutor:" << err;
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
        QMutexLocker lock(&m_mutex);
        m_pendingActions.append(action);
    }

    emit pendingActionsChanged();
    emit actionSubmitted(actionId, type, tagPath);

    qInfo() << "DeviceActionExecutor: submitting" << type << "action" << actionId
            << "for" << tagPath << "value=" << value;

    doPublishAction(action);
    return actionId;
}

QString DeviceActionExecutor::toggleTag(const QString &area, const QString &device,
                                   const QString &tag, bool state)
{
    return executeAction("toggle", area, device, tag, state ? 1.0 : 0.0);
}

QString DeviceActionExecutor::setSetpoint(const QString &area, const QString &device,
                                     const QString &tag, double targetValue)
{
    return executeAction("setpoint", area, device, tag, targetValue);
}

bool DeviceActionExecutor::cancelAction(const QString &actionId)
{
    {
        QMutexLocker lock(&m_mutex);
        for (const auto &pending : m_pendingActions) {
            if (pending.actionId == actionId) {
                // Removing a local record cannot cancel a dispatched device command.
                return false;
            }
        }
    }
    return false;
}

void DeviceActionExecutor::clearHistory()
{
    {
        QMutexLocker lock(&m_mutex);
        m_actionHistory.clear();
    }
    emit actionHistoryChanged();
}

// NOTE (#1187 frozen requirement 5): external/arbitrary messages must NOT
// be able to complete a pending command.  Completion flows only through the
// controlled adapter projection (`onActionOutcome`), which binds the result
// to the session generation that submitted the action.  This entry point is
// kept for API compatibility and deliberately does nothing.
void DeviceActionExecutor::processActionResult(const QString &topic,
                                         const QString &payload)
{
    Q_UNUSED(topic)
    Q_UNUSED(payload)
}

bool DeviceActionExecutor::isActionPending(const QString &actionId) const
{
    QMutexLocker lock(&m_mutex);
    for (const auto &a : m_pendingActions) {
        if (a.actionId == actionId) return true;
    }
    return false;
}

void DeviceActionExecutor::setHistoryMax(int max)
{
    m_historyMax = qMax(10, max);
}

QVariantList DeviceActionExecutor::pendingActionsAsVariant() const
{
    QMutexLocker lock(&m_mutex);
    QVariantList result;
    for (const auto &a : m_pendingActions) {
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

QVariantList DeviceActionExecutor::actionHistoryAsVariant() const
{
    QMutexLocker lock(&m_mutex);
    QVariantList result;
    for (const auto &h : m_actionHistory) {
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

/// #1187 frozen requirement 5: the Runtime performs NO serialization.  It hands
/// the adapter boundary typed, controlled parameters only; the adapter decides
/// the JSON body, topic and wire form, so no Runtime-side document can carry
/// protocol/presentation detail into the transport.
void DeviceActionExecutor::doPublishAction(const PendingAction &action)
{
    const QString tagPath = action.area + "/" + action.device + "/" + action.tag;

    // #1187 frozen requirement 1: submit through the protocol-neutral command
    // port.  The executor holds NO protocol/topic/transport authority and never
    // references a concrete MQTT object.
    if (!m_port) {
        // Requirement 2: a missing command port is a deterministic FAILURE.
        // It must NOT be reported as simulated success, and no successful
        // history entry may be created.
        qWarning() << "DeviceActionExecutor: no command port; action refused"
                   << action.actionId;
        completeAction(action.actionId, action.type, tagPath, action.value,
                       false, "No command port available");
        return;
    }

    // Requirement 3: simulated success only via an explicit mock selection —
    // never inferred from a missing transport/unavailable broker.
    msg::CommandMode mode = m_port->isMockSelected()
        ? msg::CommandMode::Mock
        : msg::CommandMode::Real;

    msg::ActionCommand command;
    command.actionId = action.actionId.toStdString();
    command.actionType = actionTypeToString(action.type).toStdString();
    command.area = action.area.toStdString();
    command.device = action.device.toStdString();
    command.tag = action.tag.toStdString();
    // Typed, controlled parameters only (#1187 frozen requirement 5): nothing is
    // serialized here — the adapter boundary owns the body/topic/wire encoding.
    command.value = action.value;
    command.rampTarget = action.rampTarget;
    command.rampDuration = action.rampDuration;
    command.pulseDurationMs = action.pulseDurationMs;
    command.source = action.source.toStdString();
    command.submittedAt = static_cast<std::int64_t>(action.submittedAt);

    // Bind the submission to the current session generation so a stale or
    // externally injected result cannot complete it (requirement 5).
    {
        QMutexLocker lock(&m_mutex);
        for (auto &p : m_pendingActions) {
            if (p.actionId == action.actionId) {
                p.generation = m_port->sessionGeneration();
                p.mock = (mode == msg::CommandMode::Mock);
                break;
            }
        }
    }

    const msg::CommandTicket ticket = m_port->submitActionTicket(command, mode);
    if (!ticket.accepted) {
        // Fail closed: a refused submission must not create a success entry.
        const QString detail = QString::fromStdString(ticket.detail);
        qWarning() << "DeviceActionExecutor: action refused:" << detail;
        completeAction(action.actionId, action.type, tagPath, action.value,
                       false, detail.isEmpty()
                           ? QStringLiteral("Action refused by command port")
                           : detail);
        return;
    }

    // Bind the returned acceptance identity so only the matching completion can
    // finish it (R2-4).
    {
        QMutexLocker lock(&m_mutex);
        for (auto &p : m_pendingActions) {
            if (p.actionId == action.actionId) {
                p.correlationId = QString::fromStdString(ticket.correlationId);
                break;
            }
        }
    }

    qInfo() << "DeviceActionExecutor: action submitted via command port"
            << action.actionId << "(mock:" << action.mock << ")";
    // Real submissions complete on the controlled adapter outcome; mock
    // submissions complete deterministically through the same path.
}

void DeviceActionExecutor::completeAction(const QString &actionId, ActionType type,
                                    const QString &tagPath, double value,
                                    bool success, const QString &message)
{
    addHistory(actionId, type, tagPath, value, success, message);
    {
        QMutexLocker lock(&m_mutex);
        for (int i = 0; i < m_pendingActions.size(); ++i) {
            if (m_pendingActions[i].actionId == actionId) {
                m_pendingActions.removeAt(i);
                break;
            }
        }
    }
    emit pendingActionsChanged();
    if (success)
        emit actionCompleted(actionId, true, message);
    else
        emit actionFailed(actionId, message);
}

void DeviceActionExecutor::onActionOutcome(const msg::ActionOutcome &outcome,
                                     std::uint64_t bindingEpoch)
{
    // Packet 009: the binding identity is checked before pending/history
    // inspection. Replaced-port completions are permanently fail-closed.
    if (bindingEpoch
        != consumerBindingEpoch_.load(std::memory_order_acquire))
        return;

    const QString actionId = QString::fromStdString(outcome.actionId);

    QString tagPath;
    ActionType type = ActionType::Setpoint;
    double value = 0.0;
    bool known = false;
    {
        QMutexLocker lock(&m_mutex);
        for (const auto &p : m_pendingActions) {
            if (p.actionId == actionId) {
                // Requirement 5 / R2-4: ignore results from another session
                // generation (stale/old session), and results whose correlation
                // identity does not match this submission.  An empty stored
                // correlation means the submission is still being admitted in
                // this same call (synchronous accept), so it is not yet bound.
                if (static_cast<std::int64_t>(p.generation) != outcome.generation)
                    return;
                if (!p.correlationId.isEmpty()) {
                    const QString corr =
                        QString::fromStdString(outcome.correlationId);
                    if (corr.isEmpty() || corr != p.correlationId)
                        return;
                }
                tagPath = p.area + "/" + p.device + "/" + p.tag;
                type = p.type;
                value = p.value;
                known = true;
                break;
            }
        }
    }
    if (!known)
        return;  // unknown action id: ignored, never completes anything

    completeAction(actionId, type, tagPath, value, outcome.success,
                   QString::fromStdString(outcome.message));
}

QString DeviceActionExecutor::generateActionId()
{
    return "act_" + QUuid::createUuid().toString(QUuid::WithoutBraces);
}

void DeviceActionExecutor::addHistory(const QString &actionId, ActionType type,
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

    m_actionHistory.prepend(entry);

    // Trim history
    while (m_actionHistory.size() > m_historyMax) {
        m_actionHistory.removeLast();
    }

    emit actionHistoryChanged();
}

} // namespace control
} // namespace huayan
