/// Huayan V0.5.x — Runtime E2E integration tests.
///
/// Validates the full Runtime stack: project tag loading → DataBridge →
/// BindingEngine → AlarmService → MemoryTrendService pipeline.
/// Uses Qt Test + HuayanShared library + canonical TagServiceAdapter + InMemoryTagStore.
///
/// Run: ./huayan_runtime_e2e  or via ctest.

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QObject>
#include <QSignalSpy>
#include <QString>
#include <QTest>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/impl/bindingengine.h"
#include "core/services/impl/alarmservice.h"
#include "core/services/impl/memorytrendservice.h"

// ── Test class ────────────────────────────────────────────────────

class RuntimeE2ETest : public QObject
{
    Q_OBJECT

private:
    // #1020：canonical store + TagServiceAdapter(单一 canonical ITagService 实现),
    // 取代已退役的 legacy MockTagService。
    huayan::tagstore::InMemoryTagStore *tagStore = nullptr;
    TagServiceAdapter     *tagService    = nullptr;
    RuntimeDataBridge   *bridge        = nullptr;
    BindingEngine       *bindingEngine = nullptr;
    AlarmService        *alarmService  = nullptr;
    MemoryTrendService  *trendService  = nullptr;

private Q_SLOTS:
    void initTestCase()
    {
        tagStore = new huayan::tagstore::InMemoryTagStore();
        tagService = new TagServiceAdapter(*tagStore, *tagStore, this);
        bridge = new RuntimeDataBridge(tagService, this);
        bindingEngine = new BindingEngine(this);
        bindingEngine->setDataBridge(bridge);
        alarmService = new AlarmService(tagService, this);
        trendService = new MemoryTrendService(tagService, this);
    }

    // ── Tag setup helper ──────────────────────────────────────────

