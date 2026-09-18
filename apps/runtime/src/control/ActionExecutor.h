#pragma once
/// Huayan V0.5.2.0 — Action Executor for Device Control.
///
/// QObject that dispatches device control actions (toggle, ramp, pulse, setpoint)
/// through the protocol-neutral runtime command port.  It owns no MQTT topic,
/// payload or session: the MQTT Adapter boundary is the transport authority and
/// returns the controlled completion outcome (#1187).
///
/// ⚠️ **接线现状（2026-09-18 第一手复核；登记 #2751）**
/// 本类已编入 `HuayanRuntime` 目标（`apps/runtime/CMakeLists.txt`），但**生产装配面
/// 从未实例化**：`main.cpp` 装配的是 `src/uibridge` 的 `ActionExecutor`（数据流动作执行，
/// 经 `setContextProperty("actionExecutor", …)` 暴露 QML），而非本设备控制执行器；
/// 其审计接入点 `RuntimeAuditLog::watchActionExecutor` 亦**无生产调用**。
/// ⇒ 这是**未接线能力**（有单元测试覆盖，非死文件）。在接线或退役之前，请勿据此
/// 认为设备控制链路已可用；变更接线须同步 Owner/验收口径与发布前检查清单。

#include <huayan/runtime/messaging/IRuntimeMessagingPort.h>

#include <QObject>
#include <QString>
#include <QUuid>
#include <QHash>
#include <QDateTime>
#include <QMutex>
#include <QVector>
#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string_view>

namespace huayan {
namespace control {

/// Supported action types for device control
enum class ActionType : int {
    Toggle   = 0,   ///< Flip between two states (on/off)
    Ramp     = 1,   ///< Gradually change value
    Pulse    = 2,   ///< Send a momentary pulse (on->wait->off)
    Setpoint = 3    ///< Set to a specific target value
};

/// Human-readable label for action types
inline QString actionTypeToString(ActionType type) {
    switch (type) {
        case ActionType::Toggle:   return QStringLiteral("toggle");
        case ActionType::Ramp:     return QStringLiteral("ramp");
        case ActionType::Pulse:    return QStringLiteral("pulse");
        case ActionType::Setpoint: return QStringLiteral("setpoint");
    }
    return QStringLiteral("unknown");
}

inline std::optional<ActionType> stringToActionType(const QString &str) {
    auto s = str.toLower().trimmed();
    if (s == "toggle")   return ActionType::Toggle;
    if (s == "ramp")     return ActionType::Ramp;
    if (s == "pulse")    return ActionType::Pulse;
    if (s == "setpoint") return ActionType::Setpoint;
    return std::nullopt;
}

/// A single action request from UI
struct ActionRequest {
    QString actionId;        ///< Unique ID for tracking (UUID)
    ActionType type;         ///< Type of action
    QString area;            ///< MQTT area segment
    QString device;          ///< MQTT device segment
    QString tag;             ///< MQTT tag segment
    double value = 0.0;      ///< Primary value (setpoint target, pulse value, etc.)
    double rampTarget = 0.0; ///< For ramp: target value
    double rampDuration = 5.0; ///< For ramp: duration in seconds
    int pulseDurationMs = 500; ///< For pulse: duration in milliseconds
    QString source;          ///< Source of action ("dashboard", "alarm", "operator")
};

/// Action execution result with confirmation
struct ActionResult {
    QString actionId;
    bool success = false;
    QString message;
    qint64 timestamp = 0;
};

} // namespace control
} // namespace huayan

/// #1187: the executor talks to the protocol-neutral runtime command port, not
/// to a protocol/transport object.  The MQTT Adapter implements this port.
namespace huayan::runtime::messaging { class IRuntimeMessagingPort; }

namespace huayan {
namespace control {

class DeviceActionExecutor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList pendingActions READ pendingActionsAsVariant NOTIFY pendingActionsChanged)
    Q_PROPERTY(QVariantList actionHistory READ actionHistoryAsVariant NOTIFY actionHistoryChanged)

public:
    explicit DeviceActionExecutor(QObject *parent = nullptr);
    ~DeviceActionExecutor() override;

    DeviceActionExecutor(const DeviceActionExecutor&) = delete;
    DeviceActionExecutor& operator=(const DeviceActionExecutor&) = delete;

    /// #1187: inject the protocol-neutral command port.  No protocol/transport
    /// type is referenced here; the adapter boundary owns the session.
    void setMessagingPort(
        std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> port);

    /// ── QML-accessible methods ──────────────────────────────────

    /// Execute a single action request
    Q_INVOKABLE QString executeAction(const QString &type, const QString &area,
                                       const QString &device, const QString &tag,
                                       double value, const QString &source = "dashboard");

    /// Execute with full parameters (for ramp/pulse)
    Q_INVOKABLE QString executeActionEx(const QString &type, const QString &area,
                                         const QString &device, const QString &tag,
                                         double value, double rampTarget,
                                         double rampDuration, int pulseDurationMs,
                                         const QString &source = "dashboard");

    /// Convenience: toggle a tag (on/off)
    Q_INVOKABLE QString toggleTag(const QString &area, const QString &device,
                                   const QString &tag, bool state);

