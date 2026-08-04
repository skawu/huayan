/// Huayan Runtime — 运行投影桥实现（Issue #1187）。
///
/// 本文件只做三件事：
///   1. 订阅受控运行投影消息（Tag 采样 / 数据源状态）；
///   2. 把受控消息投影到 QML（值、质量、时间、来源、诊断）；
///   3. 通过命令端口下发写请求，并把失败明确暴露出来。
///
/// 严禁出现：paho 头文件、Broker Client、连接重试、MQTT Topic 直接收发。

#include "MqttDataBridge.h"

#include "messaging/bus/HyEmbeddedBus.h"
#include "messaging/ports/HyRuntimeContracts.h"
#include "messaging/ports/IHyRuntimeCommandPort.h"

#include <QDateTime>
#include <QDebug>
#include <QMetaObject>
#include <QRandomGenerator>

#include <cmath>

namespace huayan {
namespace dashboard {

namespace {

using Huayan::Messaging::HyRuntimeQuality;
using Huayan::Messaging::HyRuntimeSourceState;

constexpr const char *kMockSourceName = "mock-feed";

TagQuality toTagQuality(HyRuntimeQuality quality)
{
    switch (quality) {
    case HyRuntimeQuality::Good:
        return TagQuality::Good;
    case HyRuntimeQuality::Uncertain:
        return TagQuality::Uncertain;
    case HyRuntimeQuality::Bad:
        break;
    }
    return TagQuality::Bad;
}

SourceStatus toSourceStatus(HyRuntimeSourceState state)
{
    switch (state) {
    case HyRuntimeSourceState::Disconnected:
        return SourceStatus::Disconnected;
    case HyRuntimeSourceState::Connecting:
        return SourceStatus::Connecting;
    case HyRuntimeSourceState::Connected:
        return SourceStatus::Connected;
    case HyRuntimeSourceState::Error:
        break;
    }
    return SourceStatus::Error;
}

} // namespace

// ══════════════════════════════════════════════════════════════════
// BusListener —— 受控消息订阅端；负责 Qt 线程切换
// ══════════════════════════════════════════════════════════════════

class MqttDataBridge::BusListener final : public Huayan::Messaging::HyBusListener {
public:
    explicit BusListener(MqttDataBridge *bridge) : bridge_(bridge) {}

