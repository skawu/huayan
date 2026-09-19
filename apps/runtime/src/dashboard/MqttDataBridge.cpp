/// Huayan V0.5.1.0 — MqttDataBridge implementation.
///
/// Bridges MQTT real-time tag data into QML via Q_PROPERTY + signals.
/// Supports mock mode for development and testing.

#include "MqttDataBridge.h"

#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRandomGenerator>
#include <QStringList>
#include <QThread>
#include <QDebug>

namespace huayan {
namespace dashboard {

namespace msg = huayan::runtime::messaging;

// ══════════════════════════════════════════════════════════════════
// MqttDataBridge
// ══════════════════════════════════════════════════════════════════

MqttDataBridge::MqttDataBridge(QObject *parent)
    : MqttDataBridge(nullptr, parent)
{
}

MqttDataBridge::MqttDataBridge(
    std::shared_ptr<msg::IRuntimeMessagingPort> port, QObject *parent)
    : QObject(parent)
    , m_brokerUri("tcp://localhost:1883")
    , m_port(std::move(port))
{
    // Mock data timer (1 second intervals).  It is deliberately NOT started
    // here: #1187 frozen requirement 6 forbids a default construction from
    // starting mock data.  The timer only runs after an explicit
    // `setMockMode(true)` (or an explicit Mock Adapter selection).
    mockTimer_ = new QTimer(this);
    mockTimer_->setInterval(1000);
    connect(mockTimer_, &QTimer::timeout, this, &MqttDataBridge::onMockTimerTick);

    // Real mode by default: publish the discovery rows without asserting any
    // session success and without seeding fabricated tag values.
    registerKnownSources();

    wirePortSinks();

    qInfo() << "MqttDataBridge initialized (mock mode:" << m_mockMode
            << ", adapter port:" << (m_port ? "present" : "absent") << ")";
}

MqttDataBridge::~MqttDataBridge()
{
    // #1187 frozen requirement 7: detach every projection BEFORE the session is
    // torn down, so a callback already on the transport thread cannot reach a
    // half-destroyed bridge.  `this` is also the context object of each queued
    // trampoline, so Qt discards any delivery still pending at destruction.
    detachPortSinks();

    // The adapter boundary owns the session; disconnecting is idempotent.
    if (m_port && m_port->isConnected())
        m_port->disconnect();
}

void MqttDataBridge::wirePortSinks()
{
    if (!m_port)
        return;
    // The sinks stay transport-thread entry points; the trampolines below
    // marshal delivery onto this bridge's thread (#1187 requirement 7).
    m_port->setTagSink([this](const msg::TagUpdate &u) { deliverTagUpdate(u); });
    m_port->setSourceSink(
        [this](const msg::SourceUpdate &u) { deliverSourceUpdate(u); });
    m_port->setStateSink(
        [this](msg::ConnectionState s) { deliverStateChange(s); });
}

void MqttDataBridge::detachPortSinks()
{
    sinksDetached_.store(true, std::memory_order_release);
    if (!m_port)
        return;
    // Drop the projections; the adapter keeps owning the session itself.
    m_port->setTagSink(msg::IRuntimeMessagingPort::TagSink{});
    m_port->setSourceSink(msg::IRuntimeMessagingPort::SourceSink{});
    m_port->setStateSink(msg::IRuntimeMessagingPort::StateSink{});
}

void MqttDataBridge::deliverTagUpdate(const msg::TagUpdate &update)
{
    if (sinksDetached_.load(std::memory_order_acquire))
        return;
    if (QThread::currentThread() != thread()) {
        // Transport thread: hand the projection to this object's thread.
        QMetaObject::invokeMethod(
            this, [this, update] { onPortTagUpdate(update); },
            Qt::QueuedConnection);
        return;
    }
    onPortTagUpdate(update);
}

void MqttDataBridge::deliverSourceUpdate(const msg::SourceUpdate &update)
{
    if (sinksDetached_.load(std::memory_order_acquire))
        return;
    if (QThread::currentThread() != thread()) {
        QMetaObject::invokeMethod(
            this, [this, update] { onPortSourceUpdate(update); },
            Qt::QueuedConnection);
        return;
    }
    onPortSourceUpdate(update);
}

void MqttDataBridge::deliverStateChange(msg::ConnectionState state)
{
    if (sinksDetached_.load(std::memory_order_acquire))
        return;
    if (QThread::currentThread() != thread()) {
        QMetaObject::invokeMethod(
            this, [this, state] { onPortStateChange(state); },
            Qt::QueuedConnection);
        return;
    }
    onPortStateChange(state);
}

void MqttDataBridge::onPortTagUpdate(const msg::TagUpdate &update)
{
    const QString tagPath = QString::fromStdString(update.tagPath);
    {
        QMutexLocker lock(&m_dataMutex);
        TagDataPoint point;
        point.value = update.value;
        point.quality = static_cast<TagQuality>(update.quality);
        point.timestamp = update.timestamp;
        m_tagData.insert(tagPath, point);
    }
    emit tagUpdated(tagPath, update.value, update.quality, update.timestamp);
    emit tagValueChanged(tagPath);
}

void MqttDataBridge::onPortSourceUpdate(const msg::SourceUpdate &update)
{
    SourceStatus status = SourceStatus::Disconnected;
    switch (update.state) {
    case msg::ConnectionState::Connected:   status = SourceStatus::Connected; break;
    case msg::ConnectionState::Connecting:  status = SourceStatus::Connecting; break;
    case msg::ConnectionState::Error:       status = SourceStatus::Error; break;
    case msg::ConnectionState::Disconnected: break;
    }
    updateSourceDiagnostic(QString::fromStdString(update.name),
                           QString::fromStdString(update.type), status);
}

void MqttDataBridge::onPortStateChange(msg::ConnectionState state)
{
    m_connected = (state == msg::ConnectionState::Connected);
    const SourceStatus s = m_connected ? SourceStatus::Connected
        : (state == msg::ConnectionState::Connecting ? SourceStatus::Connecting
           : (state == msg::ConnectionState::Error ? SourceStatus::Error
                                                   : SourceStatus::Disconnected));
    updateSourceDiagnostic(QStringLiteral("MQTT Broker"), QStringLiteral("mqtt"), s);
    emit connectionChanged();
}

// ── Connection ──────────────────────────────────────────────────

void MqttDataBridge::connectToBroker()
{
    if (m_mockMode) {
        qInfo() << "MqttDataBridge: in mock mode, not connecting to broker";
        return;
    }

    if (m_connected) {
        qInfo() << "MqttDataBridge: already connected";
        return;
    }

    if (!m_port) {
        // #1187: fail closed — no adapter boundary means no real session.
        // Never substitute mock data for a requested real connection.
        qWarning() << "MqttDataBridge: no messaging adapter port available; "
                      "refusing to open a session (fail closed)";
        updateSourceDiagnostic(QStringLiteral("MQTT Broker"),
                               QStringLiteral("mqtt"), SourceStatus::Error);
        emit connectionChanged();
        return;
    }

    qInfo() << "MqttDataBridge: connecting via adapter to"
            << QString::fromStdString(m_brokerUri);
    updateSourceDiagnostic(QStringLiteral("MQTT Broker"), QStringLiteral("mqtt"),
                           SourceStatus::Connecting);
    m_port->connect(m_brokerUri);
}

void MqttDataBridge::disconnectFromBroker()
{
    if (m_port && m_port->isConnected())
        m_port->disconnect();

    m_connected = false;
    emit connectionChanged();

    updateSourceDiagnostic(QStringLiteral("MQTT Broker"), QStringLiteral("mqtt"),
                           SourceStatus::Disconnected);
}

// NOTE (#1187): wire-format/topic parsing moved to the adapter boundary
// (`src/adapters/mqtt-bridge`).  This bridge now only projects the controlled
// TagUpdate/SourceUpdate structures delivered through the messaging port.

void MqttDataBridge::updateSourceDiagnostic(const QString &sourceName,
                                             const QString &type,
                                             SourceStatus status)
{
    QMutexLocker lock(&m_diagMutex);

    // Try to update existing entry
    for (auto &diag : m_diagnostics) {
        if (diag.name == sourceName) {
            diag.status = status;
            diag.messageCount++;
            if (status == SourceStatus::Connected) {
                diag.lastHeartbeat = QDateTime::currentDateTime()
                    .toString("hh:mm:ss");
            }
            emit diagnosticsChanged();
            return;
        }
    }

    // Add new entry
    SourceDiagnostic diag;
    diag.name = sourceName;
    diag.type = type;
    diag.status = status;
    diag.messageCount = 1;
    if (status == SourceStatus::Connected) {
        diag.lastHeartbeat = QDateTime::currentDateTime()
            .toString("hh:mm:ss");
    }
    m_diagnostics.append(diag);

    emit diagnosticsChanged();
}

// ── Tag Query Methods ───────────────────────────────────────────

double MqttDataBridge::tagValue(const QString &tagPath) const
{
    QMutexLocker lock(&m_dataMutex);
    auto it = m_tagData.constFind(tagPath);
    if (it != m_tagData.constEnd()) {
        return it->value;
    }
    return 0.0;
}

int MqttDataBridge::tagQuality(const QString &tagPath) const
{
    QMutexLocker lock(&m_dataMutex);
    auto it = m_tagData.constFind(tagPath);
    if (it != m_tagData.constEnd()) {
        return static_cast<int>(it->quality);
    }
    return static_cast<int>(TagQuality::Bad);
}

QString MqttDataBridge::tagQualityLabel(const QString &tagPath) const
{
    int q = tagQuality(tagPath);
    switch (static_cast<TagQuality>(q)) {
        case TagQuality::Good:      return QStringLiteral("Good");
        case TagQuality::Uncertain: return QStringLiteral("Uncertain");
        case TagQuality::Bad:
        default:                    return QStringLiteral("Bad");
    }
}

void MqttDataBridge::publishTag(const QString &area, const QString &device,
                                 const QString &tag, double value)
{
    if (m_mockMode) {
        // In mock mode, update the local data store directly
        QString tagPath = area + "/" + device + "/" + tag;
        {
            QMutexLocker lock(&m_dataMutex);
            m_tagData[tagPath] = {value, TagQuality::Good,
                                 QDateTime::currentSecsSinceEpoch()};
        }
        emit tagUpdated(tagPath, value, static_cast<int>(TagQuality::Good),
                        QDateTime::currentSecsSinceEpoch());
        emit tagValueChanged(tagPath);
        return;
    }

    if (!m_port || !m_port->isConnected()) {
        // Fail closed: no session, no publish.  The adapter never invents one.
        qWarning() << "MqttDataBridge: no active session via adapter; "
                      "publish refused";
        return;
    }

    // The Runtime hands the adapter a controlled command; wire encoding of the
    // payload/topic belongs to the adapter boundary.
    msg::PublishCommand command;
    command.tagPath = area.toStdString() + "/" + device.toStdString() + "/"
        + tag.toStdString();
    command.value = value;

    const msg::CommandResult result = m_port->publish(command);
    if (!result.accepted) {
        qWarning() << "MqttDataBridge: publish refused by adapter:"
                   << QString::fromStdString(result.detail);
    }
}

void MqttDataBridge::subscribeTag(const QString &area, const QString &device,
                                   const QString &tag)
{
    // Subscriptions are owned by the adapter boundary (it subscribes the
    // canonical tag namespace on connect).  A per-tag subscribe from the UI is
    // intentionally a no-op: the Runtime must not drive the protocol session.
    Q_UNUSED(area)
    Q_UNUSED(device)
    Q_UNUSED(tag)
}

// ── Discovery rows / mock data ──────────────────────────────────

void MqttDataBridge::registerKnownSources()
{
    // #1187 frozen requirement 6: no fabricated success.  These rows keep the
    // diagnostics surface stable, but their state is the truthful "nothing has
    // been observed yet" - they are never seeded as Connected.
    updateSourceDiagnostic(QStringLiteral("MQTT Broker"),
                           QStringLiteral("mqtt"), SourceStatus::Disconnected);
    updateSourceDiagnostic(QStringLiteral("Modbus Gateway"),
                           QStringLiteral("modbus"), SourceStatus::Disconnected);
    updateSourceDiagnostic(QStringLiteral("OPC UA Gateway"),
                           QStringLiteral("opcua"), SourceStatus::Disconnected);
}

void MqttDataBridge::clearMockTagData()
{
    QStringList dropped;
    {
        QMutexLocker lock(&m_dataMutex);
        for (auto it = m_mockTags.constBegin(); it != m_mockTags.constEnd(); ++it) {
            if (!m_tagData.contains(it.key()))
                continue;
            m_tagData.remove(it.key());
            dropped.append(it.key());
        }
    }
    for (const QString &tagPath : dropped)
        emit tagValueChanged(tagPath);

    // Mock mode also fabricated the source states; restore the honest rows.
    registerKnownSources();

    if (!dropped.isEmpty()) {
        qInfo() << "MqttDataBridge: cleared" << dropped.size()
                << "fabricated mock tag value(s)";
    }
}

void MqttDataBridge::initMockTags()
{
    // Gas monitoring tags
    m_mockTags["GasMonitoring/Sensors/CH4"]  = {35.0,  0.3,  0.0, 100.0, 0};
    m_mockTags["GasMonitoring/Sensors/CO"]    = {12.5,  0.1,  0.0,  50.0, 0};
    m_mockTags["GasMonitoring/Sensors/O2"]    = {20.8, -0.05, 0.0,  25.0, 0};
    m_mockTags["GasMonitoring/Sensors/H2S"]   = {3.2,   0.05, 0.0,  20.0, 0};
    m_mockTags["GasMonitoring/Valves/V101"]   = {75.0,  0.0,  0.0, 100.0, 0};
    m_mockTags["GasMonitoring/Pumps/P101"]    = {1800,  5.0,  0.0, 3000,  0};

    // Ventilation tags
    m_mockTags["Ventilation/Fans/F101"]       = {1450,  2.0,  0.0, 3000,  0};
    m_mockTags["Ventilation/Fans/F102"]       = {1200, -1.5,  0.0, 3000,  0};
    m_mockTags["Ventilation/Ducts/DP001"]     = {250,   1.0,  0.0, 500,   0};
    m_mockTags["Ventilation/Ducts/Temp001"]   = {28.5,  0.1, -20,   60,   0};

    // Drainage tags
    m_mockTags["Drainage/Pumps/PD01"]         = {1500,  3.0,  0.0, 3000,  0};
    m_mockTags["Drainage/Tanks/TK01"]         = {65.0,  0.5,  0.0, 100.0, 0};
    m_mockTags["Drainage/Tanks/Level01"]      = {2.5,   0.05, 0.0,   5.0, 0};
    m_mockTags["Drainage/Tanks/Flow01"]       = {120,   1.0,  0.0, 300,   0};

    // Initialize tag data from mock state
    for (auto it = m_mockTags.constBegin(); it != m_mockTags.constEnd(); ++it) {
        {
            QMutexLocker lock(&m_dataMutex);
            m_tagData[it.key()] = {it->value, TagQuality::Good,
                                  QDateTime::currentSecsSinceEpoch()};
        }
    }

    // Initialize diagnostics with known sources
    updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Connected);
    updateSourceDiagnostic("Modbus Gateway", "modbus", SourceStatus::Connected);
    updateSourceDiagnostic("OPC UA Gateway", "opcua", SourceStatus::Connected);

