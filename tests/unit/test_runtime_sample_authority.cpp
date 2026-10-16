#include <QObject>
#include <QTest>
#include <QTemporaryDir>
#include <QFile>
#include <QTextStream>
#include <QSignalSpy>

#include "core/services/mocktagservice.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/impl/alarmservice.h"
#include "core/services/impl/historyservice.h"
#include "core/services/impl/bindingengine.h"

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
        // S1-S11 prove deterministic canonical state transitions, not the
        // mock timer's random demo data. Keep simulation off in these tests.
        m_tags = new MockTagService(this, false);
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
                 QStringLiteral("unknown"));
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
        QVERIFY(state.value(QStringLiteral("quality")).toString() != QStringLiteral("good"));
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
        QCOMPARE(state.value(QStringLiteral("quality")).toString(), QStringLiteral("good"));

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
                 QStringLiteral("stale"));
    }

    void testS5bSilentTagExpiresByInjectedClockWithoutDisconnect()
    {
        const QString tag = QStringLiteral("temperature");
        QVERIFY(m_tags->updateTagConnectivity(tag, TagConnectivity::Connected));
        QVERIFY(m_bridge->applySample(tag, 42.5, 2, 0,
                                      QStringLiteral("mqtt")));
        const auto current = m_bridge->getTagInfo(tag);
        const qint64 receivedMs =
            current.value(QStringLiteral("receivedAt")).toDateTime()
                .toMSecsSinceEpoch();
        QVERIFY(receivedMs > 0);
        QCOMPARE(current.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("uncertain"));
        constexpr qint64 kMaxAgeMs = 15000;
        QCOMPARE(m_bridge->expireObservedSamples(receivedMs + 14999, kMaxAgeMs), 0);
        QCOMPARE(m_bridge->getTagInfo(tag).value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));

        QCOMPARE(m_bridge->expireObservedSamples(receivedMs + 15000, kMaxAgeMs), 1);
        const QVariantMap stale = m_bridge->getTagInfo(tag);
        QCOMPARE(stale.value(QStringLiteral("value")).toDouble(), 42.5);
        QCOMPARE(stale.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("uncertain"));
        QCOMPARE(stale.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));
        QCOMPARE(stale.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QCOMPARE(m_bridge->expireObservedSamples(receivedMs + 30000, kMaxAgeMs), 0);

        // A new accepted sample (not a reconnect alone) restores Fresh.
        QVERIFY(m_bridge->applySample(tag, 43.0, 0, 0,
                                      QStringLiteral("mqtt")));
        QCOMPARE(m_bridge->getTagInfo(tag).value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));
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
                 QStringLiteral("disconnected"));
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
                 QStringLiteral("stale"));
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
                 QStringLiteral("good"));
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
        // First Bad is a real observation of quality, not an accepted
        // measurement. It must not fabricate Fresh or an input value of 7.5.
        QCOMPARE(state.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));
        QCOMPARE(state.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
        QVERIFY(state.value(QStringLiteral("value")).toDouble() != 7.5);
        QCOMPARE(state.value(QStringLiteral("quality")).toString(), QStringLiteral("unknown"));
        QCOMPARE(RuntimeDataBridge::mapAdapterQuality(1), SampleQuality::Bad);

        // Good is the first accepted value; another Bad must preserve it,
        // mark it Stale, and keep the independent Bad sample-quality axis.
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 9.0,
                                      0, 0, QStringLiteral("mqtt")));
        QVERIFY(m_bridge->applySample(QStringLiteral("temperature"), 123.0,
                                      1, 0, QStringLiteral("mqtt")));
        const QVariantMap afterBad = m_bridge->getTagInfo(QStringLiteral("temperature"));
        QCOMPARE(afterBad.value(QStringLiteral("value")).toDouble(), 9.0);
        QCOMPARE(afterBad.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("bad"));
        QCOMPARE(afterBad.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));
        QCOMPARE(afterBad.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("connected"));
    }

    void testS9bFirstBadRemainsNoDataAcrossDisconnectAndReconnect()
    {
        const QString tag = QStringLiteral("temperature");
        m_bridge->applySourceConnectivity(TagConnectivity::Connected);
        QVERIFY(m_bridge->applySample(tag, 777.0, 1, 1700000000000LL,
                                      QStringLiteral("mqtt")));
        const QVariantMap firstBad = m_bridge->getTagInfo(tag);
        QCOMPARE(firstBad.value(QStringLiteral("observation")).toString(),
                 QStringLiteral("observed"));
        QCOMPARE(firstBad.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("bad"));
        QCOMPARE(firstBad.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));
        QVERIFY(firstBad.value(QStringLiteral("value")).toDouble() != 777.0);

        // A quality event is not an accepted numeric measurement. Source loss
        // must not upgrade NeverObserved to Stale and invent a retained value.
        m_bridge->applySourceConnectivity(TagConnectivity::Disconnected);
        const QVariantMap disconnected = m_bridge->getTagInfo(tag);
        QCOMPARE(disconnected.value(QStringLiteral("connectivity")).toString(),
                 QStringLiteral("disconnected"));
        QCOMPARE(disconnected.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("bad"));
        QCOMPARE(disconnected.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));
        QVERIFY(disconnected.value(QStringLiteral("value")).toDouble() != 777.0);

        m_bridge->applySourceConnectivity(TagConnectivity::Connected);
        QCOMPARE(m_bridge->getTagInfo(tag)
                     .value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("never-observed"));

        // An actual accepted value changes the no-data observation to Fresh.
        QVERIFY(m_bridge->applySample(tag, 16.5, 2, 0, QStringLiteral("mqtt")));
        const QVariantMap accepted = m_bridge->getTagInfo(tag);
        QCOMPARE(accepted.value(QStringLiteral("value")).toDouble(), 16.5);
        QCOMPARE(accepted.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("uncertain"));
        QCOMPARE(accepted.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("fresh"));
        m_bridge->applySourceConnectivity(TagConnectivity::Error);
        const QVariantMap later = m_bridge->getTagInfo(tag);
        QCOMPARE(later.value(QStringLiteral("freshness")).toString(),
                 QStringLiteral("stale"));
        QCOMPARE(later.value(QStringLiteral("value")).toDouble(), 16.5);
        QCOMPARE(later.value(QStringLiteral("sampleQuality")).toString(),
                 QStringLiteral("uncertain"));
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
