#pragma once
/// Huayan — Runtime dashboard data bridge (protocol-free).
///
/// #1187: this QML-facing bridge no longer owns an MQTT session.  It consumes
/// the Qt-free `IRuntimeMessagingPort`, whose concrete implementation lives
/// behind the approved adapter boundary (`src/adapters/mqtt-bridge`) and uses
/// the bundled paho.mqtt.**c** API.  The Runtime therefore links no protocol
/// client and performs no wire-format parsing.
///
/// - Projects tag values + quality to QML via Q_PROPERTY + signals
/// - Exposes connection/source diagnostics
/// - Mock mode is an explicit, user-visible development aid; a real
///   connection is never silently replaced by mock data.

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QTimer>
#include <QHash>
#include <QMutex>
#include <QVector>
#include <QQmlEngine>
#include <QJSEngine>
#include <atomic>
#include <functional>
#include <memory>
#include <string>

#include <huayan/runtime/messaging/IRuntimeMessagingPort.h>

namespace huayan {
namespace dashboard {

/// Tag quality codes (matching OPC UA / Sparkplug B convention)
enum class TagQuality : int {
    Good       = 0,
    Bad        = 1,
    Uncertain  = 2
};

/// Device source health status
enum class SourceStatus : int {
    Disconnected = 0,
    Connecting   = 1,
    Connected    = 2,
    Error        = 3
};

/// Single tag data point
struct TagDataPoint {
    double value = 0.0;
    TagQuality quality = TagQuality::Bad;
    qint64 timestamp = 0;
};

/// Device source diagnostic info
struct SourceDiagnostic {
    QString name;
    QString type;          // "mqtt", "modbus", "opcua"
    SourceStatus status = SourceStatus::Disconnected;
    QString lastHeartbeat;
    int messageCount = 0;
};

class MqttDataBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool mockMode READ mockMode WRITE setMockMode NOTIFY mockModeChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(QString brokerUrl READ brokerUrl WRITE setBrokerUrl NOTIFY brokerUrlChanged)
    Q_PROPERTY(QVariantList diagnostics READ diagnostics NOTIFY diagnosticsChanged)

public:
    explicit MqttDataBridge(QObject *parent = nullptr);
    /// #1187: injected with the adapter-backed messaging port.  When null, a
    /// real connection fails closed (no fabricated data).
    explicit MqttDataBridge(
        std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> port,
        QObject *parent = nullptr);
    ~MqttDataBridge() override;

    MqttDataBridge(const MqttDataBridge&) = delete;
    MqttDataBridge& operator=(const MqttDataBridge&) = delete;

    // ── QML-accessible methods ──────────────────────────────────

    /// Connect to the MQTT broker (async, non-blocking)
    Q_INVOKABLE void connectToBroker();

    /// Disconnect from broker
    Q_INVOKABLE void disconnectFromBroker();

    /// Get current value for a tag path "area/device/tag"
    Q_INVOKABLE double tagValue(const QString &tagPath) const;

    /// Get quality for a tag path: 0=Good, 1=Bad, 2=Uncertain
    Q_INVOKABLE int tagQuality(const QString &tagPath) const;

    /// Get display string for tag quality
    Q_INVOKABLE QString tagQualityLabel(const QString &tagPath) const;

    /// Publish a tag value (control command)
    Q_INVOKABLE void publishTag(const QString &area, const QString &device,
                                const QString &tag, double value);

    /// Subscribe to a specific tag topic
    Q_INVOKABLE void subscribeTag(const QString &area, const QString &device,
                                   const QString &tag);

    /// Generate mock data (used when in mock mode)
    Q_INVOKABLE void generateMockData();

    /// Source health by index
    Q_INVOKABLE QVariantMap diagnosticAt(int index) const;

    // ── Properties ──────────────────────────────────────────────

    bool mockMode() const { return m_mockMode; }
    void setMockMode(bool enabled);

    bool isConnected() const { return m_connected; }

    QString brokerUrl() const { return QString::fromStdString(m_brokerUri); }
    void setBrokerUrl(const QString &url);

