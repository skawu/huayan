#include <QObject>
#include <QTest>
#include <QTemporaryDir>
#include <QFile>
#include <QTextStream>
#include <QSignalSpy>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/impl/alarmservice.h"
#include "core/services/impl/historyservice.h"
#include "core/services/impl/bindingengine.h"

class TestRuntimeSampleAuthority : public QObject
{
    Q_OBJECT

private:
    huayan::tagstore::InMemoryTagStore *m_tagStore = nullptr;
    TagServiceAdapter *m_tags = nullptr;
    RuntimeDataBridge *m_bridge = nullptr;
    AlarmService *m_alarms = nullptr;
    HistoryService *m_history = nullptr;

private slots:
    void init()
    {
        m_tagStore = new huayan::tagstore::InMemoryTagStore();
        m_tags = new TagServiceAdapter(*m_tagStore, *m_tagStore, this);
        // 旧 MockTagService 构造时自动注册 "temperature" demo tag;canonical store
        // 起始为空,这里显式注册该 fixture tag 以保持同一测试语义。
        m_tags->registerTag(QStringLiteral("temperature"), QStringLiteral("double"));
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
        delete m_tagStore;
        m_history = nullptr;
        m_alarms = nullptr;
        m_bridge = nullptr;
        m_tags = nullptr;
        m_tagStore = nullptr;
    }

