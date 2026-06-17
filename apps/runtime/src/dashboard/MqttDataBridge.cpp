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
#include <QDebug>

// paho-mqtt-cpp headers
#include <mqtt/async_client.h>
#include <mqtt/callback.h>
#include <mqtt/connect_options.h>

namespace huayan {
namespace dashboard {

// ══════════════════════════════════════════════════════════════════
// MQTT callback adapter
// ══════════════════════════════════════════════════════════════════

class MqttCallbackAdapter : public mqtt::callback {
public:
    explicit MqttCallbackAdapter(MqttDataBridge *bridge) : bridge_(bridge) {}

    void connected(const std::string & /*cause*/) override {
        bridge_->onMqttConnected();
    }

    void connection_lost(const std::string &cause) override {
        bridge_->onMqttConnectionLost(cause);
    }

    void message_arrived(mqtt::const_message_ptr msg) override {
        bridge_->onMqttMessageArrived(msg->get_topic(), msg->get_payload_str());
    }

private:
    MqttDataBridge *bridge_;
};

// ══════════════════════════════════════════════════════════════════
// MqttDataBridge
// ══════════════════════════════════════════════════════════════════

MqttDataBridge::MqttDataBridge(QObject *parent)
    : QObject(parent)
    , brokerUri_("tcp://localhost:1883")
    , clientId_("huayan-runtime-dashboard")
{
    // Initialize mock tags
    initMockTags();

    // Mock data timer (1 second intervals)
    mockTimer_ = new QTimer(this);
    mockTimer_->setInterval(1000);
    connect(mockTimer_, &QTimer::timeout, this, &MqttDataBridge::onMockTimerTick);

    if (mockMode_) {
        mockTimer_->start();
    }

    qInfo() << "MqttDataBridge initialized (mock mode:" << mockMode_ << ")";
}

MqttDataBridge::~MqttDataBridge()
{
    if (client_ && client_->is_connected()) {
        try {
            client_->disconnect()->wait();
        } catch (...) {
            // Silently ignore disconnect errors during shutdown
        }
    }
}

// ── Connection ──────────────────────────────────────────────────

void MqttDataBridge::connectToBroker()
{
    if (mockMode_) {
        qInfo() << "MqttDataBridge: in mock mode, not connecting to broker";
        return;
    }

    if (connected_) {
        qInfo() << "MqttDataBridge: already connected";
        return;
    }

    qInfo() << "MqttDataBridge: connecting to" << QString::fromStdString(brokerUri_);
    setupPahoClient();
}

void MqttDataBridge::disconnectFromBroker()
{
    if (client_ && client_->is_connected()) {
        try {
            client_->disconnect()->wait();
        } catch (...) {}
    }
    connected_ = false;
    emit connectionChanged();

    updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Disconnected);
}

void MqttDataBridge::setupPahoClient()
{
    try {
        callback_ = std::make_shared<MqttCallbackAdapter>(this);
        client_ = std::make_unique<mqtt::async_client>(brokerUri_, clientId_);
        client_->set_callback(*callback_);

        connectOpts_ = std::make_unique<mqtt::connect_options>();
        connectOpts_->set_keep_alive_interval(20);
        connectOpts_->set_clean_session(true);
        connectOpts_->set_automatic_reconnect(true);

        client_->connect(*connectOpts_)->wait();
        updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Connecting);
    } catch (const mqtt::exception &e) {
        qWarning() << "MqttDataBridge: connection failed:" << e.what();
        connected_ = false;
        updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Error);
        emit connectionChanged();
    }
}

// ── MQTT Callbacks ──────────────────────────────────────────────

void MqttDataBridge::onMqttConnected()
{
    connected_ = true;
    updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Connected);
    emit connectionChanged();

    // Subscribe to all tag topics
    try {
        client_->subscribe("huayan/v1/tags/#", 1);
        client_->subscribe("_sys/discovery/#", 1);
        client_->subscribe("_sys/health/#", 1);
        qInfo() << "MqttDataBridge: subscribed to huayan/v1/tags/#";
    } catch (const mqtt::exception &e) {
        qWarning() << "MqttDataBridge: subscribe failed:" << e.what();
    }
}

void MqttDataBridge::onMqttConnectionLost(const std::string &cause)
{
    connected_ = false;
    qWarning() << "MqttDataBridge: connection lost:" << QString::fromStdString(cause);
    updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Disconnected);
    emit connectionChanged();
}

void MqttDataBridge::onMqttMessageArrived(const std::string &topic,
                                            const std::string &payload)
{
    // Parse JSON payload
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(
        QByteArray::fromStdString(payload), &err);

    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return;  // Non-JSON message, ignore
    }

    QJsonObject json = doc.object();

    // Check for service discovery/health messages
    std::string topicStr = topic;
    if (topicStr.rfind("_sys/", 0) == 0) {
        // Parse discovery heartbeat or health response
        QString sourceName = json.value("name").toString();
        if (sourceName.isEmpty()) return;

        QString status = json.value("status").toString();

        SourceStatus s = SourceStatus::Disconnected;
        if (status == "ok") s = SourceStatus::Connected;
        else if (status == "starting") s = SourceStatus::Connecting;
        else s = SourceStatus::Error;

        // Determine type from name
        QString type = "mqtt";
        if (sourceName.contains("modbus", Qt::CaseInsensitive)) type = "modbus";
        else if (sourceName.contains("opcua", Qt::CaseInsensitive)
                 || sourceName.contains("opc-ua", Qt::CaseInsensitive)) type = "opcua";
        else if (sourceName.contains("realtime", Qt::CaseInsensitive)) type = "mqtt";

        updateSourceDiagnostic(sourceName, type, s);
        return;
    }

    // Parse tag data topic: huayan/v1/tags/{area}/{device}/{tag}
    parseTagPayload(topic, json);
}