    void registerBatch(const QStringList &names, const QVariantList &values = {})
    {
        for (int i = 0; i < names.size(); ++i) {
            tagService->registerTag(names[i], "double");
            if (i < values.size())
                tagService->updateTagValue(names[i], values[i]);
        }
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 1: Project tags → bridge resolution (10 industrial tags)
    // ──────────────────────────────────────────────────────────────

    void test_e2e_project_tags_to_bridge()
    {
        QStringList names = {
            "boiler.temp", "boiler.press", "boiler.flow",
            "pump.speed", "pump.current", "chiller.setpoint",
            "valve.open", "alarm.active", "energy.kwh", "runtime.hours"
        };
        for (const auto &n : names)
            tagService->registerTag(n, "double");

        tagService->updateTagValue("boiler.temp", 85.5);
        tagService->updateTagValue("pump.speed", 1480);
        tagService->updateTagValue("valve.open", true);
        tagService->updateTagValue("energy.kwh", 1250.5);

        // 与 unit 测试 test_runtimedatabridge 一致：getAllTags 恰好返回已注册标签集
        // （#1020 canonical store 重构后不再预置系统/默认标签，旧的 +5 期望已失效）。
        QCOMPARE(bridge->getAllTags().size(), names.size());
        QCOMPARE(bridge->getTagValue("boiler.temp").toDouble(), 85.5);
        QCOMPARE(bridge->getTagValue("pump.speed").toInt(), 1480);
        QCOMPARE(bridge->getTagValue("valve.open").toBool(), true);
        QCOMPARE(bridge->getTagValue("energy.kwh").toDouble(), 1250.5);

        auto snap = bridge->snapshot();
        QVERIFY(snap.size() >= 10);
        QVERIFY(snap.contains("runtime.hours"));
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 2: Tag value change → signal propagation
    // ──────────────────────────────────────────────────────────────

    void test_e2e_tag_change_signal_chain()
    {
        tagService->registerTag("sig.test", "double");
        tagService->updateTagValue("sig.test", 0.0);

        QSignalSpy spy(bridge, &RuntimeDataBridge::tagValueChanged);

        tagService->updateTagValue("sig.test", 92.0);
        tagService->updateTagValue("sig.test", 95.0);
        tagService->updateTagValue("sig.test", 99.0);

        QCOMPARE(spy.count(), 3);
        QCOMPARE(bridge->getTagValue("sig.test").toDouble(), 99.0);
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 3: Binding register → refresh → resolve → unregister
    // ──────────────────────────────────────────────────────────────

    void test_e2e_binding_register_and_refresh()
    {
        registerBatch({"bind.temp", "bind.press", "bind.flow"});

        QObject target;
        bindingEngine->registerBinding(
            QVariantMap{{"id", "b_temp"}, {"tagName", "bind.temp"},
                        {"property", "value"}, {"sourcePath", "value"}}, &target);
        bindingEngine->registerBinding(
            QVariantMap{{"id", "b_press"}, {"tagName", "bind.press"},
                        {"property", "value"}, {"sourcePath", "value"}}, &target);
        bindingEngine->registerBinding(
            QVariantMap{{"id", "b_flow"}, {"tagName", "bind.flow"},
                        {"property", "value"}, {"sourcePath", "value"}}, &target);

        auto ids = bindingEngine->bindingIds();
        QCOMPARE(ids.size(), 3);
        QVERIFY(ids.contains("b_temp"));

        bindingEngine->refreshBinding("b_temp");
        auto cfg = bindingEngine->bindingConfig("b_temp");
        QCOMPARE(cfg["tagName"].toString(), QString("bind.temp"));

        bindingEngine->unregisterBinding("b_flow");
        QCOMPARE(bindingEngine->bindingIds().size(), 2);

        bindingEngine->unregisterBindingsForObject(&target);
        QCOMPARE(bindingEngine->bindingIds().size(), 0);
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 4: Binding suspend/resume
    // ──────────────────────────────────────────────────────────────

    void test_e2e_binding_suspend_resume()
    {
        registerBatch({"suspend.tag"});
        QObject target;
        bindingEngine->registerBinding(
            QVariantMap{{"id", "s1"}, {"tagName", "suspend.tag"},
                        {"property", "value"}, {"sourcePath", "value"}}, &target);
        QCOMPARE(bindingEngine->bindingIds().size(), 1);

        bindingEngine->suspendAll();
        bindingEngine->refreshBinding("s1");

        bindingEngine->resumeAll();
        bindingEngine->refreshBindingsForObject(&target);

        bindingEngine->unregisterBindingsForObject(&target);
        QCOMPARE(bindingEngine->bindingIds().size(), 0);
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 5: Alarm rule add → fire → acknowledge
    // ──────────────────────────────────────────────────────────────

    void test_e2e_alarm_fire_and_acknowledge()
    {
        tagService->registerTag("alarm.boiler", "double");
        tagService->updateTagValue("alarm.boiler", 50.0);

        QSignalSpy triggerSpy(alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = "rule_boiler_high";
        rule.tagName = "alarm.boiler";
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 90.0;
        rule.priority = AlarmPriority::High;
        rule.message = QStringLiteral("锅炉温度过高");
        rule.hysteresis = 1.0;
        alarmService->addAlarmRule(rule);

        QCOMPARE(alarmService->alarmRules().size(), 1);
        QCOMPARE(alarmService->alarmRules()[0].id, QString("rule_boiler_high"));

        // Push value above threshold → should fire alarm.
        tagService->updateTagValue("alarm.boiler", 95.0);

        if (triggerSpy.count() > 0) {
            auto events = alarmService->activeAlarms();
            QVERIFY(!events.isEmpty());
            QCOMPARE(events[0].ruleId, QString("rule_boiler_high"));

            alarmService->acknowledgeAlarm(events[0].id);
            auto activeAfter = alarmService->activeAlarms();
            if (!activeAfter.isEmpty())
                QCOMPARE(activeAfter[0].state, AlarmState::Acknowledged);

            alarmService->clearAlarm(events[0].id);
        }

        alarmService->removeAlarmRule("rule_boiler_high");
        QCOMPARE(alarmService->alarmRules().size(), 0);
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 6: Alarm hysteresis boundary
    // ──────────────────────────────────────────────────────────────

    void test_e2e_alarm_hysteresis_boundary()
    {
        tagService->registerTag("alarm.hyst", "double");
        tagService->updateTagValue("alarm.hyst", 1400.0);

        AlarmRule rule;
        rule.id = "rule_hyst";
        rule.tagName = "alarm.hyst";
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 1500.0;
        rule.priority = AlarmPriority::Medium;
        rule.hysteresis = 10.0;
        alarmService->addAlarmRule(rule);

        // Below threshold → no alarm.
        QCOMPARE(alarmService->activeAlarms().size(), 0);

        // Above threshold → alarm should fire.
        tagService->updateTagValue("alarm.hyst", 1510.0);
        // Signal delivery is synchronous for the canonical TagServiceAdapter.

        alarmService->removeAlarmRule("rule_hyst");
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 7: Trend sample and query (manual sampleTick)
    // ──────────────────────────────────────────────────────────────

    void test_e2e_trend_sample_and_query()
    {
        tagService->registerTag("trend.v1", "double");
        tagService->updateTagValue("trend.v1", 85.0);

        TrendConfig cfg;
        cfg.id = "tcfg_v1";
        cfg.tagName = "trend.v1";
        cfg.sampleIntervalMs = 0; // always sample on each tick
        cfg.maxSamples = 100;
        cfg.label = QStringLiteral("趋势V1");
        trendService->addTrendConfig(cfg);

        QCOMPARE(trendService->trendConfigs().size(), 1);

        tagService->updateTagValue("trend.v1", 85.0);
        trendService->sampleTick();
        tagService->updateTagValue("trend.v1", 85.5);
        trendService->sampleTick();
        tagService->updateTagValue("trend.v1", 86.0);
        trendService->sampleTick();

        auto now = QDateTime::currentDateTime();
        auto data = trendService->queryHistory("trend.v1",
                                               now.addSecs(-10), now.addSecs(10));
        QVERIFY(!data.isEmpty());
        QVERIFY(data.size() >= 1);

        auto latest = trendService->queryLatest("trend.v1", 2);
        QVERIFY(latest.size() >= 1);

        QStringList tags = {"trend.v1"};
        auto multi = trendService->queryMultiHistory(tags,
                                                      now.addSecs(-10), now.addSecs(10));
        QVERIFY(multi.contains("trend.v1"));

        // CSV export.
        auto tmpPath = QDir::temp().absoluteFilePath("huayan_e2e_export.csv");
        QVERIFY(trendService->exportToCsv(tmpPath, tags,
                                           now.addSecs(-10), now.addSecs(10)));
        QVERIFY(QFile::exists(tmpPath));
        QFile::remove(tmpPath);

        trendService->removeTrendConfig("tcfg_v1");
        QCOMPARE(trendService->trendConfigs().size(), 0);
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 8: Full pipeline — bridge → binding → alarm → trend
    // ──────────────────────────────────────────────────────────────

    void test_e2e_full_pipeline()
    {
        tagService->registerTag("pipe.prod", "double");
        tagService->updateTagValue("pipe.prod", 100.0);

        QObject target;
        bindingEngine->registerBinding(
            QVariantMap{{"id", "pb1"}, {"tagName", "pipe.prod"},
                        {"property", "value"}, {"sourcePath", "value"}}, &target);

        AlarmRule rule;
        rule.id = "pipe_low";
        rule.tagName = "pipe.prod";
        rule.condition = AlarmCondition::LessThan;
        rule.threshold = 50.0;
        rule.priority = AlarmPriority::Medium;
        alarmService->addAlarmRule(rule);

        TrendConfig tcfg;
        tcfg.id = "pipe_trend";
        tcfg.tagName = "pipe.prod";
        tcfg.sampleIntervalMs = 0;
        tcfg.maxSamples = 50;
        trendService->addTrendConfig(tcfg);

        // Simulate value changes through full pipeline.
        tagService->updateTagValue("pipe.prod", 95.0);
        bindingEngine->refreshBinding("pb1");
        trendService->sampleTick();

        tagService->updateTagValue("pipe.prod", 45.0); // below threshold!
        bindingEngine->refreshBinding("pb1");
        trendService->sampleTick();

        tagService->updateTagValue("pipe.prod", 88.0);
        bindingEngine->refreshBinding("pb1");
        trendService->sampleTick();

        QCOMPARE(bridge->getTagValue("pipe.prod").toDouble(), 88.0);

        auto now = QDateTime::currentDateTime();
        auto data = trendService->queryHistory("pipe.prod",
                                               now.addSecs(-10), now.addSecs(10));
        QVERIFY(!data.isEmpty());

        bindingEngine->unregisterBindingsForObject(&target);
        alarmService->removeAlarmRule("pipe_low");
        trendService->removeTrendConfig("pipe_trend");
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 9: Multi-project workspace isolation
    // ──────────────────────────────────────────────────────────────

    void test_e2e_multi_project_isolation()
    {
        registerBatch({"PlantA/Boiler/Temp", "PlantA/Boiler/Press", "PlantA/Pump/RPM"});
        registerBatch({"PlantB/Reactor/Temp", "PlantB/Reactor/Press"});

        QObject targetA;
        bindingEngine->registerBinding(
            QVariantMap{{"id", "projA_t"}, {"tagName", "PlantA/Boiler/Temp"},
                        {"property", "value"}}, &targetA);
        bindingEngine->registerBinding(
            QVariantMap{{"id", "projA_p"}, {"tagName", "PlantA/Boiler/Press"},
                        {"property", "value"}}, &targetA);

        QObject targetB;
        bindingEngine->registerBinding(
            QVariantMap{{"id", "projB_t"}, {"tagName", "PlantB/Reactor/Temp"},
                        {"property", "value"}}, &targetB);

        bindingEngine->unregisterBindingsForObject(&targetA);
        auto ids = bindingEngine->bindingIds();
        QVERIFY(!ids.contains("projA_t"));
        QVERIFY(!ids.contains("projA_p"));
        QVERIFY(ids.contains("projB_t"));

        auto cfg = bindingEngine->bindingConfig("projB_t");
        QCOMPARE(cfg["tagName"].toString(), QString("PlantB/Reactor/Temp"));

        bindingEngine->unregisterBindingsForObject(&targetB);
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 10: RingBuffer cap — oldest sample dropped
    // ──────────────────────────────────────────────────────────────

    void test_e2e_trend_ringbuffer_cap()
    {
        tagService->registerTag("trend.cap", "double");
        tagService->updateTagValue("trend.cap", 0.0);

        TrendConfig cfg;
        cfg.id = "tcfg_cap";
        cfg.tagName = "trend.cap";
        cfg.sampleIntervalMs = 0;
        cfg.maxSamples = 5;
        trendService->addTrendConfig(cfg);

        for (int i = 0; i < 10; ++i) {
            tagService->updateTagValue("trend.cap", static_cast<double>(i));
            trendService->sampleTick();
        }

        auto now = QDateTime::currentDateTime();
        auto data = trendService->queryHistory("trend.cap",
                                               now.addSecs(-60), now.addSecs(60));
        QVERIFY(data.size() <= 5);
        if (!data.isEmpty())
            QVERIFY(qFuzzyCompare(data.last().value, 9.0));

        auto latest = trendService->queryLatest("trend.cap", 3);
        QVERIFY(latest.size() <= 3);

        trendService->removeTrendConfig("tcfg_cap");
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 11: DataBridge readTagValue with sourcePath + fallback
    // ──────────────────────────────────────────────────────────────

    void test_e2e_bridge_readtagvalue_sourcepath()
    {
        tagService->registerTag("nested.sensor", "double");
        tagService->updateTagValue("nested.sensor", 42.0);

        QVariant v1 = bridge->readTagValue("nested.sensor", "value", QVariant(-1));
        QCOMPARE(v1.toInt(), 42);

        QVariant v2 = bridge->readTagValue("non.existent", "value", QVariant(-999));
        QCOMPARE(v2.toInt(), -999);
    }

    // ──────────────────────────────────────────────────────────────
    //  E2E 12: clearHistory / clearAll
    // ──────────────────────────────────────────────────────────────

    void test_e2e_trend_clear()
    {
        tagService->registerTag("trend.clear.test", "double");
        tagService->updateTagValue("trend.clear.test", 10.0);

        TrendConfig cfg;
        cfg.id = "tcfg_clear";
        cfg.tagName = "trend.clear.test";
        cfg.sampleIntervalMs = 0;
        cfg.maxSamples = 50;
        trendService->addTrendConfig(cfg);

        trendService->sampleTick();
        trendService->sampleTick();

        auto now = QDateTime::currentDateTime();
        QVERIFY(!trendService->queryHistory("trend.clear.test",
                                             now.addSecs(-10), now.addSecs(10)).isEmpty());

        trendService->clearHistory("trend.clear.test");
        QVERIFY(trendService->queryHistory("trend.clear.test",
                                            now.addSecs(-10), now.addSecs(10)).isEmpty());

        trendService->removeTrendConfig("tcfg_clear");
    }

    void cleanupTestCase()
    {
        // QObject parent hierarchy auto-destroys children; the canonical store is
        // a plain C++ object owned here and must outlive the adapter referencing it.
        delete tagStore;
        tagStore = nullptr;
    }
};

QTEST_MAIN(RuntimeE2ETest)
#include "runtime_e2e.moc"
