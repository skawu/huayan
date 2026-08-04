/// Huayan Runtime 投影层测试（Issue #1187）。
///
/// 覆盖：
/// - Adapter → 受控总线 → Qt 投影 的数据传递；
/// - 连接态只由真实数据源状态决定；
/// - 无 Broker 时不自动切换 mock；
/// - mock 必须显式启用，且不得冒充真实连接；
/// - 命令端口缺失/未就绪时写请求明确失败。

#include <QtTest>
#include <QSignalSpy>

#include "dashboard/MqttDataBridge.h"

#include "adapters/mqtt/HyPahoMqttAdapter.h"
#include "messaging/bus/HyEmbeddedBus.h"
#include "messaging/ports/HyRuntimeContracts.h"

#include <memory>
#include <string>

using huayan::dashboard::MqttDataBridge;
using huayan::dashboard::SourceStatus;
using huayan::dashboard::TagQuality;

using Huayan::Adapters::Mqtt::HyMqttAdapterConfig;
using Huayan::Adapters::Mqtt::HyPahoMqttAdapter;
using Huayan::Messaging::HyEmbeddedBus;
using Huayan::Messaging::HyRuntimeSourceAuthority;
using Huayan::Messaging::HyRuntimeSourceState;
using Huayan::Messaging::HyRuntimeSourceStatus;

namespace {

HyMqttAdapterConfig unreachableConfig()
{
    HyMqttAdapterConfig config;
    config.brokerUri = "tcp://127.0.0.1:1";
    config.clientId = "huayan-projection-test";
    config.sourceName = "mqtt-broker";
    config.connectTimeoutMs = 1500;
    config.automaticReconnect = false;
    config.subscriptions.clear();
    return config;
}

} // namespace

class TestRuntimeProjection : public QObject {
    Q_OBJECT

private slots:
    void adapterSampleReachesQtProjection();
    void connectionStateFollowsControlledSourceStatus();
    void noBrokerDoesNotEnableMock();
    void explicitMockDoesNotFakeConnection();
    void writeWithoutCommandPortFails();
    void writeThroughDisconnectedAdapterFails();
    void nonPrimarySourcesNeverDriveConnectionState();
    void unconfiguredPrimarySourceStaysDisconnected();

    // ── Issue #1188 P0-2：伪造 `_sys` 不得改变 connected ───────
    void forgedSysSameNameCannotToggleConnected();

    // ── Issue #1188 P0-3：Adapter 释放后命令失败关闭 ───────────
    void commandPortReleasedFailsClosed();
};

void TestRuntimeProjection::adapterSampleReachesQtProjection()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    QSignalSpy spy(&bridge, &MqttDataBridge::tagUpdated);
    adapter.handleMessage(adapter.currentGeneration(), "huayan/v1/tags/Ventilation/Fans/F101",
                          R"({"value":1450.5,"quality":0,"timestampMs":1700000000000})");
    QCoreApplication::processEvents();

    QCOMPARE(spy.count(), 1);
    QCOMPARE(bridge.tagValue(QStringLiteral("Ventilation/Fans/F101")), 1450.5);
    QCOMPARE(bridge.tagQuality(QStringLiteral("Ventilation/Fans/F101")),
             static_cast<int>(TagQuality::Good));
    QCOMPARE(bridge.tagQualityLabel(QStringLiteral("Ventilation/Fans/F101")),
             QStringLiteral("Good"));
}

void TestRuntimeProjection::connectionStateFollowsControlledSourceStatus()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);
    // 连接态只认组合根显式指定的主 MQTT 会话源（Issue #1188）。
    bridge.setPrimarySourceName(QStringLiteral("mqtt-broker"));

    QVERIFY(!bridge.isConnected());

    HyRuntimeSourceStatus connected;
    connected.source = "mqtt-broker";
    connected.kind = "mqtt";
    connected.authority = HyRuntimeSourceAuthority::Session;
    connected.state = HyRuntimeSourceState::Connected;
    connected.timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
    bus.publish(Huayan::Messaging::makeSourceStatusMessage(connected));
    QCoreApplication::processEvents();
    QVERIFY(bridge.isConnected());

    HyRuntimeSourceStatus lost = connected;
    lost.state = HyRuntimeSourceState::Disconnected;
    lost.detail = "broker closed";
    bus.publish(Huayan::Messaging::makeSourceStatusMessage(lost));
    QCoreApplication::processEvents();
    QVERIFY(!bridge.isConnected());

    const QVariantList diagnostics = bridge.diagnostics();
    QCOMPARE(static_cast<int>(diagnostics.size()), 1);
    QCOMPARE(diagnostics.first().toMap().value("name").toString(),
             QStringLiteral("mqtt-broker"));
    QCOMPARE(diagnostics.first().toMap().value("status").toInt(),
             static_cast<int>(SourceStatus::Disconnected));
}

