#include <QObject>
#include <QTest>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QTemporaryDir>

#include "core/services/mocktagservice.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/impl/alarmservice.h"
#include "core/services/impl/historyservice.h"

/// @brief TD-08 / #2715：单一真实样本权威回归
///
/// 目标：证明**同一条**真实形状样本（value + timestamp + quality + source）经唯一入口
/// `RuntimeDataBridge::applySample` 落入权威 tag 状态后，同时驱动
/// ① tag 状态、② Binding/UI 投影源（同一 RuntimeDataBridge）、③ AlarmService、
/// ④ HistoryService，且四要素身份不被改写。
///
/// 旧实现（修复前）在 Runtime 组合根丢弃 quality/timestamp 并调用无质量重载，
/// 使权威 tag 状态只剩 value，下游一律只见默认 Good 且无样本时间。
/// 协议适配器桩：只用于驱动"适配器质量码"信号（形状与 `connectProtocolQuality` 期望的
/// `tagQualityReceived(QString,int,QString)` 一致）。
class StubProtocolAdapter : public QObject
{
    Q_OBJECT

public:
    void emitQuality(const QString &tagName, int quality)
    {
        emit tagQualityReceived(tagName, quality, QString());
    }

signals:
    void tagQualityReceived(const QString &tagName, int quality, const QString &description);
};

class TestRuntimeSampleAuthority : public QObject
{
    Q_OBJECT

private:
    MockTagService *m_tags = nullptr;
    RuntimeDataBridge *m_bridge = nullptr;
    AlarmService *m_alarms = nullptr;
    HistoryService *m_history = nullptr;

private slots:
    void init()
    {
        // 四个消费者共享**同一个** ITagService 实例 —— 这正是"唯一权威"的机械含义。
        m_tags = new MockTagService(this);
        m_bridge = new RuntimeDataBridge(m_tags, this);
        m_alarms = new AlarmService(m_tags, this);
        m_history = new HistoryService(m_tags, this);
    }

    void cleanup()
    {
        delete m_history;
        delete m_alarms;
        delete m_bridge;
        delete m_tags;
        m_history = nullptr;
        m_alarms = nullptr;
        m_bridge = nullptr;
        m_tags = nullptr;
    }

    /// scope 7：真实形状样本 → tag 状态 / 绑定投影源 / 告警输入 / 历史落盘，四要素同源。
    void testRealSampleReachesAllConsumersWithIdentity()
    {
        const qint64 sampleTs = 1700000000000LL;  // 固定样本时间戳（确定性）
        const double sampleValue = 999.0;

        AlarmRule rule;
        rule.id = QStringLiteral("r-temperature-max");
        rule.tagName = QStringLiteral("temperature");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 900.0;
        rule.enabled = true;
        m_alarms->addAlarmRule(rule);

        QTemporaryDir projectDir;
        QVERIFY(projectDir.isValid());
        m_history->setProjectDir(projectDir.path());

        TrendConfig cfg;
        cfg.id = QStringLiteral("trend-temperature");
        cfg.tagName = QStringLiteral("temperature");
        cfg.sampleIntervalMs = 0;
        cfg.maxSamples = 100;
        cfg.enabled = true;
        m_history->addTrendConfig(cfg);

        // ── 唯一入口：一条真实样本 ──────────────────────────────────────────
        QVERIFY2(m_bridge->applySample(QStringLiteral("temperature"), sampleValue,
                                      0 /* adapter Good */, sampleTs, QStringLiteral("mqtt")),
                 "real-shaped sample must be accepted by the authoritative tag service");

        // ① tag 状态：四要素身份（value/quality/timestamp/source）必须保真
        const QVariantMap info = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(info.value(QStringLiteral("value")).toDouble(), sampleValue);
        QCOMPARE(info.value(QStringLiteral("quality")).toString(), QStringLiteral("good"));
        QCOMPARE(info.value(QStringLiteral("source")).toString(), QStringLiteral("mqtt"));
        QCOMPARE(info.value(QStringLiteral("lastUpdate")).toDateTime().toMSecsSinceEpoch(),
                 sampleTs);

        // ② 绑定/UI 投影源：RuntimeDataBridge 自身读到的值即权威值
        QCOMPARE(m_bridge->getTagValue(QStringLiteral("temperature")).toDouble(), sampleValue);

        // ③ 告警输入：同一权威驱动告警，且触发值就是样本值（非 0、非 mock 值）
        bool alarmFired = false;
        for (const AlarmEvent &event : m_alarms->activeAlarms()) {
            if (event.tagName == QStringLiteral("temperature")) {
                QCOMPARE(event.tagValue, sampleValue);
                alarmFired = true;
            }
        }
        QVERIFY2(alarmFired, "alarm service must evaluate the same authoritative sample");

        // ④ 历史摄入：同一权威的样本必须落到历史文件
        m_history->sampleTick();
        m_history->flushToDisk();
        const QString historyPath =
            projectDir.filePath(QStringLiteral(".hy/history/temperature.jsonl"));
        QFile historyFile(historyPath);
        QVERIFY2(historyFile.open(QIODevice::ReadOnly | QIODevice::Text),
                 "history file must exist after flush");
        QTextStream stream(&historyFile);
        stream.setEncoding(QStringConverter::Utf8);
        const QString persisted = stream.readAll();
        QVERIFY2(persisted.contains(QStringLiteral("999")),
                 "history ingest must persist the same authoritative sample value");
    }

