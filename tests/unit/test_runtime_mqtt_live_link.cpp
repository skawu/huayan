#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QObject>
#include <QProcess>
#include <QStandardPaths>
#include <QTest>
#include <QTextStream>
#include <QTemporaryDir>

#include <functional>
#include <memory>

#include "core/services/impl/alarmservice.h"
#include "core/services/impl/historyservice.h"
#include "core/services/mocktagservice.h"
#include "core/services/runtimedatabridge.h"
#include "dashboard/MqttDataBridge.h"
#include "huayan/runtime/messaging/IRuntimeMessagingPort.h"
#include "mqtt-bridge/HyMqttRuntimeAdapter.h"

/// @brief TD-08 / #2715（D10=a）：**真实 broker 链路**回归（非必测标签 `mqtt-live`）。
///
/// 与 `test_runtime_sample_authority`（确定性、无 broker）互补，本用例走**真实 wire**：
///   外部发布者（`mosquitto_pub` 子进程）
///     → 真实适配器边界（`HyMqttRuntimeAdapter`，paho，订阅 `huayan/v1/tags/#`）
///     → `MqttDataBridge`（投影）
///     → `RuntimeDataBridge::applySample`（显式质量映射；与生产组合根同一接线）
///     → `ITagService`（唯一权威）
///     → `AlarmService` + `HistoryService`
///
/// 前置环境（**显式失败，绝不静默跳过**；见 #2719 D6=a 口径）：
///   ① broker 可达 `tcp://localhost:1883`（本机 mosquitto 2.1.2，服务 Running）；
///   ② `mosquitto_pub` 在 PATH 上（注入真实外部样本）；
///   ③ 本目标以 `HUAYAN_MQTT_ADAPTER=1` 构建（链接 paho）。
/// 任一缺失 ⇒ **FAIL**；该用例标签为 `smoke`（**非必测**：不在任何 Scope 的必测标签集内，
/// 且 `build.cmd verify` 只运行 unit/contract/integration/boundary ⇒ 本用例不被 verify 连带执行）。
/// 显式运行：`ctest --test-dir <build> -L smoke`。
///
/// ⚠️ **线的质量编码（三层，勿混）** —— 本用例把三者显式钉住，防止未来漂移：
///   ① **wire 数字**（`"q"`）：适配器 `normalizeQuality()` 采用 **legacy 反向标度** ——
///      `>=192` → Bad、`64..191` → Uncertain、`<64` → Good（`"qt"/"qualityText"` 文本会整体覆盖数字）；
///   ② **适配器投影域**（`IRuntimeMessagingPort::TagQuality`）：0=Good、1=Bad、2=Uncertain；
///   ③ **canonical 域**（`TagQuality`）：0=Good、1=Stale、2=Bad、3=Unknown、4=Disconnected，
///      由 `RuntimeDataBridge::applySample` 经 `mapAdapterQuality()` 显式映射。
///  ⇒ 本用例对外只发布 ① 的 wire 编码（Bad 用 `192` 或 `"qt":"Bad"`）。
class TestRuntimeMqttLiveLink : public QObject
{
    Q_OBJECT

private:
    static constexpr const char *kBrokerUrl = "tcp://localhost:1883";
    static constexpr const char *kTagTopic = "huayan/v1/tags/temperature";
    static constexpr const char *kTagPath = "temperature";

    MockTagService *m_tags = nullptr;
    RuntimeDataBridge *m_authority = nullptr;
    AlarmService *m_alarms = nullptr;
    HistoryService *m_history = nullptr;
    QString m_pubPath;
    QTemporaryDir m_projectDir;

