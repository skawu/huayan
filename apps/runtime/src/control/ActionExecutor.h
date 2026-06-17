#pragma once
/// Huayan V0.5.2.0 — Action Executor for Device Control.
///
/// QObject that dispatches device control actions (toggle, ramp, pulse, setpoint)
/// via MQTT write-back to the protocol gateway:
///   huayan/v1/action/{area}/{device}/{tag}
///
/// Action confirmation is received via MQTT subscription to:
///   huayan/v1/action/result/{area}/{device}/{tag}
///
/// Integrates with MqttDataBridge for MQTT publish access.

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QJsonDocument>
#include <QUuid>
#include <QHash>
#include <QDateTime>
#include <QMutex>
#include <QVector>
#include <functional>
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

/// Forward declaration
namespace huayan {
namespace dashboard { class MqttDataBridge; }
} // namespace huayan

namespace huayan {
namespace control {

class ActionExecutor : public QObject {
    Q_OBJECT
    Q_PROPERTY(QVariantList pendingActions READ pendingActionsAsVariant NOTIFY pendingActionsChanged)
    Q_PROPERTY(QVariantList actionHistory READ actionHistoryAsVariant NOTIFY actionHistoryChanged)

public:
    explicit ActionExecutor(QObject *parent = nullptr);
    ~ActionExecutor() override;

    ActionExecutor(const ActionExecutor&) = delete;
    ActionExecutor& operator=(const ActionExecutor&) = delete;

    /// Set the MQTT bridge for publishing actions
    void setMqttBridge(huayan::dashboard::MqttDataBridge *bridge);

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

    int pendingCount() const { return pendingActions_.size(); }
    int historyMax() const { return historyMax_; }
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

    void doPublishAction(const PendingAction &action);
    void doPublishActionJson(const PendingAction &action, const QJsonObject &payload);
    QString generateActionId();
    void addHistory(const QString &actionId, ActionType type, const QString &tagPath,
                    double value, bool success, const QString &message);

    // ── State ───────────────────────────────────────────────────
    huayan::dashboard::MqttDataBridge *mqttBridge_ = nullptr;

    mutable QMutex mutex_;
    QVector<PendingAction> pendingActions_;
    QVector<HistoryEntry> actionHistory_;
    int historyMax_ = 100;

    // Default MQTT topic prefix for actions
    QString actionTopicPrefix_ = "huayan/v1/action";
    QString actionResultPrefix_ = "huayan/v1/action/result";
};

} // namespace control
} // namespace huayan