    /// scope 8：Bad 质量样本不得被改写为 0 + Good，也不得丢值。
    void testBadQualitySampleIsNotPromotedToGood()
    {
        const qint64 sampleTs = 1700000001000LL;
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 7.5,
                                     1 /* adapter Bad */, sampleTs, QStringLiteral("mqtt")));

        const QVariantMap info = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(info.value(QStringLiteral("quality")).toString(), QStringLiteral("bad"));
        QCOMPARE(info.value(QStringLiteral("qualityState")).toString(), QStringLiteral("bad"));
        QCOMPARE(info.value(QStringLiteral("value")).toDouble(), 7.5);
        QCOMPARE(info.value(QStringLiteral("lastUpdate")).toDateTime().toMSecsSinceEpoch(),
                 sampleTs);
    }

    /// scope 8：Uncertain（适配器 2）在 canonical 无对应档位时不得伪装成 Good。
    void testUncertainQualityNeverBecomesGood()
    {
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 12.0,
                                      2 /* adapter Uncertain */, 0,
                                      QStringLiteral("mqtt")));
        const QString quality =
            m_bridge->getTagInfo(QStringLiteral("temperature"))
                .value(QStringLiteral("quality")).toString();
        QVERIFY2(quality != QStringLiteral("good"),
                 "uncertain/unknown quality must never be promoted to good");
        QCOMPARE(quality, QStringLiteral("unknown"));
        // 适配器质量码与 canonical 枚举数值语义不同：1=Bad（适配器）绝不能被读成 Stale（canonical）。
        QVERIFY2(quality != QStringLiteral("stale"),
                 "adapter Bad(1) must not be silently read as canonical Stale(1)");
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(1), TagQuality::Bad);
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(0), TagQuality::Good);
    }

    /// scope 4/8：未注册 tag 的样本必须 fail-closed（不静默创建、不伪装成 0+Good）。
    void testUnregisteredTagSampleFailsClosed()
    {
        const QString unknown = QStringLiteral("NoSuchArea/NoSuchDevice/NoSuchTag");
        QVERIFY(!m_bridge->hasTag(unknown));
        QVERIFY2(!m_bridge->applySample(unknown, 1.0, 0, 0, QStringLiteral("mqtt")),
                 "sample for an unregistered tag must be rejected, not silently fabricated");
        QVERIFY2(!m_bridge->hasTag(unknown),
                 "a rejected sample must not create a fabricated tag");
    }

    /// D1 取证结论（两域并存，必须各自显式）：
    /// ① 协议适配器信号 `tagQualityReceived(QString,int,QString)` 的域是 **canonical
    ///    `TagQuality` int**（依据 `dataQualityToInt()`、`MockProtocolAdapter` 注释与既有测试）
    ///    ⇒ 该路径保持"范围裁剪 + static_cast"，且越界值钳位为 Unknown；
    /// ② MQTT 投影路径 `applySample()` 的域是 **OPC UA/Sparkplug 适配器码**
    ///    ⇒ 必须经 `mapAdapterQuality()` 显式映射。
    /// 本用例同时锁定两域，防止未来把二者混用。
    void testQualityDomainsAreExplicitPerPath()
    {
        // ① 协议适配器信号：canonical 域
        StubProtocolAdapter adapter;
        m_bridge->connectProtocolQuality(&adapter);

        adapter.emitQuality(QStringLiteral("temperature"),
                            static_cast<int>(TagQuality::Bad));
        QCOMPARE(m_bridge->getTagInfo(QStringLiteral("temperature"))
                     .value(QStringLiteral("quality")).toString(),
                 QStringLiteral("bad"));

        adapter.emitQuality(QStringLiteral("temperature"),
                            static_cast<int>(TagQuality::Stale));
        QCOMPARE(m_bridge->getTagInfo(QStringLiteral("temperature"))
                     .value(QStringLiteral("quality")).toString(),
                 QStringLiteral("stale"));

        adapter.emitQuality(QStringLiteral("temperature"), 999 /* out of range */);
        QCOMPARE(m_bridge->getTagInfo(QStringLiteral("temperature"))
                     .value(QStringLiteral("quality")).toString(),
                 QStringLiteral("unknown"));

        // ② MQTT 投影路径：OPC UA 适配器域，经 mapAdapterQuality 显式映射
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(0), TagQuality::Good);
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(1), TagQuality::Bad);
        QVERIFY2(RuntimeDataBridge::mapAdapterQuality(1) != TagQuality::Stale,
                 "adapter Bad(1) must never be read as canonical Stale(1)");
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(2), TagQuality::Unknown);
    }
};

QTEST_MAIN(TestRuntimeSampleAuthority)
#include "test_runtime_sample_authority.moc"
