#pragma once
/// Huayan — Runtime dashboard MQTT projection bridge (protocol-free).
///
/// Real-mode tag current state is owned only by RuntimeDataBridge/ITagService.
/// This bridge projects transport samples and diagnostics; its local tag cache is
/// reserved for explicit development Mock mode and must never become a second
/// source of truth for a real session.

#include <QObject>
#include <QString>
#include <QJsonObject>
#include <QTimer>
#include <QHash>
#include <QSet>
#include <QMutex>
#include <QPointer>
#include <QVector>
#include <QQmlEngine>
#include <QJSEngine>
#include <atomic>
#include <functional>
#include <memory>
#include <set>
#include <string>

#include <huayan/runtime/messaging/IRuntimeMessagingPort.h>

class RuntimeDataBridge;

namespace huayan {
namespace dashboard {

enum class TagQuality : int {
    Good       = 0,
    Bad        = 1,
    Uncertain  = 2
};

enum class SourceStatus : int {
    Disconnected = 0,
    Connecting   = 1,
    Connected    = 2,
    Error        = 3
};

struct TagDataPoint {
    double value = 0.0;
    TagQuality quality = TagQuality::Bad;
    qint64 timestamp = 0;
};

struct SourceDiagnostic {
    QString name;
    QString type;
    SourceStatus status = SourceStatus::Disconnected;
    QString lastHeartbeat;
    int messageCount = 0;
};

class MqttDataBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool mockMode READ mockMode WRITE setMockMode NOTIFY mockModeChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(QString brokerUrl READ brokerUrl WRITE setBrokerUrl NOTIFY brokerUrlChanged)
    Q_PROPERTY(bool packageBrokerGuardEnabled READ packageBrokerGuardEnabled NOTIFY brokerAuthorizationChanged)
    Q_PROPERTY(bool approvedBrokerConfigured READ approvedBrokerConfigured NOTIFY brokerAuthorizationChanged)
    Q_PROPERTY(QVariantList diagnostics READ diagnostics NOTIFY diagnosticsChanged)

public:
    explicit MqttDataBridge(QObject *parent = nullptr);
    explicit MqttDataBridge(
        std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> port,
        QObject *parent = nullptr);
    /// Internal Runtime composition: project directly to the one registered
    /// authority, and only announce a valid accepted sample as recovered.
    /// The immutable domain must be shared with the concrete transport.
    MqttDataBridge(
        std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> port,
        std::shared_ptr<const std::set<std::string>> acceptedTagDomain,
        RuntimeDataBridge *authority, QObject *parent = nullptr);
    ~MqttDataBridge() override;

    MqttDataBridge(const MqttDataBridge&) = delete;
    MqttDataBridge& operator=(const MqttDataBridge&) = delete;

    Q_INVOKABLE void connectToBroker();
    Q_INVOKABLE void disconnectFromBroker();

    /// Explicit Mock-mode query surface. Real-mode product UI must consume
    /// RuntimeDataBridge/Binding, not this compatibility cache.
    Q_INVOKABLE double tagValue(const QString &tagPath) const;
    Q_INVOKABLE int tagQuality(const QString &tagPath) const;
    Q_INVOKABLE QString tagQualityLabel(const QString &tagPath) const;

    Q_INVOKABLE void publishTag(const QString &area, const QString &device,
                                const QString &tag, double value);
    Q_INVOKABLE void subscribeTag(const QString &area, const QString &device,
                                   const QString &tag);
    Q_INVOKABLE void generateMockData();
    Q_INVOKABLE QVariantMap diagnosticAt(int index) const;

    bool mockMode() const { return m_mockMode; }
    void setMockMode(bool enabled);
    bool isConnected() const { return m_connected; }
    QString brokerUrl() const { return QString::fromStdString(m_brokerUri); }
    void setBrokerUrl(const QString &url);
    // C++-only composition-root gate. A formally admitted package may connect
    // only to the broker already authorized by the EnvironmentBindingSet.
    // Empty means CandidateReadyInactive; QML cannot install authorization.
    void enforcePackageBrokerAuthorization(const QString &authorizedBrokerUri);
    bool packageBrokerGuardEnabled() const { return m_packageBrokerGuard; }
    bool approvedBrokerConfigured() const {
        return !m_packageBrokerGuard || !m_authorizedBrokerUri.empty();
    }
    QVariantList diagnostics() const;

signals:
    /// Controlled sample projection. RuntimeDataBridge is the consumer/authority.
    void tagUpdated(const QString &tagPath, double value, int quality, qint64 timestamp);

