// #1177 ENG-P0 · Runtime 真实数据纵向（MQTT → 权威 tag 库）集成测试。
//
// 不依赖真实 broker / GUI / paho：用桩 IRuntimeMessagingPort 注入 MqttDataBridge，
// 驱动与生产等价的接线 tagUpdated → RuntimeDataBridge::applySample → 权威 tag 库，
// 确定性验证纵向契约：
//   1) 参考泵 .hy 的权威 tag（pressure/flow_rate/motor_status）经 tagPath 落入权威库，
//      质量 Good、来源 "mqtt"；
//   2) 未注册 tag（如 area/device/tag 风格 "PumpStation/pump01/pressure"）被拒绝
//      （这是真实纵向的关键契约：适配器只剥离 huayan/v1/tags/ 前缀，其余须与 .hy 的
//       name 逐字一致，否则 updateRuntimeSample 拒绝）；
//   3) 质量门控：wire quality=1(Bad)/2(Uncertain) 映射到 legacy Bad=2/Unknown=3；
//   4) --broker 自动连接：stub.connect 成功并回发 Connected 态 → bridge 投影 Connected，
//      即 main.cpp 中 --broker 自动连接路径的逻辑等价验证。

#include <QObject>
#include <QTest>
#include <QSignalSpy>
#include <QVariantMap>
#include <memory>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/runtimedatabridge.h"
#include "dashboard/MqttDataBridge.h"
#include "huayan/runtime/messaging/IRuntimeMessagingPort.h"

namespace rtmsg = huayan::runtime::messaging;

// ── 桩 messaging 端口：不连 socket，直接经 TagSink 注入样本 ──
class StubMessagingPort final : public rtmsg::IRuntimeMessagingPort {
public:
    bool connect(const std::string &) override {
        connected_ = true;
        if (stateSink_)
            stateSink_(rtmsg::ConnectionState::Connected);
        return true;
    }
    void disconnect() override {
        connected_ = false;
        if (stateSink_)
            stateSink_(rtmsg::ConnectionState::Disconnected);
    }
    bool isConnected() const override { return connected_; }
    rtmsg::CommandResult publish(const rtmsg::PublishCommand &) override { return {}; }
    void setTagSink(TagSink s) override { tagSink_ = std::move(s); }
    void setSourceSink(SourceSink s) override { sourceSink_ = std::move(s); }
    void setStateSink(StateSink s) override { stateSink_ = std::move(s); }
    rtmsg::CommandResult submitAction(const rtmsg::ActionCommand &,
                                      rtmsg::CommandMode) override { return {}; }
    rtmsg::CommandTicket submitActionTicket(const rtmsg::ActionCommand &,
                                            rtmsg::CommandMode) override { return {}; }
    bool isMockSelected() const override { return false; }
    std::int64_t sessionGeneration() const override { return 0; }
    void setActionOutcomeSink(ActionOutcomeSink) override {}

    // 模拟 transport sink 到达（不连接真实 broker）；桥的实际连接态门控仍生效。
    void pushTag(const std::string &path, double v, int q = 0,
                 std::int64_t ts = 0) {
        if (tagSink_)
            tagSink_(rtmsg::TagUpdate{path, v, q, ts});
    }

private:
    bool connected_ = false;
    TagSink tagSink_;
    SourceSink sourceSink_;
    StateSink stateSink_;
};

class TestRuntimeMqttVertical : public QObject {
    Q_OBJECT
private slots:
    void init();
    void cleanup();
    void referencePumpTagsDriveAuthoritativeStore();
    void unregisteredTagIsRejected();
    void qualityGatingIsProjected();
    void brokerAutoConnectProjectsConnectedState();

private:
    void wireBridgeToAuthority(huayan::dashboard::MqttDataBridge &bridge);

    std::shared_ptr<StubMessagingPort> m_port;
    huayan::tagstore::InMemoryTagStore *m_store = nullptr;
    TagServiceAdapter *m_tags = nullptr;
    RuntimeDataBridge *m_authority = nullptr;
};

void TestRuntimeMqttVertical::init()
{
    m_port = std::make_shared<StubMessagingPort>();
    m_store = new huayan::tagstore::InMemoryTagStore();
    // nullptr 父对象：cleanup() 显式 delete，避免作为测试 QObject 子对象被 Qt 二次析构导致 double-free。
    m_tags = new TagServiceAdapter(*m_store, *m_store, nullptr);
    // 与 examples/projects/pump-station-monitoring-canonical.hy 的 content.data.tags 一致
    m_tags->registerTag(QStringLiteral("pressure"), QStringLiteral("double"));
    m_tags->registerTag(QStringLiteral("flow_rate"), QStringLiteral("double"));
    m_tags->registerTag(QStringLiteral("motor_status"), QStringLiteral("int"));
    m_authority = new RuntimeDataBridge(m_tags, nullptr);
}

void TestRuntimeMqttVertical::cleanup()
{
    delete m_authority;
    delete m_tags;
    delete m_store;
    m_port.reset();
}

void TestRuntimeMqttVertical::wireBridgeToAuthority(
    huayan::dashboard::MqttDataBridge &bridge)
{
    // 与生产 main.cpp 完全等价的接线
    QObject::connect(&bridge, &huayan::dashboard::MqttDataBridge::tagUpdated, this,
        [this](const QString &tagPath, double value, int quality, qint64 timestamp) {
            m_authority->applySample(tagPath, QVariant(value), quality, timestamp,
                                     QStringLiteral("mqtt"));
        });
}

