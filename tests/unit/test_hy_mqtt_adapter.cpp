/// Huayan MQTT Adapter 边界、生命周期与编解码测试（Issue #1187 / #1188）。
///
/// 覆盖：
/// - hy_adapters 实际链接的是 **异步** Paho target（机械断言）；
/// - 无 Broker 时连接失败必须显式失败（不得静默成功）；
/// - 未连接时订阅/发布/写 Tag 必须被拒绝；
/// - 消息到达时把协议报文翻译成受控消息并投递到总线；
/// - 报文非法时产生明确的协议诊断，且 **不改变** 连接状态；
/// - connected 回调幂等：重复 connected 不重复自动订阅；
/// - stop 之后的迟到回调不得重新置 connected；
/// - Sparkplug B（spBv1.0/）明确返回“不支持的编码/协议”；
/// - 外部数值质量映射 0/1/2/64/192 与异常值。

#include <QtTest>

#include "adapters/mqtt/HyMqttPayloadCodec.h"
#include "adapters/mqtt/HyPahoMqttAdapter.h"
#include "messaging/bus/HyEmbeddedBus.h"
#include "messaging/ports/HyRuntimeContracts.h"

// CMake 生成：记录 hy_adapters 实际链接的 Paho target 名称。
#include "HyMqttLinkInfo.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

using Huayan::Adapters::Mqtt::HyMqttAdapterConfig;
using Huayan::Adapters::Mqtt::HyMqttTopicClass;
using Huayan::Adapters::Mqtt::HyPahoMqttAdapter;
using Huayan::Messaging::HyBusMessage;
using Huayan::Messaging::HyEmbeddedBus;
using Huayan::Messaging::HyRuntimeQuality;
using Huayan::Messaging::HyRuntimeSourceState;
using Huayan::Messaging::HyRuntimeSourceStatus;
using Huayan::Messaging::HyRuntimeTagSample;

namespace {

constexpr std::int64_t kGoodTimestamp = 1700000000000LL;

class RecordingListener final : public Huayan::Messaging::HyBusListener {
public:
    void onBusMessage(const HyBusMessage &message) override
    {
        messages.push_back(message);
    }

    std::vector<HyBusMessage> messages;
};

/// 指向一个几乎不可能存在服务的端口，用于稳定复现“无 Broker”。
HyMqttAdapterConfig unreachableConfig()
{
    HyMqttAdapterConfig config;
    config.brokerUri = "tcp://127.0.0.1:1";
    config.clientId = "huayan-test-unreachable";
    config.sourceName = "mqtt-test";
    config.connectTimeoutMs = 1500;
    config.automaticReconnect = false;
    config.subscriptions.clear();
    return config;
}

bool hasSourceState(const std::vector<HyBusMessage> &messages, HyRuntimeSourceState state)
{
    for (const HyBusMessage &message : messages) {
        HyRuntimeSourceStatus status;
        if (Huayan::Messaging::tryReadSourceStatus(message, &status) && status.state == state) {
            return true;
        }
    }
    return false;
}

int countSourceState(const std::vector<HyBusMessage> &messages,
                     const std::string &source,
                     HyRuntimeSourceState state)
{
    int count = 0;
    for (const HyBusMessage &message : messages) {
        HyRuntimeSourceStatus status;
        if (Huayan::Messaging::tryReadSourceStatus(message, &status)
            && status.source == source && status.state == state) {
            ++count;
        }
    }
    return count;
}

int countTagSamples(const std::vector<HyBusMessage> &messages)
{
    int count = 0;
    for (const HyBusMessage &message : messages) {
        HyRuntimeTagSample sample;
        if (Huayan::Messaging::tryReadTagSample(message, &sample)) {
            ++count;
        }
    }
    return count;
}

/// 汇总全部诊断文本，便于断言错误内容。
QString diagnosticText(const std::vector<HyBusMessage> &messages)
{
    QString text;
    for (const HyBusMessage &message : messages) {
        HyRuntimeSourceStatus status;
        if (Huayan::Messaging::tryReadSourceStatus(message, &status)) {
            text += QString::fromStdString(status.source + "|" + status.detail + "\n");
        }
    }
    return text;
}

} // namespace

class TestHyMqttAdapter : public QObject {
    Q_OBJECT

private slots:
    // ── Issue #1188 §1：Paho 链接目标 ─────────────────────────
    void adapterLinksAsyncPahoTarget();

    // ── 会话失败路径 ──────────────────────────────────────────
    void startFailsWithoutBroker();
    void startFailsOnEmptyBrokerUri();
    void subscribeRejectedWhileDisconnected();
    void publishRejectedWhileDisconnected();
    void writeTagRejectedWhileNotReady();
    void writeTagRejectsNonFiniteValue();

    // ── 报文投影与诊断 ────────────────────────────────────────
    void messageArrivedProducesControlledSample();
    void malformedPayloadProducesProtocolDiagnostic();
    void protocolErrorDoesNotChangeConnectionState();
    void connectionLostPublishesDisconnected();