    void onBusMessage(const Huayan::Messaging::HyBusMessage &message) override
    {
        if (bridge_ == nullptr) {
            return;
        }

        MqttDataBridge *bridge = bridge_;

        Huayan::Messaging::HyRuntimeTagSample sample;
        if (Huayan::Messaging::tryReadTagSample(message, &sample)) {
            const QString tagPath = QString::fromStdString(sample.tagPath);
            const double value = sample.value;
            const int quality = static_cast<int>(toTagQuality(sample.quality));
            const auto timestampMs = static_cast<qint64>(sample.timestampMs);

            // AutoConnection：协议线程 -> 队列投递，Qt 线程 -> 直接调用。
            QMetaObject::invokeMethod(
                bridge,
                [bridge, tagPath, value, quality, timestampMs] {
                    bridge->applyTagSample(tagPath, value, quality, timestampMs);
                },
                Qt::AutoConnection);
            return;
        }

        Huayan::Messaging::HyRuntimeSourceStatus status;
        if (Huayan::Messaging::tryReadSourceStatus(message, &status)) {
            const QString source = QString::fromStdString(status.source);
            const QString kind = QString::fromStdString(status.kind);
            const int state = static_cast<int>(toSourceStatus(status.state));
            const QString detail = QString::fromStdString(status.detail);
            const int authority = static_cast<int>(status.authority);

            QMetaObject::invokeMethod(
                bridge,
                [bridge, source, kind, state, detail, authority] {
                    bridge->applySourceStatus(source, kind, state, detail, authority);
                },
                Qt::AutoConnection);
        }
    }

private:
    MqttDataBridge *bridge_ = nullptr;
};

// ══════════════════════════════════════════════════════════════════
// MqttDataBridge
// ══════════════════════════════════════════════════════════════════

MqttDataBridge::MqttDataBridge(QObject *parent)
    : QObject(parent)
    , listener_(std::make_unique<BusListener>(this))
{
    mockTimer_ = new QTimer(this);
    mockTimer_->setInterval(1000);
    connect(mockTimer_, &QTimer::timeout, this, &MqttDataBridge::onMockTimerTick);

    qInfo() << "MqttDataBridge (runtime projection) initialized; mock disabled by default";
}

MqttDataBridge::~MqttDataBridge()
{
    detachRuntimeBus();
}

// ── 组合根装配 ──────────────────────────────────────────────────

void MqttDataBridge::attachRuntimeBus(Huayan::Messaging::HyEmbeddedBus *bus)
{
    if (bus_ == bus) {
        return;
    }
    detachRuntimeBus();
    if (bus == nullptr) {
        return;
    }

    bus_ = bus;
    bus_->subscribe(Huayan::Messaging::HyRuntimeSchema::kTagTopicFilter, listener_.get());
    bus_->subscribe(Huayan::Messaging::HyRuntimeSchema::kSourceTopicFilter, listener_.get());
}

void MqttDataBridge::detachRuntimeBus()
{
    if (bus_ == nullptr) {
        return;
    }
    bus_->unsubscribe(Huayan::Messaging::HyRuntimeSchema::kTagTopicFilter, listener_.get());
    bus_->unsubscribe(Huayan::Messaging::HyRuntimeSchema::kSourceTopicFilter, listener_.get());
    bus_ = nullptr;
}

void MqttDataBridge::setCommandPort(Huayan::Messaging::IHyRuntimeCommandPort *port)
{
    commandPort_ = port;
}

void MqttDataBridge::setPrimarySourceName(const QString &sourceName)
{
    if (primarySource_ == sourceName) {
        return;
    }
    primarySource_ = sourceName;

    // 主会话身份变化时，连接状态必须回落到 false，等待新主会话上报。
    if (connected_) {
        connected_ = false;
        emit connectionChanged();
    }

    qInfo() << "MqttDataBridge: primary MQTT session source =" << primarySource_;
}

void MqttDataBridge::setBrokerUrl(const QString &url)
{
    if (brokerUrl_ == url) {
        return;
    }
    brokerUrl_ = url;
    emit brokerUrlChanged();
}

void MqttDataBridge::setMockEnabled(bool enabled)
{
    if (mockMode_ == enabled) {
        return;
    }
    mockMode_ = enabled;

    if (mockMode_) {
        initMockTags();
        mockTimer_->start();
        qInfo() << "MqttDataBridge: mock data source explicitly ENABLED";
    } else {
        mockTimer_->stop();
        updateSourceDiagnostic(QString::fromLatin1(kMockSourceName), QStringLiteral("mock"),
                               SourceStatus::Disconnected, QStringLiteral("模拟数据源已停用"));
        qInfo() << "MqttDataBridge: mock data source disabled";
    }

    emit mockModeChanged();
}

// ── 受控消息投影 ────────────────────────────────────────────────

void MqttDataBridge::applyTagSample(const QString &tagPath, double value,
                                    int quality, qint64 timestampMs)
{
    if (tagPath.isEmpty()) {
        return;
    }

    {
        QMutexLocker lock(&dataMutex_);
        tagData_[tagPath] = {value, static_cast<TagQuality>(quality), timestampMs};
    }

    emit tagUpdated(tagPath, value, quality, timestampMs);
    emit tagValueChanged(tagPath);
}

void MqttDataBridge::applySourceStatus(const QString &source, const QString &kind,
                                       int state, const QString &detail,
                                       int authority)
{
    if (source.isEmpty()) {
        return;
    }

    const auto status = static_cast<SourceStatus>(state);
    updateSourceDiagnostic(source, kind.isEmpty() ? QStringLiteral("mqtt") : kind, status, detail);

    // ── 连接状态唯一来源：主 MQTT 会话 + Session 权威（Issue #1188 P0-2）──
    //
    // 以下来源 **一律不得** 改变 connected：
    //   - Modbus / OPC UA 等其他协议数据源；
    //   - mock 模拟源；
    //   - "<source>/protocol" 报文解析诊断（kind = "protocol"）；
    //   - 任何未显式声明为主会话的来源；
    //   - `_sys/*` 外部业务报文（authority != Session）——即使 source 与主源
    //     同名、kind 同为 "mqtt"，也不能伪造或翻转连接状态。
    //
    // 未配置主会话来源时保持失败关闭：connected 恒为 false。
    if (primarySource_.isEmpty()) {
        return;
    }
    if (source != primarySource_) {
        return;
    }
    if (kind != QStringLiteral("mqtt")) {
        // 同名但非会话身份（例如协议诊断）不得翻转连接状态。
        return;
    }
    if (authority != static_cast<int>(Huayan::Messaging::HyRuntimeSourceAuthority::Session)) {
        // 非 Session 权威（ExternalSource / ProtocolDiagnostic / Mock）
        // 不得驱动 connected。
        return;
    }

    const bool nowConnected = (status == SourceStatus::Connected);
    if (nowConnected != connected_) {
        connected_ = nowConnected;
        emit connectionChanged();
    }
}

void MqttDataBridge::updateSourceDiagnostic(const QString &sourceName,
                                            const QString &type,
                                            SourceStatus status,
                                            const QString &detail)
{
    {
        QMutexLocker lock(&diagMutex_);

        bool found = false;
        for (auto &diag : diagnostics_) {
            if (diag.name == sourceName) {
                diag.type = type;
                diag.status = status;
                diag.detail = detail;
                diag.messageCount++;
                if (status == SourceStatus::Connected) {
                    diag.lastHeartbeat = QDateTime::currentDateTime().toString("hh:mm:ss");
                }
                found = true;
                break;
            }
        }

        if (!found) {
            SourceDiagnostic diag;
            diag.name = sourceName;
            diag.type = type;
            diag.status = status;
            diag.detail = detail;
            diag.messageCount = 1;
            if (status == SourceStatus::Connected) {
                diag.lastHeartbeat = QDateTime::currentDateTime().toString("hh:mm:ss");
            }
            diagnostics_.append(diag);
        }
    }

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
    const int q = tagQuality(tagPath);
    switch (static_cast<TagQuality>(q)) {
        case TagQuality::Good:      return QStringLiteral("Good");
        case TagQuality::Uncertain: return QStringLiteral("Uncertain");
        case TagQuality::Bad:
        default:                    return QStringLiteral("Bad");
    }
}

// ── 命令下发（只经受控端口）──────────────────────────────────────

bool MqttDataBridge::publishTag(const QString &area, const QString &device,
                                const QString &tag, double value)
{
    const QString tagPath = area + QLatin1Char('/') + device + QLatin1Char('/') + tag;

    if (commandPort_ == nullptr) {
        const QString reason = QStringLiteral("运行命令端口未装配，写请求被拒绝");
        qWarning() << "MqttDataBridge:" << reason << tagPath;
        emit commandFailed(tagPath, reason);
        return false;
    }

    std::string error;
    if (!commandPort_->writeTag(tagPath.toStdString(), value, &error)) {
        const QString reason = QString::fromStdString(error);
        qWarning() << "MqttDataBridge: write failed" << tagPath << reason;
        emit commandFailed(tagPath, reason);
        return false;
    }
    return true;
}

bool MqttDataBridge::subscribeTag(const QString &area, const QString &device,
                                  const QString &tag)
{
    const QString tagPath = area + QLatin1Char('/') + device + QLatin1Char('/') + tag;

    if (commandPort_ == nullptr) {
        const QString reason = QStringLiteral("运行命令端口未装配，订阅请求被拒绝");
        emit commandFailed(tagPath, reason);
        return false;
    }

    std::string error;
    if (!commandPort_->observeTag(tagPath.toStdString(), &error)) {
        const QString reason = QString::fromStdString(error);
        qWarning() << "MqttDataBridge: observe failed" << tagPath << reason;
        emit commandFailed(tagPath, reason);
        return false;
    }
    return true;
}

// ── Mock Data（必须显式启用）─────────────────────────────────────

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