void TestRuntimeMqttVertical::referencePumpTagsDriveAuthoritativeStore()
{
    huayan::dashboard::MqttDataBridge bridge(m_port);
    wireBridgeToAuthority(bridge);
    bridge.connectToBroker();
    QTRY_VERIFY(bridge.isConnected());

    const qint64 ts = 1700000002000LL;
    m_port->pushTag("pressure", 1.28, 0, ts);
    m_port->pushTag("flow_rate", 86.5, 0, ts);
    m_port->pushTag("motor_status", 1.0, 0, ts);

    QTRY_COMPARE(m_authority->getTagValue(QStringLiteral("pressure")).toDouble(), 1.28);
    QTRY_COMPARE(m_authority->getTagValue(QStringLiteral("flow_rate")).toDouble(), 86.5);
    QTRY_COMPARE(m_authority->getTagValue(QStringLiteral("motor_status")).toDouble(), 1.0);

    const QVariantMap info =
        m_authority->getTagInfo(QStringLiteral("pressure"));
    // getTagInfo 的 quality 以 canonical SampleQuality 数值码暴露
    // （Good=0, Uncertain=1, Bad=2；注意与 wire TagQuality 的 0/1/2=Good/Bad/Uncertain 不同序）。
    QCOMPARE(info.value(QStringLiteral("quality")).toInt(), 0);
    QCOMPARE(info.value(QStringLiteral("source")).toString(), QStringLiteral("mqtt"));
}

void TestRuntimeMqttVertical::unregisteredTagIsRejected()
{
    huayan::dashboard::MqttDataBridge bridge(m_port);
    wireBridgeToAuthority(bridge);
    bridge.connectToBroker();
    QTRY_VERIFY(bridge.isConnected());

    QSignalSpy projected(&bridge, &huayan::dashboard::MqttDataBridge::tagUpdated);

    // 真实适配器只剥离 huayan/v1/tags/ 前缀，若 publisher 误用 area/device/tag 风格，
    // tagPath 与 .hy 的 name 不匹配 → 必须被权威库拒绝（不得凭空造值）。
    m_port->pushTag("PumpStation/pump01/pressure", 9.99, 0, 1700000003000LL);
    m_port->pushTag("not_registered", 4.2, 0, 1700000003000LL);

    // 确认两个未注册样本真正经过桥，而不是被连接态门控丢弃后虚假通过。
    QTRY_COMPARE(projected.count(), 2);

    QVERIFY(m_authority->getTagInfo(QStringLiteral("PumpStation/pump01/pressure")).isEmpty());
    QVERIFY(m_authority->getTagInfo(QStringLiteral("not_registered")).isEmpty());
    // 已注册 tag 仍保持默认/未污染
    QCOMPARE(m_authority->getTagValue(QStringLiteral("pressure")).toDouble(), 0.0);
}

void TestRuntimeMqttVertical::qualityGatingIsProjected()
{
    huayan::dashboard::MqttDataBridge bridge(m_port);
    wireBridgeToAuthority(bridge);
    bridge.connectToBroker();
    QTRY_VERIFY(bridge.isConnected());

    // wire TagQuality 适配码：0=Good, 1=Bad, 2=Uncertain；applySample 映射到
    // canonical SampleQuality（Good=0, Uncertain=1, Bad=2）。但 getTagInfo / tagQuality
    // 暴露的是 legacy 投影质量（Good=0, Stale=1, Bad=2, Unknown=3）——legacy 枚举无
    // Uncertain，故 canonical Uncertain 投影为 Unknown=3（legacy 层的已知限制，非本纵向缺陷）。
    // 关键门控：Bad 不得被误判为 Good（Bad=2≠0）。
    m_port->pushTag("pressure", 1.28, 1, 1700000004000LL); // wire Bad → legacy Bad=2
    QTRY_COMPARE(m_authority->getTagInfo(QStringLiteral("pressure"))
                     .value(QStringLiteral("quality")).toInt(),
                 2);

    m_port->pushTag("pressure", 1.30, 2, 1700000005000LL); // wire Uncertain → legacy Unknown=3
    QTRY_COMPARE(m_authority->getTagInfo(QStringLiteral("pressure"))
                     .value(QStringLiteral("quality")).toInt(),
                 3);

    m_port->pushTag("pressure", 1.31, 0, 1700000006000LL); // wire Good → legacy Good=0
    QTRY_COMPARE(m_authority->getTagInfo(QStringLiteral("pressure"))
                     .value(QStringLiteral("quality")).toInt(),
                 0);
}

void TestRuntimeMqttVertical::brokerAutoConnectProjectsConnectedState()
{
    huayan::dashboard::MqttDataBridge bridge(m_port);
    // 与生产 --broker 路径等价：bridge.connectToBroker() → m_port->connect() →
    // stub 回发 Connected 态 → bridge 投影 runtimeConnectionStateChanged(Connected)
    QSignalSpy spy(&bridge,
        &huayan::dashboard::MqttDataBridge::runtimeConnectionStateChanged);

    bridge.connectToBroker();

    QTRY_COMPARE(spy.count(), 1);
    QCOMPARE(spy.first().first().toInt(),
             static_cast<int>(rtmsg::ConnectionState::Connected));
    QCOMPARE(m_port->isConnected(), true);
}

QTEST_GUILESS_MAIN(TestRuntimeMqttVertical)
#include "test_runtime_mqtt_vertical.moc"