    // ── Issue #1188 §4：连接回调幂等与生命周期 ────────────────
    void duplicateConnectedCallbacksSubscribeOnce();
    void lateCallbacksAfterStopAreIgnored();
    void startStopStartKeepsStateConsistent();

    // ── Issue #1188 P0-1：代际隔离与并发安全 ──────────────────
    void staleGenerationCallbackIsDropped();
    void concurrentStopWaitsForInflightCallback();
    void decodeSourceStatusForcesExternalAuthority();

    // ── Issue #1188 第二轮 Review：独立 CallbackContext / create 竞态 / 操作租约 ──
    void staleContextPointerCallbackIsDropped();
    void concurrentStopDuringCreateCancelsStart();
    void diagnosticCallbackStopDoesNotDeadlock();

    // ── Issue #1188 §6：Sparkplug B 明确不支持 ────────────────
    void sparkplugTopicIsRejectedAsUnsupportedEncoding();
    void topicClassificationIsExplicit();

    // ── Issue #1188 §5/§6：编解码严格失败关闭与质量映射 ───────
    void externalQualityCodeMapping();
    void externalQualityTextMapping();
    void decodeTagSampleRejectsMissingFields();
    void decodeTagSampleRejectsInvalidNumbers();
    void decodeTagSampleAcceptsSecondsTimestamp();
    void decodeTagSampleRejectsQualityConflict();
    void decodeSourceStatusStrictness();
    void encodeTagCommandFailsClosed();
};

// ══════════════════════════════════════════════════════════════
// §1 Paho 链接目标
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::adapterLinksAsyncPahoTarget()
{
    const QString target = QString::fromLatin1(HUAYAN_PAHO_LINK_TARGET);

    QVERIFY2(target.startsWith(QStringLiteral("paho-mqtt3a")),
             qPrintable(QStringLiteral("hy_adapters 必须链接异步 Paho target，实际为: ") + target));
    QVERIFY2(!target.contains(QStringLiteral("paho-mqtt3c")),
             "不得链接同步 Paho 客户端 paho-mqtt3c");
    QCOMPARE(HUAYAN_PAHO_LINK_IS_ASYNC, 1);

    // 运行期证据：构造并驱动 Adapter 会实际调用 MQTTAsync_* 符号；
    // 若链接了同步库，本用例在链接期即失败。
    HyEmbeddedBus bus;
    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    QVERIFY(!adapter.isConnected());
}

// ══════════════════════════════════════════════════════════════
// 会话失败路径
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::startFailsWithoutBroker()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    std::string error;
    const bool started = adapter.start(&error);

    QVERIFY2(!started, "无 Broker 时 start() 必须失败，不得静默成功");
    QVERIFY2(!error.empty(), "失败必须给出明确原因");
    QVERIFY(!adapter.isConnected());
    QVERIFY(!adapter.isReady());
    QVERIFY(!adapter.isRunning());
    QVERIFY2(hasSourceState(listener.messages, HyRuntimeSourceState::Error),
             "必须向受控总线发布 Error 状态");
}

void TestHyMqttAdapter::startFailsOnEmptyBrokerUri()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyMqttAdapterConfig config = unreachableConfig();
    config.brokerUri.clear();
    HyPahoMqttAdapter adapter(&bus, config);

    std::string error;
    QVERIFY(!adapter.start(&error));
    QVERIFY(!error.empty());
    QVERIFY(hasSourceState(listener.messages, HyRuntimeSourceState::Error));
}

void TestHyMqttAdapter::subscribeRejectedWhileDisconnected()
{
    HyEmbeddedBus bus;
    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    std::string error;
    QVERIFY(!adapter.subscribe("huayan/v1/tags/#", &error));
    QVERIFY(!error.empty());
}

void TestHyMqttAdapter::publishRejectedWhileDisconnected()
{
    HyEmbeddedBus bus;
    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    std::string error;
    QVERIFY(!adapter.publish("huayan/v1/tags/A/D/T", "{}", &error));
    QVERIFY(!error.empty());
}

void TestHyMqttAdapter::writeTagRejectedWhileNotReady()
{
    HyEmbeddedBus bus;
    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    std::string error;
    QVERIFY(!adapter.writeTag("Area/Device/Tag", 1.0, &error));
    QVERIFY(!error.empty());

    error.clear();
    QVERIFY(!adapter.observeTag("Area/Device/Tag", &error));
    QVERIFY(!error.empty());
}

void TestHyMqttAdapter::writeTagRejectsNonFiniteValue()
{
    HyEmbeddedBus bus;
    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    std::string error;
    QVERIFY(!adapter.writeTag("Area/Device/Tag",
                              std::numeric_limits<double>::quiet_NaN(), &error));
    QVERIFY(!error.empty());

    error.clear();
    QVERIFY(!adapter.writeTag("Area/Device/Tag",
                              std::numeric_limits<double>::infinity(), &error));
    QVERIFY(!error.empty());
}