    QVariantList diagnostics() const;

signals:
    /// Emitted when any tag value or quality changes
    void tagUpdated(const QString &tagPath, double value, int quality, qint64 timestamp);

    /// Connection status changed
    void connectionChanged();

    /// Mock mode toggled
    void mockModeChanged();

    /// Broker URL changed
    void brokerUrlChanged();

    /// Diagnostics info updated (for diagnostic panel refresh)
    void diagnosticsChanged();

    /// Individual tag signal for QML binding
    void tagValueChanged(const QString &tagPath);

private slots:
    void onMockTimerTick();

private:
    // ── Port projections (#1187) ────────────────────────────────
    void wirePortSinks();
    /// #1187 frozen requirement 7: a projection may arrive on the adapter's
    /// transport thread.  These trampolines marshal it onto this QObject's
    /// thread before any QML-facing state or signal is touched.
    void deliverTagUpdate(const huayan::runtime::messaging::TagUpdate &update);
    void deliverSourceUpdate(const huayan::runtime::messaging::SourceUpdate &update);
    void deliverStateChange(huayan::runtime::messaging::ConnectionState state);
    /// #1187 frozen requirement 7: detach the projections before teardown, so no
    /// late transport callback can reach a half-destroyed bridge.
    void detachPortSinks();
    void onPortTagUpdate(const huayan::runtime::messaging::TagUpdate &update);
    void onPortSourceUpdate(const huayan::runtime::messaging::SourceUpdate &update);
    void onPortStateChange(huayan::runtime::messaging::ConnectionState state);
    void updateSourceDiagnostic(const QString &sourceName, const QString &type,
                                 SourceStatus status);

    // ── Mock data helpers ───────────────────────────────────────
    /// Fabricate the development mock tag set.  Called ONLY when mock mode is
    /// explicitly enabled (#1187 frozen requirement 6).
    void initMockTags();
    void updateMockTag(const QString &tagPath);

    /// #1187 frozen requirement 6: register the discovery rows the Runtime can
    /// speak about, in the truthful `Disconnected` state.  This keeps the
    /// diagnostics surface stable without asserting a session that was never
    /// observed (previously these rows were seeded as `Connected` together with
    /// fabricated tag values, i.e. a silent mock fallback).
    void registerKnownSources();

    /// Drop every fabricated mock value/row so mock data can never leak into a
    /// real session after the operator leaves mock mode.
    void clearMockTagData();

    // ── State ───────────────────────────────────────────────────
    std::string m_brokerUri;
    /// #1187 frozen requirement 6: default construction is REAL mode.  Mock is
    /// only ever enabled explicitly (`setMockMode(true)` / explicit Mock
    /// Adapter); it is never inferred from a missing transport or an
    /// unavailable broker.  The `mockMode` Q_PROPERTY stays visible so the
    /// existing QML indicator/selector keeps working.
    bool m_mockMode = false;
    bool m_connected = false;

    /// Adapter-backed messaging port; the Runtime owns no protocol session.
    std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> m_port;

    /// #1187 frozen requirement 7: set once teardown has begun; projections that
    /// arrive after this point are dropped instead of touching a dying bridge.
    std::atomic<bool> sinksDetached_{false};

    // Tag data store: tagPath -> TagDataPoint
    mutable QMutex m_dataMutex;
    QHash<QString, TagDataPoint> m_tagData;

    // Device diagnostics
    mutable QMutex m_diagMutex;
    QVector<SourceDiagnostic> m_diagnostics;
    int diagnosticCounters_[3] = {0, 0, 0};  // MQTT broker, Modbus, OPC UA

    // Mock data timer
    QTimer *mockTimer_ = nullptr;

    // Mock tag state (area/device/tag -> current value)
    struct MockTagState {
        double value;
        double trend;   // per-tick delta
        double min;
        double max;
        int tick;
    };
    QHash<QString, MockTagState> m_mockTags;
};

} // namespace dashboard
} // namespace huayan