    static bool waitFor(const std::function<bool()> &predicate, int timeoutMs)
    {
        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < timeoutMs) {
            if (predicate()) {
                return true;
            }
            QTest::qWait(25);
        }
        return predicate();
    }

    /// 通过**外部**发布者注入真实样本（真实 wire，非测试内直调）。
    bool publishExternal(const QString &topic, const QString &payload)
    {
        QProcess pub;
        pub.start(m_pubPath,
                  {QStringLiteral("-h"), QStringLiteral("localhost"),
                   QStringLiteral("-p"), QStringLiteral("1883"),
                   QStringLiteral("-t"), topic, QStringLiteral("-m"), payload});
        if (!pub.waitForStarted(5000)) {
            return false;
        }
        if (!pub.waitForFinished(15000)) {
            pub.kill();
            return false;
        }
        return pub.exitCode() == 0;
    }

    /// 与生产组合根等价的接线：桥接投影 → applySample（四要素同源）。
    void wireBridgeToAuthority(huayan::dashboard::MqttDataBridge &bridge)
    {
        bridge.setMockMode(false);
        QObject::connect(&bridge, &huayan::dashboard::MqttDataBridge::tagUpdated, this,
                         [this](const QString &tagPath, double value, int quality,
                                qint64 timestamp) {
                             m_authority->applySample(tagPath, QVariant(value), quality, timestamp,
                                                      QStringLiteral("mqtt"));
                         });
    }