    const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    for (auto it = mockTags_.constBegin(); it != mockTags_.constEnd(); ++it) {
        QMutexLocker lock(&dataMutex_);
        tagData_[it.key()] = {it->value, TagQuality::Good, nowMs};
    }

    // 模拟源单独登记为 kind="mock"，绝不冒充 MQTT / Modbus / OPC UA 真实连接。
    updateSourceDiagnostic(QString::fromLatin1(kMockSourceName), QStringLiteral("mock"),
                           SourceStatus::Connected,
                           QStringLiteral("模拟数据源（显式启用）"));

    qInfo() << "MqttDataBridge: initialized" << mockTags_.size() << "mock tags";
}

void MqttDataBridge::updateMockTag(const QString &tagPath)
{
    auto it = mockTags_.find(tagPath);
    if (it == mockTags_.end()) {
        return;
    }

    MockTagState &state = it.value();
    state.tick++;

    const int randInt = QRandomGenerator::global()->bounded(-50, 51);  // [-50, 50]
    const double noise = static_cast<double>(randInt) * 0.01;
    double newValue = state.value + state.trend + noise;

    if (tagPath.contains("CH4") || tagPath.contains("CO") ||
        tagPath.contains("O2") || tagPath.contains("H2S")) {
        newValue += std::sin(state.tick * 0.1) * 2.0;
    }

    if (newValue < state.min) newValue = state.min;
    if (newValue > state.max) newValue = state.max;

    state.value = newValue;

    int qualityVal = 0;
    if (tagPath.contains("P101") && (state.tick % 30 == 0)) {
        qualityVal = 1; // Bad
    }

    applyTagSample(tagPath, state.value, qualityVal, QDateTime::currentMSecsSinceEpoch());
}

void MqttDataBridge::generateMockData()
{
    if (!mockMode_) {
        qWarning() << "MqttDataBridge: mock data requested while mock mode is disabled — ignored";
        return;
    }
    const QList<QString> keys = mockTags_.keys();
    for (const QString &key : keys) {
        updateMockTag(key);
    }
}

void MqttDataBridge::onMockTimerTick()
{
    if (!mockMode_) {
        return;
    }
    generateMockData();
}

// ── Diagnostics ─────────────────────────────────────────────────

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
        entry["detail"] = diag.detail;
        entry["messageCount"] = diag.messageCount;
        result.append(entry);
    }
    return result;
}

QVariantMap MqttDataBridge::diagnosticAt(int index) const
{
    QMutexLocker lock(&diagMutex_);
    if (index < 0 || index >= diagnostics_.size()) {
        return {};
    }

    const auto &diag = diagnostics_.at(index);
    QVariantMap entry;
    entry["name"] = diag.name;
    entry["type"] = diag.type;
    entry["status"] = static_cast<int>(diag.status);
    entry["lastHeartbeat"] = diag.lastHeartbeat;
    entry["detail"] = diag.detail;
    entry["messageCount"] = diag.messageCount;
    return entry;
}

} // namespace dashboard
} // namespace huayan