void MqttDataBridge::parseTagPayload(const std::string &topic,
                                      const QJsonObject &json)
{
    // Topic format: huayan/v1/tags/{area}/{device}/{tag}
    // Extract the path after "huayan/v1/tags/"
    std::string prefix = "huayan/v1/tags/";
    if (topic.rfind(prefix, 0) != 0) return;

    std::string tagPath = topic.substr(prefix.size());

    // Also accept Sparkplug B style: spBv1.0/group/NDATA/device
    std::string spPrefix = "spBv1.0/";
    if (topic.rfind(spPrefix, 0) == 0) {
        auto parts = topic.find("/NDATA/");
        if (parts != std::string::npos) {
            tagPath = topic.substr(parts + 7);
        }
    }

    if (tagPath.empty()) return;

    QString qTagPath = QString::fromStdString(tagPath);

    double value = json.value("value").toDouble(json.value("v").toDouble(0.0));
    int quality = json.value("quality").toInt(json.value("q").toInt(0));
    qint64 timestamp = json.value("timestamp").toDouble(
                           json.value("ts").toDouble(
                               QDateTime::currentSecsSinceEpoch()));

    // Map quality: 0=Good, non-zero with specific semantics
    TagQuality tagQ = TagQuality::Good;
    QString qStr = json.value("qualityText").toString(
                       json.value("qt").toString());
    if (qStr == "Bad" || quality >= 192) tagQ = TagQuality::Bad;
    else if (qStr == "Uncertain" || (quality >= 64 && quality < 192))
        tagQ = TagQuality::Uncertain;

    {
        QMutexLocker lock(&dataMutex_);
        tagData_[qTagPath] = {value, tagQ, timestamp};
    }

    emit tagUpdated(qTagPath, value, static_cast<int>(tagQ), timestamp);
    emit tagValueChanged(qTagPath);
}