    /// Convenience: set a tag to a target value
    Q_INVOKABLE QString setSetpoint(const QString &area, const QString &device,
                                     const QString &tag, double targetValue);

    /// Cancel a pending action
    Q_INVOKABLE bool cancelAction(const QString &actionId);

    /// Clear action history
    Q_INVOKABLE void clearHistory();

    /// Process an incoming MQTT action result message
    Q_INVOKABLE void processActionResult(const QString &topic, const QString &payload);

    /// Get whether action confirmation is pending
    Q_INVOKABLE bool isActionPending(const QString &actionId) const;

    // ── Properties ──────────────────────────────────────────────

    QVariantList pendingActionsAsVariant() const;
    QVariantList actionHistoryAsVariant() const;

    int pendingCount() const { return m_pendingActions.size(); }
    int historyMax() const { return m_historyMax; }
    void setHistoryMax(int max);

signals:
    /// Emitted when an action completes with confirmation
    void actionCompleted(const QString &actionId, bool success, const QString &message);

    /// Emitted when a new action is submitted
    void actionSubmitted(const QString &actionId, const QString &type,
                         const QString &tagPath);

    /// Emitted when an action fails (timeout or negative confirmation)
    void actionFailed(const QString &actionId, const QString &errorMessage);

    /// Emitted when pending actions list changes
    void pendingActionsChanged();

    /// Emitted when history changes
    void actionHistoryChanged();

private:
    struct PendingAction {
        QString actionId;
        ActionType type;
        QString area;
        QString device;
        QString tag;
        double value = 0.0;
        double rampTarget = 0.0;
        double rampDuration = 5.0;
        int pulseDurationMs = 500;
        QString source;
        qint64 submittedAt = 0;
        int retryCount = 0;
        /// Session generation that submitted this action (#1187 req. 5): an
        /// outcome from another generation is stale and must not complete it.
        qint64 generation = 0;
        /// True when this action was submitted through the explicit mock path.
        bool mock = false;
        /// Acceptance identity from the ticket (R2-4): only a completion that
        /// echoes this correlation may finish the action.
        QString correlationId;
    };

    struct HistoryEntry {
        QString actionId;
        ActionType type;
        QString tagPath;
        double value = 0.0;
        bool success = false;
        QString message;
        qint64 timestamp = 0;
    };

    /// #1187 frozen requirement 5: submission carries typed controlled
    /// parameters only — this layer builds no payload document and encodes no
    /// wire representation (the adapter boundary owns JSON/topic/wire).
    void doPublishAction(const PendingAction &action);
    QString generateActionId();
    void addHistory(const QString &actionId, ActionType type, const QString &tagPath,
                    double value, bool success, const QString &message);

    /// Complete a pending action (removes from pending, emits signals, records
    /// history) — shared by failure and confirmed paths.
    void completeAction(const QString &actionId, ActionType type,
                        const QString &tagPath, double value, bool success,
                        const QString &message);

    /// Controlled completion from the adapter boundary: only a result bound to
    /// the session that submitted the action may complete it (#1187 req. 5).
    void onActionOutcome(const huayan::runtime::messaging::ActionOutcome &outcome,
                         std::uint64_t bindingEpoch);

    /// #1187 packet 007: unregister the controlled completion projection from
    /// the currently bound port.  After this returns (the port's null setter
    /// waits for its own quiescence) no callback holding this object's `[this]`
    /// sink can begin or remain in flight.
    void detachOutcomeSink();

    /// #1187 packet 007: bring a completion onto this QObject's thread before
    /// any pending/history mutation or Qt signal emission.  A completion already
    /// on the owner thread is applied directly; one arriving on the transport
    /// (Paho) callback thread is marshalled through a context-bound queued Qt
    /// delivery, so a pending invocation is discarded automatically when this
    /// object is destroyed.
    ///
    /// #1187 packet 008: `bindingEpoch` is the consumer binding identity the
    /// completion was admitted under.  It is re-checked here and again after the
    /// handoff, so a completion queued under a superseded port binding is
    /// dropped instead of completing an action the new binding never admitted.
    void deliverOutcomeToOwnerThread(
        const huayan::runtime::messaging::ActionOutcome &outcome,
        std::uint64_t bindingEpoch);

    // ── State ───────────────────────────────────────────────────
    std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> m_port;

    /// #1187 packet 008: deterministic consumer binding identity, deliberately
    /// DISTINCT from the MQTT session generation.  It identifies which port
    /// binding admitted a completion; replacement/destruction bump it so a
    /// completion already admitted (or already queued for the owner thread)
    /// under the previous binding can no longer be applied.  Read from the
    /// transport callback thread, so it is atomic.
    std::atomic<std::uint64_t> consumerBindingEpoch_{0};

    mutable QMutex m_mutex;
    QVector<PendingAction> m_pendingActions;
    QVector<HistoryEntry> m_actionHistory;
    int m_historyMax = 100;

    // NOTE (#1187): MQTT action/result topic construction is transport
    // authority and now lives in the adapter boundary — no topic prefix is
    // kept here.
};

} // namespace control
} // namespace huayan