void TestRuntimeProjection::noBrokerDoesNotEnableMock()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    bridge.setCommandPort(&adapter);

    std::string error;
    QVERIFY2(!adapter.start(&error), "无 Broker 时必须失败");
    QCoreApplication::processEvents();

    QVERIFY2(!bridge.mockMode(), "连接失败不得自动切换到 mock");
    QVERIFY2(!bridge.isConnected(), "连接失败时必须显示未连接");
    QCOMPARE(bridge.tagValue(QStringLiteral("Ventilation/Fans/F101")), 0.0);
}

void TestRuntimeProjection::explicitMockDoesNotFakeConnection()
{
    MqttDataBridge bridge;
    QVERIFY(!bridge.mockMode());

    bridge.setMockEnabled(true);
    QVERIFY(bridge.mockMode());

    bridge.generateMockData();

    QVERIFY(bridge.tagValue(QStringLiteral("Ventilation/Fans/F101")) > 0.0);
    QVERIFY2(!bridge.isConnected(), "模拟数据不得冒充真实连接");

    bool sawMockSource = false;
    const QVariantList diagnostics = bridge.diagnostics();
    for (const QVariant &entry : diagnostics) {
        const QVariantMap map = entry.toMap();
        if (map.value("type").toString() == QStringLiteral("mock")) {
            sawMockSource = true;
        }
        QVERIFY2(map.value("name").toString() != QStringLiteral("MQTT Broker"),
                 "mock 不得登记为真实 MQTT Broker 源");
    }
    QVERIFY2(sawMockSource, "mock 数据源必须以 kind=mock 单独登记");
}

void TestRuntimeProjection::writeWithoutCommandPortFails()
{
    MqttDataBridge bridge;
    QSignalSpy spy(&bridge, &MqttDataBridge::commandFailed);

    QVERIFY(!bridge.publishTag(QStringLiteral("Area"), QStringLiteral("Device"),
                               QStringLiteral("Tag"), 1.0));
    QCOMPARE(spy.count(), 1);

    QVERIFY(!bridge.subscribeTag(QStringLiteral("Area"), QStringLiteral("Device"),
                                 QStringLiteral("Tag")));
    QCOMPARE(spy.count(), 2);
}

void TestRuntimeProjection::writeThroughDisconnectedAdapterFails()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    bridge.setCommandPort(&adapter);

    QSignalSpy spy(&bridge, &MqttDataBridge::commandFailed);
    QVERIFY(!bridge.publishTag(QStringLiteral("Area"), QStringLiteral("Device"),
                               QStringLiteral("Tag"), 1.0));
    QCOMPARE(spy.count(), 1);
    QVERIFY(!spy.first().at(1).toString().isEmpty());
}

void TestRuntimeProjection::nonPrimarySourcesNeverDriveConnectionState()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);
    bridge.setPrimarySourceName(QStringLiteral("mqtt-broker"));

    const auto publishStatus = [&bus](const std::string &source,
                                      const std::string &kind,
                                      HyRuntimeSourceState state,
                                      HyRuntimeSourceAuthority authority =
                                          HyRuntimeSourceAuthority::Session) {
        HyRuntimeSourceStatus status;
        status.source = source;
        status.kind = kind;
        status.authority = authority;
        status.state = state;
        status.timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
        bus.publish(Huayan::Messaging::makeSourceStatusMessage(status));
        QCoreApplication::processEvents();
    };

    // Modbus / OPC UA / mock / 协议诊断源都不得把 connected 置为 true。
    publishStatus("plc-modbus", "modbus", HyRuntimeSourceState::Connected);
    QVERIFY2(!bridge.isConnected(), "Modbus 源不得驱动 MQTT 连接态");

    publishStatus("plant-opcua", "opcua", HyRuntimeSourceState::Connected);
    QVERIFY2(!bridge.isConnected(), "OPC UA 源不得驱动 MQTT 连接态");

    publishStatus("mock-source", "mock", HyRuntimeSourceState::Connected);
    QVERIFY2(!bridge.isConnected(), "mock 源不得驱动 MQTT 连接态");

    publishStatus("mqtt-broker/protocol", "protocol", HyRuntimeSourceState::Error);
    QVERIFY2(!bridge.isConnected(), "协议诊断不得驱动 MQTT 连接态");

    // 只有主会话源本身可以置位。
    publishStatus("mqtt-broker", "mqtt", HyRuntimeSourceState::Connected);
    QVERIFY2(bridge.isConnected(), "主 MQTT 会话源必须驱动连接态");

    // 主源已连接后，协议解析错误只更新诊断，不得反转连接态。
    publishStatus("mqtt-broker/protocol", "protocol", HyRuntimeSourceState::Error);
    QVERIFY2(bridge.isConnected(), "协议解析错误不得反转已建立的连接态");
}