    void testS1InitialStateIsNeverObserved()
    {
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("observation")).toString(),
                 QStringLiteral("never-observed"));
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("unknown"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("unknown"));
        QCOMPARE(state.value(QStringLiteral("quality")).toString(),
                 QString::number(static_cast<int>(TagQuality::Unknown)));
    }

    void testS2ConnectedWithoutSampleDoesNotFabricateFreshGood()
    {
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Connected));
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("unknown"));
        QVERIFY(state.value(QStringLiteral("quality")).toString()
                != QString::number(static_cast<int>(TagQuality::Good)));
    }

    void testS3GoodSamplePreservesIdentityAndFeedsConsumers()
    {
        const qint64 sourceTs = 1700000000000LL;
        const double sampleValue = 999.0;
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Connected));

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

        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), sampleValue,
                                      0, sourceTs, QStringLiteral("mqtt")));

        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("value")).toDouble(), sampleValue);
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("good"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QCOMPARE(state.value(QStringLiteral("source")).toString(), QStringLiteral("mqtt"));
        QCOMPARE(state.value(QStringLiteral("sourceTimestamp")).toDateTime().toMSecsSinceEpoch(),
                 sourceTs);
        QVERIFY(state.value(QStringLiteral("receivedAt")).toDateTime().isValid());
        QCOMPARE(state.value(QStringLiteral("quality")).toString(),
                 QString::number(static_cast<int>(TagQuality::Good)));

        bool alarmFired = false;
        for (const AlarmEvent &event : m_alarms->activeAlarms()) {
            if (event.tagName == QStringLiteral("temperature")) {
                QCOMPARE(event.tagValue, sampleValue);
                alarmFired = true;
            }
        }
        QVERIFY(alarmFired);

        m_history->sampleTick();
        m_history->flushToDisk();
        QFile historyFile(projectDir.filePath(QStringLiteral(".hy/history/temperature.jsonl")));
        QVERIFY(historyFile.open(QIODevice::ReadOnly | QIODevice::Text));
        QTextStream stream(&historyFile);
        stream.setEncoding(QStringConverter::Utf8);
        QVERIFY(stream.readAll().contains(QStringLiteral("999")));
    }

    void testS4UncertainIsNotStale()
    {
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Connected));
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 12.0,
                                      2, 0, QStringLiteral("mqtt")));
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("uncertain"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));
        QVERIFY(state.value(QStringLiteral("freshness")).toString() != QStringLiteral("stale"));
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(2), SampleQuality::Uncertain);
    }

    void testS5StalePreservesSampleQualityAndValue()
    {
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 21.5,
                                      0, 0, QStringLiteral("mqtt")));
        QVERIFY(m_tags->updateTagFreshness(QStringLiteral("temperature"),
                                           TagFreshness::Stale));
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("value")).toDouble(), 21.5);
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("good"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));
        QCOMPARE(state.value(QStringLiteral("quality")).toString(),
                 QString::number(static_cast<int>(TagQuality::Stale)));
    }

    void testS6DisconnectPreservesHistoricalSample()
    {
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 30.0,
                                      0, 0, QStringLiteral("mqtt")));
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Disconnected));
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("value")).toDouble(), 30.0);
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("good"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("disconnected"));
        QVERIFY(state.value(QStringLiteral("offline")).toBool());
        QCOMPARE(state.value(QStringLiteral("quality")).toString(),
                 QString::number(static_cast<int>(TagQuality::Disconnected)));
    }

    void testS7ReconnectWithoutNewSampleDoesNotBecomeFresh()
    {
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 30.0,
                                      0, 0, QStringLiteral("mqtt")));
        QVERIFY(m_tags->updateTagFreshness(QStringLiteral("temperature"),
                                           TagFreshness::Stale));
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Disconnected));
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Connected));
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("good"));
        QCOMPARE(state.value(QStringLiteral("quality")).toString(),
                 QString::number(static_cast<int>(TagQuality::Stale)));
    }

    void testS8NewSampleRestoresFreshConnected()
    {
        QVERIFY(m_tags->updateTagFreshness(QStringLiteral("temperature"),
                                           TagFreshness::Stale));
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Connected));
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 31.0,
                                      0, 0, QStringLiteral("mqtt")));
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("good"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QCOMPARE(state.value(QStringLiteral("quality")).toString(),
                 QString::number(static_cast<int>(TagQuality::Good)));
    }

    void testS9BadIsIndependentOfConnectivity()
    {
        QVERIFY(m_tags->updateTagConnectivity(QStringLiteral("temperature"),
                                              TagConnectivity::Connected));
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 7.5,
                                      1, 1700000001000LL, QStringLiteral("mqtt")));
        const QVariantMap state = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(state.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("bad"));
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QCOMPARE(state.value(QStringLiteral("quality")).toString(), QString::number(static_cast<int>(TagQuality::Bad)));
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(1), SampleQuality::Bad);
    }

    void testS10UnknownTagFailsClosed()
    {
        const QString unknown = QStringLiteral("NoSuchArea/NoSuchDevice/NoSuchTag");
        QVERIFY(!m_bridge->hasTag(unknown));
        QVERIFY(!m_bridge->applySample(unknown, 1.0, 0, 0, QStringLiteral("mqtt")));
        QVERIFY(!m_bridge->hasTag(unknown));
    }

    void testS11BindingWithoutRuntimeAuthorityFailsExplicitly()
    {
        BindingEngine binding;
        QObject target;
        target.setProperty("text", QStringLiteral("unchanged"));

        QVariantMap config;
        config.insert(QStringLiteral("id"), QStringLiteral("no-authority"));
        config.insert(QStringLiteral("tagName"), QStringLiteral("temperature"));
        config.insert(QStringLiteral("property"), QStringLiteral("text"));
        config.insert(QStringLiteral("fallback"), QStringLiteral("must-not-be-written"));

        QSignalSpy failed(&binding, &BindingEngine::bindingFailed);
        QVERIFY(binding.registerBinding(config, &target));
        QCOMPARE(failed.count(), 1);
        QVERIFY(failed.at(0).at(1).toString().contains(
            QStringLiteral("RuntimeDataAuthorityUnavailable")));
        QCOMPARE(target.property("text").toString(), QStringLiteral("unchanged"));
    }
};

QTEST_MAIN(TestRuntimeSampleAuthority)
#include "test_runtime_sample_authority.moc"