    qInfo() << "MqttDataBridge: initialized" << m_mockTags.size() << "mock tags";
}

void MqttDataBridge::updateMockTag(const QString &tagPath)
{
    auto it = m_mockTags.find(tagPath);
    if (it == m_mockTags.end()) return;

    MockTagState &state = it.value();
    state.tick++;

    // Apply trend with some noise
    int randInt = QRandomGenerator::global()->bounded(-50, 51);  // [-50, 50]
    double noise = static_cast<double>(randInt) * 0.01;
    double newValue = state.value + state.trend + noise;

    // Oscillate for certain tags
    if (tagPath.contains("CH4") || tagPath.contains("CO") || 
        tagPath.contains("O2") || tagPath.contains("H2S")) {
        newValue += sin(state.tick * 0.1) * 2.0;
    }

    // Stay within bounds
    if (newValue < state.min) newValue = state.min;
    if (newValue > state.max) newValue = state.max;

    state.value = newValue;

    // Simulate occasional Bad quality for Pump P101 (every 30th tick)
    int qualityVal = 0;
    if (tagPath.contains("P101") && (state.tick % 30 == 0)) {
        qualityVal = 1; // Bad
    }

    {
        QMutexLocker lock(&m_dataMutex);
        m_tagData[tagPath] = {state.value, static_cast<TagQuality>(qualityVal),
                             QDateTime::currentSecsSinceEpoch()};
    }

    emit tagUpdated(tagPath, state.value, qualityVal,
                    QDateTime::currentSecsSinceEpoch());
    emit tagValueChanged(tagPath);
}

void MqttDataBridge::generateMockData()
{
    for (auto it = m_mockTags.constBegin(); it != m_mockTags.constEnd(); ++it) {
        updateMockTag(it.key());
    }
}

void MqttDataBridge::onMockTimerTick()
{
    if (!m_mockMode) return;
    generateMockData();
}

// ── Properties ──────────────────────────────────────────────────

void MqttDataBridge::setMockMode(bool enabled)
{
    if (m_mockMode == enabled) return;
    m_mockMode = enabled;

    if (m_mockMode) {
        // Explicitly selected mock: disconnect any real session, then start the
        // simulated data set.  This is the ONLY legal simulated-success path.
        disconnectFromBroker();
        initMockTags();
        mockTimer_->start();
        qInfo() << "MqttDataBridge: switched to explicit mock mode";
    } else {
        // Switch to real: stop mock timer, drop fabricated data, connect.
        mockTimer_->stop();
        clearMockTagData();
        connectToBroker();
        qInfo() << "MqttDataBridge: switched to real mode";
    }

    emit mockModeChanged();
}

void MqttDataBridge::setBrokerUrl(const QString &url)
{
    if (m_brokerUri == url.toStdString()) return;
    m_brokerUri = url.toStdString();

    if (!m_mockMode && m_connected) {
        // Reconnect with new URL
        disconnectFromBroker();
        connectToBroker();
    }

    emit brokerUrlChanged();
}

QVariantList MqttDataBridge::diagnostics() const
{
    QMutexLocker lock(&m_diagMutex);
    QVariantList result;
    for (const auto &diag : m_diagnostics) {
        QVariantMap entry;
        entry["name"] = diag.name;
        entry["type"] = diag.type;
        entry["status"] = static_cast<int>(diag.status);
        entry["lastHeartbeat"] = diag.lastHeartbeat;
        entry["messageCount"] = diag.messageCount;
        result.append(entry);
    }
    return result;
}

QVariantMap MqttDataBridge::diagnosticAt(int index) const
{
    QMutexLocker lock(&m_diagMutex);
    if (index < 0 || index >= m_diagnostics.size()) return {};

    const auto &diag = m_diagnostics.at(index);
    QVariantMap entry;
    entry["name"] = diag.name;
    entry["type"] = diag.type;
    entry["status"] = static_cast<int>(diag.status);
    entry["lastHeartbeat"] = diag.lastHeartbeat;
    entry["messageCount"] = diag.messageCount;
    return entry;
}

} // namespace dashboard
} // namespace huayan