void MqttDataBridge::updateSourceDiagnostic(const QString &sourceName,
                                             const QString &type,
                                             SourceStatus status)
{
    QMutexLocker lock(&diagMutex_);

    // Try to update existing entry
    for (auto &diag : diagnostics_) {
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
    diagnostics_.append(diag);

    emit diagnosticsChanged();
}

// ── Tag Query Methods ───────────────────────────────────────────

double MqttDataBridge::tagValue(const QString &tagPath) const
{
    QMutexLocker lock(&dataMutex_);
    auto it = tagData_.constFind(tagPath);
    if (it != tagData_.constEnd()) {
        return it->value;
    }
    return 0.0;
}

int MqttDataBridge::tagQuality(const QString &tagPath) const
{
    QMutexLocker lock(&dataMutex_);
    auto it = tagData_.constFind(tagPath);
    if (it != tagData_.constEnd()) {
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
    if (mockMode_) {
        // In mock mode, update the local data store directly
        QString tagPath = area + "/" + device + "/" + tag;
        {
            QMutexLocker lock(&dataMutex_);
            tagData_[tagPath] = {value, TagQuality::Good,
                                 QDateTime::currentSecsSinceEpoch()};
        }
        emit tagUpdated(tagPath, value, static_cast<int>(TagQuality::Good),
                        QDateTime::currentSecsSinceEpoch());
        emit tagValueChanged(tagPath);
        return;
    }

    if (!client_ || !client_->is_connected()) {
        qWarning() << "MqttDataBridge: not connected, cannot publish";
        return;
    }

    // Build JSON payload
    QJsonObject payload;
    payload["value"] = value;
    payload["quality"] = 0;
    payload["qualityText"] = "Good";
    payload["timestamp"] = QDateTime::currentSecsSinceEpoch();

    std::string topic = "huayan/v1/tags/"
        + area.toStdString() + "/"
        + device.toStdString() + "/"
        + tag.toStdString();

    std::string jsonStr = QJsonDocument(payload).toJson(
        QJsonDocument::Compact).toStdString();

    try {
        client_->publish(topic, jsonStr, 1, false);
    } catch (const mqtt::exception &e) {
        qWarning() << "MqttDataBridge: publish failed:" << e.what();
    }
}

void MqttDataBridge::subscribeTag(const QString &area, const QString &device,
                                   const QString &tag)
{
    if (mockMode_ || !client_ || !client_->is_connected()) return;

    std::string topic = "huayan/v1/tags/"
        + area.toStdString() + "/"
        + device.toStdString() + "/"
        + tag.toStdString();

    try {
        client_->subscribe(topic, 1);
    } catch (const mqtt::exception &e) {
        qWarning() << "MqttDataBridge: subscribe failed:" << e.what();
    }
}

// ── Mock Data ───────────────────────────────────────────────────

void MqttDataBridge::initMockTags()
{
    // Gas monitoring tags
    mockTags_["GasMonitoring/Sensors/CH4"]  = {35.0,  0.3,  0.0, 100.0, 0};
    mockTags_["GasMonitoring/Sensors/CO"]    = {12.5,  0.1,  0.0,  50.0, 0};
    mockTags_["GasMonitoring/Sensors/O2"]    = {20.8, -0.05, 0.0,  25.0, 0};
    mockTags_["GasMonitoring/Sensors/H2S"]   = {3.2,   0.05, 0.0,  20.0, 0};
    mockTags_["GasMonitoring/Valves/V101"]   = {75.0,  0.0,  0.0, 100.0, 0};
    mockTags_["GasMonitoring/Pumps/P101"]    = {1800,  5.0,  0.0, 3000,  0};

    // Ventilation tags
    mockTags_["Ventilation/Fans/F101"]       = {1450,  2.0,  0.0, 3000,  0};
    mockTags_["Ventilation/Fans/F102"]       = {1200, -1.5,  0.0, 3000,  0};
    mockTags_["Ventilation/Ducts/DP001"]     = {250,   1.0,  0.0, 500,   0};
    mockTags_["Ventilation/Ducts/Temp001"]   = {28.5,  0.1, -20,   60,   0};

    // Drainage tags
    mockTags_["Drainage/Pumps/PD01"]         = {1500,  3.0,  0.0, 3000,  0};
    mockTags_["Drainage/Tanks/TK01"]         = {65.0,  0.5,  0.0, 100.0, 0};
    mockTags_["Drainage/Tanks/Level01"]      = {2.5,   0.05, 0.0,   5.0, 0};
    mockTags_["Drainage/Tanks/Flow01"]       = {120,   1.0,  0.0, 300,   0};

    // Initialize tag data from mock state
    for (auto it = mockTags_.constBegin(); it != mockTags_.constEnd(); ++it) {
        {
            QMutexLocker lock(&dataMutex_);
            tagData_[it.key()] = {it->value, TagQuality::Good,
                                  QDateTime::currentSecsSinceEpoch()};
        }
    }

    // Initialize diagnostics with known sources
    updateSourceDiagnostic("MQTT Broker", "mqtt", SourceStatus::Connected);
    updateSourceDiagnostic("Modbus Gateway", "modbus", SourceStatus::Connected);
    updateSourceDiagnostic("OPC UA Gateway", "opcua", SourceStatus::Connected);

    qInfo() << "MqttDataBridge: initialized" << mockTags_.size() << "mock tags";
}

void MqttDataBridge::updateMockTag(const QString &tagPath)
{
    auto it = mockTags_.find(tagPath);
    if (it == mockTags_.end()) return;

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
        QMutexLocker lock(&dataMutex_);
        tagData_[tagPath] = {state.value, static_cast<TagQuality>(qualityVal),
                             QDateTime::currentSecsSinceEpoch()};
    }

    emit tagUpdated(tagPath, state.value, qualityVal,
                    QDateTime::currentSecsSinceEpoch());
    emit tagValueChanged(tagPath);
}

void MqttDataBridge::generateMockData()
{
    QHash<QString, MockTagState> keys;
    {
        QMutexLocker lock(&dataMutex_);
        // Only generate for tags that exist in mockTags_
        for (auto it = mockTags_.constBegin(); it != mockTags_.constEnd(); ++it) {
            updateMockTag(it.key());
        }
    }
}

void MqttDataBridge::onMockTimerTick()
{
    if (!mockMode_) return;
    generateMockData();
}

// ── Properties ──────────────────────────────────────────────────

void MqttDataBridge::setMockMode(bool enabled)
{
    if (mockMode_ == enabled) return;
    mockMode_ = enabled;

    if (mockMode_) {
        // Switch to mock: disconnect from broker, start mock timer
        disconnectFromBroker();
        mockTimer_->start();
        initMockTags();
        qInfo() << "MqttDataBridge: switched to mock mode";
    } else {
        // Switch to real: stop mock timer, connect to broker
        mockTimer_->stop();
        connectToBroker();
        qInfo() << "MqttDataBridge: switched to real mode";
    }

    emit mockModeChanged();
}

void MqttDataBridge::setBrokerUrl(const QString &url)
{
    if (brokerUri_ == url.toStdString()) return;
    brokerUri_ = url.toStdString();

    if (!mockMode_ && connected_) {
        // Reconnect with new URL
        disconnectFromBroker();
        connectToBroker();
    }

    emit brokerUrlChanged();
}

QVariantList MqttDataBridge::diagnostics() const
{
    QMutexLocker lock(&diagMutex_);
    QVariantList result;
    for (const auto &diag : diagnostics_) {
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
    QMutexLocker lock(&diagMutex_);
    if (index < 0 || index >= diagnostics_.size()) return {};

    const auto &diag = diagnostics_.at(index);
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