// ══════════════════════════════════════════════════════════════
// 报文投影与诊断
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::messageArrivedProducesControlledSample()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    adapter.handleMessage(adapter.currentGeneration(), "huayan/v1/tags/Ventilation/Fans/F101",
                          R"({"value":1450.5,"quality":0,"timestampMs":1700000000000})");

    QCOMPARE(listener.messages.size(), std::size_t(1));

    HyRuntimeTagSample sample;
    QVERIFY(Huayan::Messaging::tryReadTagSample(listener.messages.front(), &sample));
    QCOMPARE(QString::fromStdString(sample.tagPath), QStringLiteral("Ventilation/Fans/F101"));
    QCOMPARE(sample.value, 1450.5);
    QCOMPARE(sample.timestampMs, kGoodTimestamp);
    QCOMPARE(QString::fromStdString(sample.source), QStringLiteral("mqtt-test"));
}

void TestHyMqttAdapter::malformedPayloadProducesProtocolDiagnostic()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    adapter.handleMessage(adapter.currentGeneration(), "huayan/v1/tags/Area/Device/Tag", "not-json");

    QVERIFY2(hasSourceState(listener.messages, HyRuntimeSourceState::Error),
             "非法报文必须产生明确的协议诊断");

    // 诊断必须落在独立的协议来源，而不是主会话来源。
    QCOMPARE(countSourceState(listener.messages, "mqtt-test", HyRuntimeSourceState::Error), 0);
    QCOMPARE(countSourceState(listener.messages, adapter.protocolDiagnosticSource(),
                              HyRuntimeSourceState::Error),
             1);
    QCOMPARE(countTagSamples(listener.messages), 0);
}

void TestHyMqttAdapter::protocolErrorDoesNotChangeConnectionState()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    adapter.handleConnected(adapter.currentGeneration());
    QVERIFY(adapter.isConnected());

    adapter.handleProtocolError(adapter.currentGeneration(), "解析失败");
    adapter.handleMessage(adapter.currentGeneration(), "huayan/v1/tags/Area/Device/Tag", "not-json");
    adapter.handleMessage(adapter.currentGeneration(), "spBv1.0/group/DDATA/edge/device", "\x08\x01");

    QVERIFY2(adapter.isConnected(), "协议错误不得改变主会话连接状态");
    QCOMPARE(countSourceState(listener.messages, "mqtt-test", HyRuntimeSourceState::Disconnected),
             0);
    QCOMPARE(countSourceState(listener.messages, "mqtt-test", HyRuntimeSourceState::Error), 0);
}

void TestHyMqttAdapter::connectionLostPublishesDisconnected()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    adapter.handleConnected(adapter.currentGeneration());
    QVERIFY(adapter.isConnected());

    adapter.handleConnectionLost(adapter.currentGeneration(), "broker closed");

    QVERIFY(!adapter.isConnected());
    QCOMPARE(countSourceState(listener.messages, "mqtt-test", HyRuntimeSourceState::Disconnected),
             1);
}

// ══════════════════════════════════════════════════════════════
// §4 连接回调幂等与生命周期
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::duplicateConnectedCallbacksSubscribeOnce()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyMqttAdapterConfig config = unreachableConfig();
    config.subscriptions = {"huayan/v1/tags/#"};
    HyPahoMqttAdapter adapter(&bus, config);

    // 模拟 connectOptions.onSuccess 与 MQTTAsync_setConnected 同时触发。
    adapter.handleConnected(adapter.currentGeneration());
    adapter.handleConnected(adapter.currentGeneration());
    adapter.handleConnected(adapter.currentGeneration());

    QVERIFY(adapter.isConnected());
    QCOMPARE(adapter.autoSubscribeRunCount(), std::size_t(1));
    QCOMPARE(countSourceState(listener.messages, "mqtt-test", HyRuntimeSourceState::Connected), 1);

    // 掉线后重新连接：允许再次自动订阅（false→true 转换）。
    adapter.handleConnectionLost(adapter.currentGeneration(), "broker closed");
    adapter.handleConnected(adapter.currentGeneration());
    adapter.handleConnected(adapter.currentGeneration());
    QCOMPARE(adapter.autoSubscribeRunCount(), std::size_t(2));
    QCOMPARE(countSourceState(listener.messages, "mqtt-test", HyRuntimeSourceState::Connected), 2);
}

void TestHyMqttAdapter::lateCallbacksAfterStopAreIgnored()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    adapter.handleConnected(adapter.currentGeneration());
    QVERIFY(adapter.isConnected());

    adapter.stop();
    QVERIFY(!adapter.isConnected());
    QVERIFY(!adapter.isRunning());

    const std::size_t subscribeRuns = adapter.autoSubscribeRunCount();
    const std::size_t messageCount = listener.messages.size();

    // stop 之后的迟到回调一律被丢弃。
    adapter.handleConnected(adapter.currentGeneration());
    adapter.handleConnected(adapter.currentGeneration());
    adapter.handleConnectionLost(adapter.currentGeneration(), "late");
    adapter.handleConnectFailed(adapter.currentGeneration(), "late failure");
    adapter.handleMessage(adapter.currentGeneration(), "huayan/v1/tags/Area/Device/Tag",
                          R"({"value":1.0,"quality":0,"timestampMs":1700000000000})");

    QVERIFY2(!adapter.isConnected(), "stop 后的迟到回调不得重新置 connected");
    QCOMPARE(adapter.autoSubscribeRunCount(), subscribeRuns);
    QCOMPARE(listener.messages.size(), messageCount);

    // 重复 stop 必须幂等。
    adapter.stop();
    QVERIFY(!adapter.isConnected());
    QCOMPARE(listener.messages.size(), messageCount);
}