void TestRuntimeProjection::unconfiguredPrimarySourceStaysDisconnected()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);
    // 未显式配置主源时失败关闭：任何来源都不得把 connected 置为 true。
    QVERIFY(bridge.primarySourceName().isEmpty());

    HyRuntimeSourceStatus status;
    status.source = "mqtt-broker";
    status.kind = "mqtt";
    status.authority = HyRuntimeSourceAuthority::Session;
    status.state = HyRuntimeSourceState::Connected;
    status.timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
    bus.publish(Huayan::Messaging::makeSourceStatusMessage(status));
    QCoreApplication::processEvents();

    QVERIFY2(!bridge.isConnected(), "未配置主源时必须保持未连接");
}

void TestRuntimeProjection::forgedSysSameNameCannotToggleConnected()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);
    bridge.setPrimarySourceName(QStringLiteral("mqtt-broker"));
    QVERIFY(!bridge.isConnected());

    // 外部 `_sys/*` 报文即使与主源同名、kind=mqtt、status=connected，
    // 权威也是 ExternalSource：不得改变 Runtime connected（Issue #1188 P0-2）。
    const auto publishForged = [&bus](HyRuntimeSourceState state) {
        HyRuntimeSourceStatus forged;
        forged.source = "mqtt-broker";
        forged.kind = "mqtt";
        forged.authority = HyRuntimeSourceAuthority::ExternalSource;
        forged.state = state;
        forged.timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
        bus.publish(Huayan::Messaging::makeSourceStatusMessage(forged));
        QCoreApplication::processEvents();
    };

    publishForged(HyRuntimeSourceState::Connected);
    QVERIFY2(!bridge.isConnected(), "伪造同名 `_sys` connected 不得置 connected");

    publishForged(HyRuntimeSourceState::Disconnected);
    publishForged(HyRuntimeSourceState::Error);
    QVERIFY2(!bridge.isConnected(), "伪造同名 `_sys` 不得翻转 connected");

    // 只有 Adapter 真实 session 事件（Session 权威）可改变 connected。
    HyRuntimeSourceStatus session;
    session.source = "mqtt-broker";
    session.kind = "mqtt";
    session.authority = HyRuntimeSourceAuthority::Session;
    session.state = HyRuntimeSourceState::Connected;
    session.timestampMs = Huayan::Messaging::nowMillisSinceEpoch();
    bus.publish(Huayan::Messaging::makeSourceStatusMessage(session));
    QCoreApplication::processEvents();
    QVERIFY2(bridge.isConnected(), "Session 权威的主源状态必须驱动 connected");

    // Session 权威断开后，伪造报文仍不得把它重新置为 connected。
    session.state = HyRuntimeSourceState::Disconnected;
    bus.publish(Huayan::Messaging::makeSourceStatusMessage(session));
    QCoreApplication::processEvents();
    QVERIFY(!bridge.isConnected());

    publishForged(HyRuntimeSourceState::Connected);
    QVERIFY2(!bridge.isConnected(), "断开后伪造 `_sys` connected 不得重新置 connected");
}

void TestRuntimeProjection::commandPortReleasedFailsClosed()
{
    HyEmbeddedBus bus;
    MqttDataBridge bridge;
    bridge.attachRuntimeBus(&bus);

    std::unique_ptr<HyPahoMqttAdapter> adapter =
        std::make_unique<HyPahoMqttAdapter>(&bus, unreachableConfig());
    bridge.setCommandPort(adapter.get());

    // 组合根退出顺序（Issue #1188 P0-3）：先断开写端口，再 stop/reset Adapter。
    bridge.setCommandPort(nullptr);
    adapter->stop();
    adapter.reset();

    // Adapter 释放后，命令调用必须明确失败，不得崩溃。
    QVERIFY2(!bridge.publishTag(QStringLiteral("Area"), QStringLiteral("Device"),
                                QStringLiteral("Tag"), 1.0),
             "Adapter 释放后写请求必须失败关闭");

    QVERIFY2(!bridge.subscribeTag(QStringLiteral("Area"), QStringLiteral("Device"),
                                  QStringLiteral("Tag")),
             "Adapter 释放后订阅请求必须失败关闭");
}

QTEST_GUILESS_MAIN(TestRuntimeProjection)
#include "test_runtime_projection.moc"
