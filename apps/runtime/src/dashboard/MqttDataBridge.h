#pragma once
/// Huayan V0.5.1.0 — MQTT Data Bridge for Runtime Dashboard.
///
/// QObject wrapper around paho-mqtt-cpp async_client.
/// - Connects to MQTT broker (default: tcp://localhost:1883)
/// - Subscribes to huayan/v1/tags/# for real-time tag data
/// - Parses JSON payloads with {value, quality, timestamp} schema
/// - Exposes tag values + quality to QML via Q_PROPERTY + signals
/// - Supports mock/real data toggle
/// - Emits connection status changes for diagnostic panel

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
#include <memory>
#include <string>

// Forward declarations
namespace mqtt {
    class async_client;
    class callback;
    class connect_options;
}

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

    bool mockMode() const { return mockMode_; }
    void setMockMode(bool enabled);

    bool isConnected() const { return connected_; }

    QString brokerUrl() const { return QString::fromStdString(brokerUri_); }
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
    friend class MqttCallbackAdapter;

    // ── MQTT internals ──────────────────────────────────────────
    void setupPahoClient();
    void onMqttConnected();
    void onMqttConnectionLost(const std::string &cause);
    void onMqttMessageArrived(const std::string &topic, const std::string &payload);
    void parseTagPayload(const std::string &topic, const QJsonObject &json);
    void updateSourceDiagnostic(const QString &sourceName, const QString &type,
                                 SourceStatus status);

    // ── Mock data helpers ───────────────────────────────────────
    void initMockTags();
    void updateMockTag(const QString &tagPath);

    // ── State ───────────────────────────────────────────────────
    std::string brokerUri_;
    std::string clientId_;
    bool mockMode_ = true;      // Start in mock mode by default
    bool connected_ = false;

    // paho objects (declared in order that ensures proper destruction)
    std::shared_ptr<mqtt::callback> callback_;
    std::unique_ptr<mqtt::async_client> client_;
    std::unique_ptr<mqtt::connect_options> connectOpts_;

    // Tag data store: tagPath -> TagDataPoint
    mutable QMutex dataMutex_;
    QHash<QString, TagDataPoint> tagData_;

    // Device diagnostics
    mutable QMutex diagMutex_;
    QVector<SourceDiagnostic> diagnostics_;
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
    QHash<QString, MockTagState> mockTags_;
};

} // namespace dashboard
} // namespace huayan