private slots:
    void initTestCase()
    {
#if !HUAYAN_MQTT_ADAPTER
        QFAIL("live-link regression requires HUAYAN_MQTT_ADAPTER=1 "
              "(configure with HUAYAN_BUILD_MQTT=ON)");
#else
        m_pubPath = QStandardPaths::findExecutable(QStringLiteral("mosquitto_pub"));
        if (m_pubPath.isEmpty()) {
            QFAIL("mosquitto_pub not found on PATH — install mosquitto (2.1.2) and prepend "
                  "C:/Program Files/mosquitto to PATH. This regression must not be skipped "
                  "silently (#2719 D6=a).");
        }
#endif
    }

    void init()
    {
        QVERIFY2(m_projectDir.isValid(),
                 "history regression needs a valid temporary project directory");
        // 四个消费者共享同一 ITagService —— “唯一权威”的机械含义。
        // Real-wire verification must not be overwritten by one-second
        // simulated tag values from the mock service's default demo mode.
        m_tags = new MockTagService(this, false);
        m_authority = new RuntimeDataBridge(m_tags, this);
        m_alarms = new AlarmService(m_tags, this);
        m_history = new HistoryService(m_tags, this);
    }

    void cleanup()
    {
        delete m_history;
        delete m_alarms;
        delete m_authority;
        delete m_tags;
        m_history = nullptr;
        m_alarms = nullptr;
        m_authority = nullptr;
        m_tags = nullptr;
    }

    /// 正向：真实 broker 上由**外部发布者**注入的样本，四要素身份同源穿越到全部消费者。
    void liveSampleDrivesWholeChainWithIdentity()
    {
        AlarmRule rule;
        rule.id = QStringLiteral("r-live-temperature-max");
        rule.tagName = QString::fromLatin1(kTagPath);
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 900.0;
        rule.enabled = true;
        m_alarms->addAlarmRule(rule);

        m_history->setProjectDir(m_projectDir.path());
        TrendConfig cfg;
        cfg.id = QStringLiteral("trend-live-temperature");
        cfg.tagName = QString::fromLatin1(kTagPath);
        cfg.sampleIntervalMs = 0;
        cfg.maxSamples = 100;
        cfg.enabled = true;
        m_history->addTrendConfig(cfg);

        auto adapter = std::make_shared<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        huayan::dashboard::MqttDataBridge bridge(adapter);
        wireBridgeToAuthority(bridge);
        // Real-broker test explicitly selects its documented test endpoint;
        // production no longer supplies a hidden localhost default.
        bridge.setBrokerUrl(QString::fromLatin1(kBrokerUrl));
        bridge.connectToBroker();
        QVERIFY2(waitFor([&bridge] { return bridge.isConnected(); }, 15000),
                 "a real broker session must be established (tcp://localhost:1883)");

        const qint64 sampleTs = 1700000002000LL;
        const double sampleValue = 999.0;
        QVERIFY2(publishExternal(QString::fromLatin1(kTagTopic),
                                 QStringLiteral("{\"v\":999.0,\"q\":0,\"ts\":1700000002000}")),
                 "external publisher (mosquitto_pub) must inject the real sample");

        QVERIFY2(waitFor([this, sampleValue] {
                     return m_authority->getTagValue(QString::fromLatin1(kTagPath)).toDouble()
                            == sampleValue;
                 }, 15000),
                 "the externally published sample must reach the authoritative tag state");

        // ① 权威 tag 状态：四要素身份保真
        const QVariantMap info = m_authority->getTagInfo(QString::fromLatin1(kTagPath));
        QCOMPARE(info.value(QStringLiteral("value")).toDouble(), sampleValue);
        QCOMPARE(info.value(QStringLiteral("quality")).toString(), QStringLiteral("good"));
        QCOMPARE(info.value(QStringLiteral("source")).toString(), QStringLiteral("mqtt"));
        QCOMPARE(info.value(QStringLiteral("lastUpdate")).toDateTime().toMSecsSinceEpoch(),
                 sampleTs);

        // ② 绑定/UI 投影源读到的就是权威值
        QCOMPARE(m_authority->getTagValue(QString::fromLatin1(kTagPath)).toDouble(), sampleValue);

        // ③ 告警：同一权威驱动，触发值即样本值
        bool alarmFired = false;
        for (const AlarmEvent &event : m_alarms->activeAlarms()) {
            if (event.tagName == QString::fromLatin1(kTagPath)) {
                QCOMPARE(event.tagValue, sampleValue);
                alarmFired = true;
            }
        }
        QVERIFY2(alarmFired, "alarm service must evaluate the same authoritative live sample");

        // ④ 历史：同一样本必须落到历史文件
        m_history->sampleTick();
        m_history->flushToDisk();
        const QString historyPath =
            m_projectDir.filePath(QStringLiteral(".hy/history/temperature.jsonl"));
        QFile historyFile(historyPath);
        QVERIFY2(historyFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 "history file must exist after flush");
        QTextStream stream(&historyFile);
        stream.setEncoding(QStringConverter::Utf8);
        const QString persisted = stream.readAll();
        QVERIFY2(persisted.contains(QStringLiteral("999")),
                 "history ingest must persist the same authoritative live sample value");
    }

    /// 负向：真实链路上的 Bad 质量断言不得被提升为 Good，也不得丢值，
    /// 并**钉住 wire 质量编码**（legacy 反向标度）与文本覆盖路径。
    void liveBadQualityIsNotPromotedToGood()
    {
        auto adapter = std::make_shared<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        huayan::dashboard::MqttDataBridge bridge(adapter);
        wireBridgeToAuthority(bridge);
        // Real-broker test explicitly selects its documented test endpoint;
        // production no longer supplies a hidden localhost default.
        bridge.setBrokerUrl(QString::fromLatin1(kBrokerUrl));
        bridge.connectToBroker();
        QVERIFY2(waitFor([&bridge] { return bridge.isConnected(); }, 15000),
                 "a real broker session must be established");

        // ① wire 数字 `q=192` ⇒ legacy 反向标度判为 Bad
        const qint64 sampleTs = 1700000003000LL;
        QVERIFY2(publishExternal(QString::fromLatin1(kTagTopic),
                                 QStringLiteral("{\"v\":7.5,\"q\":192,\"ts\":1700000003000}")),
                 "external publisher must inject the Bad-quality sample");

        QVERIFY2(waitFor([this, sampleTs] {
                     const QVariantMap received =
                         m_authority->getTagInfo(QString::fromLatin1(kTagPath));
                     return received.value(QStringLiteral("lastUpdate"))
                                .toDateTime().toMSecsSinceEpoch() == sampleTs
                         && received.value(QStringLiteral("sampleQuality"))
                                .toString() == QStringLiteral("bad");
                 }, 15000),
                 "first Bad must reach canonical state without accepting its numeric value");

        const QVariantMap info = m_authority->getTagInfo(QString::fromLatin1(kTagPath));
        QCOMPARE(info.value(QStringLiteral("sampleQuality")).toString(), QStringLiteral("bad"));
        QCOMPARE(info.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));
        QVERIFY(info.value(QStringLiteral("value")).toDouble() != 7.5);
        QVERIFY(info.value(QStringLiteral("quality")).toString() != QStringLiteral("good"));

        // ② wire 数字 `q=1` 在 legacy 反向标度下属于 Good（<64）—— 显式钉住该编码，
        //    防止未来把 canonical/适配器域的 0/1/2 误当作 wire 数字使用。
        QVERIFY2(publishExternal(QString::fromLatin1(kTagTopic),
                                 QStringLiteral("{\"v\":7.5,\"q\":1,\"ts\":1700000004000}")),
                 "external publisher must inject the legacy-good sample");
        QVERIFY2(waitFor([this] {
                     return m_authority->getTagInfo(QString::fromLatin1(kTagPath))
                                .value(QStringLiteral("lastUpdate")).toDateTime()
                                .toMSecsSinceEpoch()
                            == 1700000004000LL;
                 }, 15000),
                 "the second live sample must reach the authoritative state");
        QCOMPARE(m_authority->getTagInfo(QString::fromLatin1(kTagPath))
                     .value(QStringLiteral("quality")).toString(),
                 QStringLiteral("good"));

        // ③ wire 文本 `qt` 整体覆盖数字编码 ⇒ 即使 `q` 为 Good 也必须落 Bad
        QVERIFY2(publishExternal(QString::fromLatin1(kTagTopic),
                                 QStringLiteral("{\"v\":7.5,\"q\":0,\"qt\":\"Bad\","
                                                "\"ts\":1700000005000}")),
                 "external publisher must inject the qualityText-override sample");
        QVERIFY2(waitFor([this] {
                     return m_authority->getTagInfo(QString::fromLatin1(kTagPath))
                                .value(QStringLiteral("lastUpdate")).toDateTime()
                                .toMSecsSinceEpoch()
                            == 1700000005000LL;
                 }, 15000),
                 "the overriding live sample must reach the authoritative state");
        const QVariantMap lastBad =
            m_authority->getTagInfo(QString::fromLatin1(kTagPath));
        QCOMPARE(lastBad.value(QStringLiteral("value")).toDouble(), 7.5);
        QCOMPARE(lastBad.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("bad"));
        QCOMPARE(lastBad.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));
        QCOMPARE(lastBad.value(QStringLiteral("quality")).toString(),
                 QStringLiteral("stale"));
    }

    /// 负向：不可达链路必须 fail-closed —— 会话不得建立，且不得伪造 Good 数据。
    ///
    /// 注意（#1187 冻结语义）：paho 的 `connect()` 返回的是**连接发起被受理**，
    /// 而非"会话已建立"（既有契约用例名即 `connect_initiation_is_not_reported_as_a_session`）。
    /// 因此本用例不断言返回值，只断言**会话状态**与**无伪造数据**。
    void unreachableBrokerFailsClosedWithoutFabricatedData()
    {
        auto dead = std::make_shared<huayan::adapters::mqtt_bridge::HyMqttRuntimeAdapter>();
        dead->connect("tcp://127.0.0.1:1");  // 发起可能被受理，但会话不得建立
        QVERIFY2(!dead->isConnected(),
                 "no session may be reported for an unreachable endpoint (fail closed)");

        const double before =
            m_authority->getTagValue(QString::fromLatin1(kTagPath)).toDouble();

        huayan::dashboard::MqttDataBridge bridge(dead);
        wireBridgeToAuthority(bridge);
        // 不调用 connectToBroker()：本用例只断言"不可达链路不得产生数据"。
        QVERIFY2(!bridge.isConnected(), "the projection must not claim a session it never got");
        QCOMPARE(bridge.tagValue(QString::fromLatin1(kTagPath)), 0.0);
        QCOMPARE(bridge.tagQuality(QString::fromLatin1(kTagPath)),
                 static_cast<int>(huayan::dashboard::TagQuality::Bad));

        // 权威状态不得被不可达链路改写（无伪造样本）
        QCOMPARE(m_authority->getTagValue(QString::fromLatin1(kTagPath)).toDouble(), before);
    }
};

QTEST_MAIN(TestRuntimeMqttLiveLink)
#include "test_runtime_mqtt_live_link.moc"