void TestHyMqttAdapter::startStopStartKeepsStateConsistent()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    std::string error;
    QVERIFY(!adapter.start(&error)); // 无 Broker：明确失败
    QVERIFY(!adapter.isRunning());

    adapter.stop();
    QVERIFY(!adapter.isConnected());

    // 失败后允许再次 start，仍然失败且状态一致。
    error.clear();
    QVERIFY(!adapter.start(&error));
    QVERIFY(!error.empty());
    QVERIFY(!adapter.isConnected());
    QVERIFY(!adapter.isRunning());
}

// ══════════════════════════════════════════════════════════════
// §6 Sparkplug B 明确不支持
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::sparkplugTopicIsRejectedAsUnsupportedEncoding()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    // 即使载荷“看起来像” JSON，也不得按 JSON 解析。
    adapter.handleMessage(adapter.currentGeneration(), "spBv1.0/Plant/DDATA/Edge/Device",
                          R"({"value":1.0,"quality":0,"timestampMs":1700000000000})");

    QCOMPARE(countTagSamples(listener.messages), 0);
    const QString text = diagnosticText(listener.messages);
    QVERIFY2(text.contains(QStringLiteral("不支持的编码/协议")),
             qPrintable(QStringLiteral("必须给出不支持的编码/协议诊断，实际: ") + text));
    QVERIFY(text.contains(QStringLiteral("Sparkplug B")));

    // 直接调用编解码器同样必须失败。
    HyRuntimeTagSample sample;
    std::string error;
    QVERIFY(!Huayan::Adapters::Mqtt::decodeTagSample(
        "spBv1.0/Plant/DDATA/Edge/Device",
        R"({"value":1.0,"quality":0,"timestampMs":1700000000000})",
        "mqtt-test", &sample, &error));
    QVERIFY(QString::fromStdString(error).contains(QStringLiteral("不支持的编码/协议")));
}

void TestHyMqttAdapter::topicClassificationIsExplicit()
{
    using Huayan::Adapters::Mqtt::classifyTopic;

    QCOMPARE(static_cast<int>(classifyTopic("huayan/v1/tags/A/D/T")),
             static_cast<int>(HyMqttTopicClass::TagData));
    QCOMPARE(static_cast<int>(classifyTopic("_sys/health/adapter")),
             static_cast<int>(HyMqttTopicClass::SourceStatus));
    QCOMPARE(static_cast<int>(classifyTopic("spBv1.0/g/NDATA/e")),
             static_cast<int>(HyMqttTopicClass::UnsupportedEncoding));
    QCOMPARE(static_cast<int>(classifyTopic("something/else")),
             static_cast<int>(HyMqttTopicClass::Unknown));
}

// ══════════════════════════════════════════════════════════════
// §5/§6 编解码严格失败关闭与质量映射
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::externalQualityCodeMapping()
{
    using Huayan::Adapters::Mqtt::mapExternalQualityCode;

    struct Case {
        std::int64_t code;
        HyRuntimeQuality expected;
    };
    const Case accepted[] = {
        {0, HyRuntimeQuality::Good},
        {1, HyRuntimeQuality::Bad},
        {2, HyRuntimeQuality::Uncertain},
        {64, HyRuntimeQuality::Uncertain},
        {192, HyRuntimeQuality::Good},
    };

    for (const Case &entry : accepted) {
        HyRuntimeQuality quality = HyRuntimeQuality::Bad;
        std::string error;
        QVERIFY2(mapExternalQualityCode(entry.code, &quality, &error), error.c_str());
        QCOMPARE(static_cast<int>(quality), static_cast<int>(entry.expected));
    }

    for (std::int64_t code : {std::int64_t(-1), std::int64_t(3), std::int64_t(63),
                              std::int64_t(65), std::int64_t(191), std::int64_t(193),
                              std::int64_t(255), std::int64_t(1000000)}) {
        HyRuntimeQuality quality = HyRuntimeQuality::Good;
        std::string error;
        QVERIFY2(!mapExternalQualityCode(code, &quality, &error),
                 "受控映射表之外的质量码必须拒绝，不得猜测");
        QVERIFY(!error.empty());
    }
}