    void connectionChanged();

    /// Exact transport/session state projection for the ONE Runtime authority.
    /// Value is IRuntimeMessagingPort::ConnectionState encoded as int.
    void runtimeConnectionStateChanged(int state);

    void mockModeChanged();
    void brokerUrlChanged();
    void brokerAuthorizationChanged();
    void diagnosticsChanged();

    /// Retained for explicit Mock-mode compatibility only. Real-mode product
    /// data bindings must consume RuntimeDataBridge instead.
    void tagValueChanged(const QString &tagPath);

private slots:
    void onMockTimerTick();

private:
    void initialize();
    void wirePortSinks();
    bool endpointAuthorized() const;
    void startConnectionAttempt();
    void retireTransport();
    void scheduleRecovery();
    void rejectConnectionRequest();
    void publishConnectionState(huayan::runtime::messaging::ConnectionState state);
    void deliverTagUpdate(const huayan::runtime::messaging::TagUpdate &update);
    void deliverSourceUpdate(const huayan::runtime::messaging::SourceUpdate &update);
    void deliverStateChange(huayan::runtime::messaging::ConnectionState state);
    void detachPortSinks();
    void onPortTagUpdate(const huayan::runtime::messaging::TagUpdate &update);
    void onPortSourceUpdate(const huayan::runtime::messaging::SourceUpdate &update);
    void onPortStateChange(huayan::runtime::messaging::ConnectionState state);
    void updateSourceDiagnostic(const QString &sourceName, const QString &type,
                                 SourceStatus status);

    void initMockTags();
    void updateMockTag(const QString &tagPath);
    void registerKnownSources();
    void clearMockTagData();

    std::string m_brokerUri;
    // Mandatory for formal package sessions; never writable from QML.
    bool m_packageBrokerGuard = false;
    // Rejected edit must not activate a previously stored plaintext endpoint.
    // Existing admitted sessions remain valid, but new attempts require a fresh
    // explicitly accepted configuration/authority.
    bool m_connectRequestRejected = false;
    std::string m_authorizedBrokerUri;
    bool m_mockMode = false;
    bool m_connected = false;
    std::shared_ptr<huayan::runtime::messaging::IRuntimeMessagingPort> m_port;
    const std::shared_ptr<const std::set<std::string>> m_acceptedTagDomain;
    QPointer<RuntimeDataBridge> m_tagAuthority;
    std::atomic<bool> sinksDetached_{false};
    std::atomic<unsigned long long> sinkEpoch_{0};

    /// Explicit Mock-mode data only. Real transport samples are never inserted.
    mutable QMutex m_dataMutex;
    QHash<QString, TagDataPoint> m_tagData;

    mutable QMutex m_diagMutex;
    QVector<SourceDiagnostic> m_diagnostics;
    int diagnosticCounters_[3] = {0, 0, 0};

    QTimer *mockTimer_ = nullptr;
    // Recovery runs on the bridge owner thread, never inside a Paho callback.
    QTimer *recoveryTimer_ = nullptr;
    QTimer *attemptDeadline_ = nullptr;
    bool m_sessionRequested = false;
    bool m_attemptInFlight = false;
    bool m_attemptIssued = false;
    bool m_retiringTransport = false;
    bool m_callingPortConnect = false;
    bool m_teardownPending = false;
    bool m_authorizationChanging = false;
    bool m_stopping = false;
    bool m_publishingConnectionState = false;
    int m_pendingConnectionState = -1;
    bool m_hadConnection = false;
    // A recovered subscription can replay broker-retained values. For each
    // tag, wait for a new valid live sample before restoring freshness.
    bool m_recoveryGeneration = false;
    QSet<QString> m_recoveredLiveTags;
    int m_recoveryAttempts = 0;
    static constexpr int kMaxRecoveryAttempts = 3;
    static constexpr int kRecoveryBaseDelayMs = 500;
    // Paho's connectTimeout cannot bound CONNACK followed by absent SUBACK.
    // This owner-thread deadline covers the complete admission attempt.
    static constexpr int kFullAttemptTimeoutMs = 8000;

    struct MockTagState {
        double value;
        double trend;
        double min;
        double max;
        int tick;
    };
    QHash<QString, MockTagState> m_mockTags;
};

} // namespace dashboard
} // namespace huayan