void TestHyMqttAdapter::externalQualityTextMapping()
{
    using Huayan::Adapters::Mqtt::mapExternalQualityText;

    HyRuntimeQuality quality = HyRuntimeQuality::Bad;
    std::string error;

    QVERIFY(mapExternalQualityText("Good", &quality, &error));
    QCOMPARE(static_cast<int>(quality), static_cast<int>(HyRuntimeQuality::Good));
    QVERIFY(mapExternalQualityText("bad", &quality, &error));
    QCOMPARE(static_cast<int>(quality), static_cast<int>(HyRuntimeQuality::Bad));
    QVERIFY(mapExternalQualityText("UNCERTAIN", &quality, &error));
    QCOMPARE(static_cast<int>(quality), static_cast<int>(HyRuntimeQuality::Uncertain));

    for (const char *text : {"", "ok", "GOOD_ENOUGH", "0"}) {
        error.clear();
        QVERIFY2(!mapExternalQualityText(text, &quality, &error), text);
        QVERIFY(!error.empty());
    }
}

void TestHyMqttAdapter::decodeTagSampleRejectsMissingFields()
{
    using Huayan::Adapters::Mqtt::decodeTagSample;

    const char *topic = "huayan/v1/tags/Area/Device/Tag";
    HyRuntimeTagSample sample;
    std::string error;

    // 缺 value
    QVERIFY(!decodeTagSample(topic, R"({"quality":0,"timestampMs":1700000000000})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // 缺 quality —— 不得默认成 Good
    error.clear();
    QVERIFY(!decodeTagSample(topic, R"({"value":1.0,"timestampMs":1700000000000})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // 缺 timestamp —— 不得默认成“当前时间”
    error.clear();
    QVERIFY(!decodeTagSample(topic, R"({"value":1.0,"quality":0})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // 缺会话来源
    error.clear();
    QVERIFY(!decodeTagSample(topic, R"({"value":1.0,"quality":0,"timestampMs":1700000000000})",
                             "", &sample, &error));
    QVERIFY(!error.empty());

    // 非 JSON / 非对象
    error.clear();
    QVERIFY(!decodeTagSample(topic, "not-json", "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());
    error.clear();
    QVERIFY(!decodeTagSample(topic, "[1,2,3]", "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // 完整报文必须成功。
    error.clear();
    QVERIFY2(decodeTagSample(topic, R"({"value":1.0,"quality":0,"timestampMs":1700000000000})",
                             "mqtt-test", &sample, &error),
             error.c_str());
    QCOMPARE(sample.value, 1.0);
    QCOMPARE(QString::fromStdString(sample.source), QStringLiteral("mqtt-test"));
}

void TestHyMqttAdapter::decodeTagSampleRejectsInvalidNumbers()
{
    using Huayan::Adapters::Mqtt::decodeTagSample;

    const char *topic = "huayan/v1/tags/Area/Device/Tag";
    HyRuntimeTagSample sample;
    std::string error;

    // value 类型错误
    QVERIFY(!decodeTagSample(topic, R"({"value":"1.0","quality":0,"timestampMs":1700000000000})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // quality 含小数
    error.clear();
    QVERIFY(!decodeTagSample(topic, R"({"value":1.0,"quality":0.5,"timestampMs":1700000000000})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // timestamp 超出 int64
    error.clear();
    QVERIFY(!decodeTagSample(topic, R"({"value":1.0,"quality":0,"timestampMs":1e300})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // timestamp 明显无效
    error.clear();
    QVERIFY(!decodeTagSample(topic, R"({"value":1.0,"quality":0,"timestampMs":-5})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // 质量码不在受控映射表
    error.clear();
    QVERIFY(!decodeTagSample(topic, R"({"value":1.0,"quality":7,"timestampMs":1700000000000})",
                             "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // 布尔值按既有线上契约映射为 1/0
    error.clear();
    QVERIFY2(decodeTagSample(topic, R"({"value":true,"quality":0,"timestampMs":1700000000000})",
                             "mqtt-test", &sample, &error),
             error.c_str());
    QCOMPARE(sample.value, 1.0);
}

void TestHyMqttAdapter::decodeTagSampleAcceptsSecondsTimestamp()
{
    using Huayan::Adapters::Mqtt::decodeTagSample;

    const char *topic = "huayan/v1/tags/Area/Device/Tag";
    HyRuntimeTagSample sample;
    std::string error;

    QVERIFY2(decodeTagSample(topic, R"({"v":2.5,"q":192,"ts":1700000000})",
                             "mqtt-test", &sample, &error),
             error.c_str());
    QCOMPARE(sample.timestampMs, kGoodTimestamp);
    QCOMPARE(sample.value, 2.5);
    QCOMPARE(static_cast<int>(sample.quality), static_cast<int>(HyRuntimeQuality::Good));
}

void TestHyMqttAdapter::decodeTagSampleRejectsQualityConflict()
{
    using Huayan::Adapters::Mqtt::decodeTagSample;

    const char *topic = "huayan/v1/tags/Area/Device/Tag";
    HyRuntimeTagSample sample;
    std::string error;

    QVERIFY(!decodeTagSample(
        topic,
        R"({"value":1.0,"quality":0,"qualityText":"Bad","timestampMs":1700000000000})",
        "mqtt-test", &sample, &error));
    QVERIFY(!error.empty());

    // 一致时通过。
    error.clear();
    QVERIFY2(decodeTagSample(
                 topic,
                 R"({"value":1.0,"quality":0,"qualityText":"Good","timestampMs":1700000000000})",
                 "mqtt-test", &sample, &error),
             error.c_str());

    // 只给文本也可以。
    error.clear();
    QVERIFY2(decodeTagSample(
                 topic,
                 R"({"value":1.0,"quality":"Uncertain","timestampMs":1700000000000})",
                 "mqtt-test", &sample, &error),
             error.c_str());
    QCOMPARE(static_cast<int>(sample.quality), static_cast<int>(HyRuntimeQuality::Uncertain));
}

void TestHyMqttAdapter::decodeSourceStatusStrictness()
{
    using Huayan::Adapters::Mqtt::decodeSourceStatus;

    HyRuntimeSourceStatus status;
    std::string error;

    // 主题命名空间错误
    QVERIFY(!decodeSourceStatus("huayan/v1/tags/A/D/T", R"({"name":"x","status":"ok"})",
                                &status, &error));
    QVERIFY(!error.empty());

    // 缺 name
    error.clear();
    QVERIFY(!decodeSourceStatus("_sys/health/x", R"({"status":"ok"})", &status, &error));
    QVERIFY(!error.empty());

    // 缺 status —— 不得默认成 Error 掩盖格式错误
    error.clear();
    QVERIFY(!decodeSourceStatus("_sys/health/x", R"({"name":"x"})", &status, &error));
    QVERIFY(!error.empty());

    // 非法 status 文本
    error.clear();
    QVERIFY(!decodeSourceStatus("_sys/health/x", R"({"name":"x","status":"weird"})",
                                &status, &error));
    QVERIFY(!error.empty());

    // 非法时间戳
    error.clear();
    QVERIFY(!decodeSourceStatus("_sys/health/x",
                                R"({"name":"x","status":"ok","timestampMs":-1})",
                                &status, &error));
    QVERIFY(!error.empty());

    // 合法报文
    error.clear();
    QVERIFY2(decodeSourceStatus("_sys/health/x",
                                R"({"name":"modbus-line1","status":"error","detail":"timeout"})",
                                &status, &error),
             error.c_str());
    QCOMPARE(QString::fromStdString(status.source), QStringLiteral("modbus-line1"));
    QCOMPARE(QString::fromStdString(status.kind), QStringLiteral("modbus"));
    QCOMPARE(static_cast<int>(status.state), static_cast<int>(HyRuntimeSourceState::Error));
    QCOMPARE(QString::fromStdString(status.detail), QStringLiteral("timeout"));
}

void TestHyMqttAdapter::encodeTagCommandFailsClosed()
{
    using Huayan::Adapters::Mqtt::encodeTagCommand;

    QVERIFY(!encodeTagCommand(1.0, kGoodTimestamp).empty());
    QVERIFY(encodeTagCommand(std::numeric_limits<double>::quiet_NaN(), kGoodTimestamp).empty());
    QVERIFY(encodeTagCommand(std::numeric_limits<double>::infinity(), kGoodTimestamp).empty());
    QVERIFY(encodeTagCommand(1.0, -1).empty());
}

// ══════════════════════════════════════════════════════════════
// Issue #1188 P0-1：代际隔离与并发安全
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::staleGenerationCallbackIsDropped()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    // 第一代会话：直接驱动协议入口（模拟连接成功）。
    adapter.handleConnected(adapter.currentGeneration());
    QVERIFY(adapter.isConnected());
    const std::uint64_t firstGen = adapter.currentGeneration();

    // 停止第一代：关闭该代回调接纳。
    adapter.stop();
    QVERIFY(!adapter.isConnected());

    // 第二次 start（无 Broker 会失败，但会打开新的 generation）。
    std::string error;
    QVERIFY(!adapter.start(&error));
    const std::uint64_t secondGen = adapter.currentGeneration();
    QVERIFY2(secondGen > firstGen, "每次 start 必须递增 generation");

    // 旧代回调在第二代期间到达：必须被丢弃，不能改变连接状态或发布消息。
    const std::size_t before = listener.messages.size();
    adapter.handleConnected(firstGen);                          // 旧代 connected
    adapter.handleConnectionLost(firstGen, "stale lost");       // 旧代 lost
    adapter.handleConnectFailed(firstGen, "stale failure");     // 旧代 failure
    adapter.handleMessage(firstGen, "huayan/v1/tags/Area/Device/Tag",
                          R"({"value":1.0,"quality":0,"timestampMs":1700000000000})");

    QVERIFY2(!adapter.isConnected(), "旧代 connected 不得改变新一代连接状态");
    QCOMPARE(adapter.autoSubscribeRunCount(), std::size_t(0));
    QCOMPARE(listener.messages.size(), before);
}

void TestHyMqttAdapter::concurrentStopWaitsForInflightCallback()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    adapter.handleConnected(adapter.currentGeneration());
    QVERIFY(adapter.isConnected());

    // 确定性并发测试：让回调通过接纳闸门后暂停（onCallbackEntered 钩子），
    // 另一线程执行 stop，验证 stop 必须等待已进入回调退出后才销毁句柄。
    std::mutex latchMutex;
    std::condition_variable latchCv;
    bool callbackPaused = false;
    bool callbackResumed = false;

    adapter.onCallbackEntered = [&] {
        std::unique_lock<std::mutex> lock(latchMutex);
        callbackPaused = true;
        latchCv.notify_all();
        latchCv.wait(lock, [&] { return callbackResumed; });
    };

    const std::uint64_t gen = adapter.currentGeneration();
    std::thread callbackThread([&] {
        adapter.handleConnectionLost(gen, "simulated-lost");
    });

    // 主线程等待回调已通过接纳（in-flight == 1）。
    {
        std::unique_lock<std::mutex> lock(latchMutex);
        latchCv.wait(lock, [&] { return callbackPaused; });
    }
    QCOMPARE(adapter.inflightCallbackCount(), std::uint64_t(1));

    std::atomic<bool> stopFinished{false};
    std::thread stopThread([&] {
        adapter.stop();
        stopFinished.store(true);
    });

    // 回调仍暂停：stop 必须阻塞等待 in-flight 归零。
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    QVERIFY2(!stopFinished.load(), "stop 必须等待已进入回调退出后才返回");

    // 释放回调：处理后回调退出，stop 才能继续完成销毁。
    {
        std::lock_guard<std::mutex> lock(latchMutex);
        callbackResumed = true;
    }
    latchCv.notify_all();

    callbackThread.join();
    stopThread.join();

    QVERIFY(!adapter.isConnected());
    QCOMPARE(adapter.inflightCallbackCount(), std::uint64_t(0));
}

void TestHyMqttAdapter::decodeSourceStatusForcesExternalAuthority()
{
    using Huayan::Adapters::Mqtt::decodeSourceStatus;
    using Huayan::Messaging::HyRuntimeSourceAuthority;

    HyRuntimeSourceStatus status;
    std::string error;

    // 即使 `_sys/*` 报文 name 与主源同名、status=connected，权威也固定
    // ExternalSource——不因 name 获得 Session 权威（Issue #1188 P0-2）。
    QVERIFY2(decodeSourceStatus("_sys/health/x",
                                R"({"name":"mqtt-broker","status":"connected"})",
                                &status, &error),
             error.c_str());
    QCOMPARE(QString::fromStdString(status.source), QStringLiteral("mqtt-broker"));
    QCOMPARE(QString::fromStdString(status.kind), QStringLiteral("mqtt"));
    QCOMPARE(static_cast<int>(status.state),
             static_cast<int>(HyRuntimeSourceState::Connected));
    QCOMPARE(static_cast<int>(status.authority),
             static_cast<int>(HyRuntimeSourceAuthority::ExternalSource));
    QVERIFY2(Huayan::Messaging::validateSourceStatus(status, &error), error.c_str());

    // Disconnected 报文同样固定 ExternalSource。
    error.clear();
    QVERIFY(decodeSourceStatus("_sys/health/x",
                               R"({"name":"mqtt-broker","status":"disconnected"})",
                               &status, &error));
    QCOMPARE(static_cast<int>(status.authority),
             static_cast<int>(HyRuntimeSourceAuthority::ExternalSource));
}

// ══════════════════════════════════════════════════════════════
// Issue #1188 第二轮 Review：独立 CallbackContext / create 竞态 / 操作租约
// ══════════════════════════════════════════════════════════════

void TestHyMqttAdapter::staleContextPointerCallbackIsDropped()
{
    using Huayan::Adapters::Mqtt::CallbackContext;

    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    // 第一次 start：无 Broker 失败，但会创建独立的 gen1 CallbackContext。
    std::string error;
    QVERIFY(!adapter.start(&error));
    const CallbackContext* ctx1 = adapter.currentContext();
    QVERIFY2(ctx1 != nullptr, "每次 start 必须创建独立 CallbackContext");
    const std::uint64_t gen1 = ctx1->generation;

    // 第二次 start：打开新的 gen2（不可变 context，不覆盖 ctx1）。
    // 注：start 失败后 failStart 会再递增一次代，因此“当前代”大于
    // ctx2->generation；ctx2->generation 才是第二次 start 实际建立的代。
    error.clear();
    QVERIFY(!adapter.start(&error));
    const CallbackContext* ctx2 = adapter.currentContext();
    QVERIFY2(ctx2 != nullptr && ctx2 != ctx1, "第二代必须使用独立 CallbackContext");
    const std::uint64_t gen2 = ctx2->generation;
    QVERIFY2(gen2 > gen1, "每次 start 必须递增 generation");
    QVERIFY2(adapter.currentGeneration() > gen2, "start 失败后 failStart 关闭当前代");

    // 通过第一代 context 走**真实回调包装入口**（不是直接传 firstGen 整数）：
    // 旧句柄迟到回调即使拿到 ctx1，也携带 gen1，必须被丢弃。
    const std::size_t before = listener.messages.size();
    HyPahoMqttAdapter::dispatchConnected(const_cast<CallbackContext*>(ctx1), nullptr);
    HyPahoMqttAdapter::dispatchConnectionLost(
        const_cast<CallbackContext*>(ctx1), const_cast<char*>("stale"));

    QVERIFY2(!adapter.isConnected(), "旧 CallbackContext 回调不得改变连接状态");
    QCOMPARE(adapter.autoSubscribeRunCount(), std::size_t(0));
    QCOMPARE(listener.messages.size(), before);
}

void TestHyMqttAdapter::concurrentStopDuringCreateCancelsStart()
{
    HyEmbeddedBus bus;
    RecordingListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());

    // 确定性并发：start 已占用 generation 并进入 Starting，但停在 create 之前。
    std::mutex latchMutex;
    std::condition_variable latchCv;
    bool entered = false;
    bool release = false;

    adapter.onCreateEntered = [&] {
        {
            std::lock_guard<std::mutex> lock(latchMutex);
            entered = true;
        }
        latchCv.notify_all();
        std::unique_lock<std::mutex> lock(latchMutex);
        latchCv.wait(lock, [&] { return release; });
    };

    std::string error;
    bool started = true;
    std::thread startThread([&] {
        started = adapter.start(&error);
    });

    // 主线程等待 start 停在 create 前（已占用代、Starting）。
    {
        std::unique_lock<std::mutex> lock(latchMutex);
        latchCv.wait(lock, [&] { return entered; });
    }
    QCOMPARE(adapter.lifecycle(), HyPahoMqttAdapter::Lifecycle::Starting);

    // 并发 stop：取消本次 start generation，返回。
    adapter.stop();
    QCOMPARE(adapter.lifecycle(), HyPahoMqttAdapter::Lifecycle::Stopped);

    // 释放 create：start 的 create 返回后锁内核对发现被取消，
    // 必须销毁新建句柄、不注册回调、不 connect、start 明确失败。
    {
        std::lock_guard<std::mutex> lock(latchMutex);
        release = true;
    }
    latchCv.notify_all();

    startThread.join();

    QVERIFY2(!started, "被 stop 取消的 start 必须失败");
    QVERIFY(!error.empty());
    QCOMPARE(adapter.lifecycle(), HyPahoMqttAdapter::Lifecycle::Stopped);
    QVERIFY(!adapter.isConnected());
    QCOMPARE(adapter.inflightCallbackCount(), std::uint64_t(0));
    QCOMPARE(adapter.inflightOperationCount(), std::uint64_t(0));
}

void TestHyMqttAdapter::diagnosticCallbackStopDoesNotDeadlock()
{
    HyEmbeddedBus bus;

    // listener 收到诊断（协议诊断发布）时触发 stop。
    //
    // 语义说明：stop() 的正确行为是“等待已进入回调退出后销毁句柄”，因此
    // 在 **Adapter 回调线程内同步**调 stop 会自等待（固有语义，不是锁问题）。
    // P1 要验证的是：诊断发布**不持会话锁**，listener 能正常进入并启动 stop；
    // 这里让 listener 在收到诊断时**另起线程**执行 stop，验证：
    //   1. 诊断发布路径不持锁（否则 stop 线程无法获得 m_sessionMutex）；
    //   2. stop 正确等待回调 in-flight 归零，不访问已销毁句柄，不死锁。
    struct StopOnDiagnosticListener final : public Huayan::Messaging::HyBusListener {
        HyPahoMqttAdapter* adapter = nullptr;
        std::atomic<bool> stopStarted{false};
        std::thread stopThread;

        ~StopOnDiagnosticListener() override
        {
            if (stopThread.joinable()) {
                stopThread.join();
            }
        }

        void onBusMessage(const Huayan::Messaging::HyBusMessage&) override
        {
            if (adapter != nullptr && !stopStarted.exchange(true)) {
                stopThread = std::thread([this] { adapter->stop(); });
            }
        }
    };
    StopOnDiagnosticListener listener;
    bus.addListener(&listener);

    HyPahoMqttAdapter adapter(&bus, unreachableConfig());
    listener.adapter = &adapter;

    // 触发协议诊断（publishDiagnostic → listener 起 stop 线程）。
    adapter.handleProtocolError(adapter.currentGeneration(), "boom");

    // handleProtocolError 返回后回调已结束；stop 线程应已拿到锁并完成销毁。
    if (listener.stopThread.joinable()) {
        listener.stopThread.join();
    }
    QVERIFY2(listener.stopStarted.load(), "listener 必须收到诊断并触发 stop");
    QVERIFY(!adapter.isConnected());
    QCOMPARE(adapter.lifecycle(), HyPahoMqttAdapter::Lifecycle::Stopped);
    QCOMPARE(adapter.inflightCallbackCount(), std::uint64_t(0));
}

QTEST_GUILESS_MAIN(TestHyMqttAdapter)
#include "test_hy_mqtt_adapter.moc"
