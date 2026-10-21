#include <QTest>
#include <QObject>
#include <QSignalSpy>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/impl/alarmservice.h"

class TestAlarmService : public QObject
{
    Q_OBJECT

private:
    huayan::tagstore::InMemoryTagStore *m_tagStore = nullptr;
    TagServiceAdapter *m_tagService = nullptr;
    AlarmService *m_alarmService = nullptr;

private slots:
    void initTestCase()
    {
        m_tagStore = new huayan::tagstore::InMemoryTagStore();
        m_tagService = new TagServiceAdapter(*m_tagStore, *m_tagStore, this);
        m_alarmService = new AlarmService(m_tagService, this);
    }

    void cleanupTestCase()
    {
        m_alarmService = nullptr;
        delete m_tagService;
        delete m_tagStore;
        m_tagService = nullptr;
        m_tagStore = nullptr;
    }

    void init()
    {
        m_tagService->registerTag(QStringLiteral("tank.pressure"), QStringLiteral("double"));
        m_tagService->registerTag(QStringLiteral("tank.temperature"), QStringLiteral("double"));
        m_tagService->registerTag(QStringLiteral("motor.current"), QStringLiteral("double"));
        m_tagService->registerTag(QStringLiteral("motor.speed"), QStringLiteral("double"));
        m_tagService->registerTag(QStringLiteral("device.status"), QStringLiteral("double"));
        m_tagService->registerTag(QStringLiteral("alarm.text"), QStringLiteral("string"));
        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 50.0);
        m_tagService->updateTagValue(QStringLiteral("tank.temperature"), 100.0);
        m_tagService->updateTagValue(QStringLiteral("motor.current"), 5.0);
        m_tagService->updateTagValue(QStringLiteral("motor.speed"), 0.0);
        m_tagService->updateTagValue(QStringLiteral("device.status"), 0.0);
        m_tagService->updateTagValue(QStringLiteral("alarm.text"), QStringLiteral(""));
    }

    void cleanup()
    {
        // 移除所有规则
        const auto rules = m_alarmService->alarmRules();
        for (const auto &r : rules) {
            m_alarmService->removeAlarmRule(r.id);
        }
        // 清除所有活跃告警
        const auto active = m_alarmService->activeAlarms();
        for (const auto &a : active) {
            m_alarmService->clearAlarm(a.id);
        }
    }

    // ── 合法状态转换 ─────────────────────────────────────

    void testInactiveToActiveToAcknowledgedToInactive()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);
        QSignalSpy ackedSpy(m_alarmService, &AlarmService::alarmAcknowledged);
        QSignalSpy clearedSpy(m_alarmService, &AlarmService::alarmCleared);
        QSignalSpy stateSpy(m_alarmService, &AlarmService::alarmStateChanged);

        // 注册规则：tagValue > 80 触发告警
        AlarmRule rule;
        rule.id = QStringLiteral("rule_pressure_high");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 80.0;
        rule.priority = AlarmPriority::High;
        rule.message = QStringLiteral("压力过高");
        rule.enabled = true;
        rule.hysteresis = 5.0;
        m_alarmService->addAlarmRule(rule);

        // 初始无告警
        QCOMPARE(m_alarmService->activeAlarms().size(), 0);

        // Inactive → Active: 值从 50 升到 90 (>80)
        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 90.0);

        QCOMPARE(m_alarmService->activeAlarms().size(), 1);
        QCOMPARE(triggeredSpy.count(), 1);
        QCOMPARE(stateSpy.count(), 1);

        const AlarmEvent activeEvent = m_alarmService->activeAlarms().first();
        QCOMPARE(activeEvent.state, AlarmState::Active);
        QCOMPARE(activeEvent.tagName, QStringLiteral("tank.pressure"));
        QCOMPARE(activeEvent.condition, QStringLiteral(">"));
        QCOMPARE(activeEvent.priority, QStringLiteral("high"));

        const QString eventId = activeEvent.id;

        // Active → Acknowledged
        m_alarmService->acknowledgeAlarm(eventId);

        QCOMPARE(ackedSpy.count(), 1);
        QCOMPARE(stateSpy.count(), 2);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);
        QCOMPARE(m_alarmService->activeAlarms().first().state, AlarmState::Acknowledged);

        // Acknowledged → Inactive: 主动清除
        m_alarmService->clearAlarm(eventId);

        QCOMPARE(clearedSpy.count(), 1);
        QCOMPARE(stateSpy.count(), 3);
        QCOMPARE(m_alarmService->activeAlarms().size(), 0);
    }

    void testActiveToInactiveByAutoClear()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);
        QSignalSpy clearedSpy(m_alarmService, &AlarmService::alarmCleared);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_temp_high");
        rule.tagName = QStringLiteral("tank.temperature");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 150.0;
        rule.priority = AlarmPriority::Medium;
        rule.message = QStringLiteral("温度过高");
        rule.enabled = true;
        rule.hysteresis = 10.0;
        m_alarmService->addAlarmRule(rule);

        // Inactive → Active: 值从 100 升到 200
        m_tagService->updateTagValue(QStringLiteral("tank.temperature"), 200.0);
        QCOMPARE(triggeredSpy.count(), 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);

        // 值降到 145: 条件不再满足 (145 < 150)，但未回落到 150-10=140 → hysteresis 保持活跃
        m_tagService->updateTagValue(QStringLiteral("tank.temperature"), 145.0);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);

        // 值降到 140 (<= 150 - 10 = 140) → auto clear
        m_tagService->updateTagValue(QStringLiteral("tank.temperature"), 140.0);
        QCOMPARE(clearedSpy.count(), 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 0);
    }

    // ── 非法转换拒绝 ─────────────────────────────────────

    void testAcknowledgeInvalidAlarmId()
    {
        QSignalSpy ackedSpy(m_alarmService, &AlarmService::alarmAcknowledged);

        // 确认不存在的告警
        m_alarmService->acknowledgeAlarm(QStringLiteral("nonexistent"));
        QCOMPARE(ackedSpy.count(), 0); // 不应触发信号
    }

    void testAcknowledgeInactiveAlarm()
    {
        QSignalSpy ackedSpy(m_alarmService, &AlarmService::alarmAcknowledged);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_motor");
        rule.tagName = QStringLiteral("motor.current");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 10.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        // 触发告警 —→ Active
        m_tagService->updateTagValue(QStringLiteral("motor.current"), 15.0);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);

        auto active = m_alarmService->activeAlarms();
        const QString eventId = active.first().id;

        // 确认 —→ Acknowledged
        m_alarmService->acknowledgeAlarm(eventId);
        QCOMPARE(ackedSpy.count(), 1);

        // 重复确认同一告警 —→ 非法，应拒绝
        m_alarmService->acknowledgeAlarm(eventId);
        QCOMPARE(ackedSpy.count(), 1); // 不应增加
    }

    void testClearAlarmInvalidId()
    {
        QSignalSpy clearedSpy(m_alarmService, &AlarmService::alarmCleared);

        m_alarmService->clearAlarm(QStringLiteral("nonexistent"));
        QCOMPARE(clearedSpy.count(), 0);
    }

    // ── 回差 (Hysteresis) ─────────────────────────────────

    void testHysteresisPreventsFlapping()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);
        QSignalSpy clearedSpy(m_alarmService, &AlarmService::alarmCleared);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_hysteresis");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 100.0;
        rule.hysteresis = 10.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        // 触发
        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 110.0);
        QCOMPARE(triggeredSpy.count(), 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);

        // 降到 95: 已低于阈值但未到 100-10=90 → hysteresis 保持活跃
        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 95.0);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);
        QCOMPARE(clearedSpy.count(), 0);

        // 降到 90 (threshold - hysteresis): auto clear
        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 90.0);
        QCOMPARE(clearedSpy.count(), 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 0);
    }

    // ── 多种告警条件 ─────────────────────────────────────

    void testLessThanCondition()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_pressure_low");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::LessThan;
        rule.threshold = 30.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 20.0);
        QCOMPARE(triggeredSpy.count(), 1);
        QVERIFY(m_alarmService->activeAlarms().first().condition == QStringLiteral("<"));
    }

    void testEqualCondition()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_equal");
        rule.tagName = QStringLiteral("tank.temperature");
        rule.condition = AlarmCondition::Equal;
        rule.threshold = 100.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("tank.temperature"), 100.0);
        QCOMPARE(triggeredSpy.count(), 1);
        QVERIFY(m_alarmService->activeAlarms().first().condition == QStringLiteral("=="));
    }

    void testNotEqualCondition()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_not_equal");
        rule.tagName = QStringLiteral("motor.current");
        rule.condition = AlarmCondition::NotEqual;
        rule.threshold = 5.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("motor.current"), 6.0);
        QCOMPARE(triggeredSpy.count(), 1);
    }

    void testGreaterOrEqualCondition()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_ge");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::GreaterOrEqual;
        rule.threshold = 50.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 50.0);
        QCOMPARE(triggeredSpy.count(), 1);
    }

    void testLessOrEqualCondition()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_le");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::LessOrEqual;
        rule.threshold = 50.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 50.0);
        QCOMPARE(triggeredSpy.count(), 1);
    }

    // ── 规则管理 ─────────────────────────────────────────

    void testAddRemoveRules()
    {
        QCOMPARE(m_alarmService->alarmRules().size(), 0);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_1");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        QCOMPARE(m_alarmService->alarmRules().size(), 1);
        QCOMPARE(m_alarmService->alarmRules().first().id, QStringLiteral("rule_1"));

        m_alarmService->removeAlarmRule(QStringLiteral("rule_1"));
        QCOMPARE(m_alarmService->alarmRules().size(), 0);

        // 移除不存在的规则不崩溃
        m_alarmService->removeAlarmRule(QStringLiteral("nonexistent"));
    }

    void testAddMultipleRules()
    {
        QList<AlarmRule> rules;
        {
            AlarmRule r;
            r.id = QStringLiteral("r1");
            r.tagName = QStringLiteral("tank.pressure");
            r.enabled = true;
            rules.append(r);
        }
        {
            AlarmRule r;
            r.id = QStringLiteral("r2");
            r.tagName = QStringLiteral("tank.temperature");
            r.enabled = true;
            rules.append(r);
        }
        m_alarmService->addAlarmRules(rules);
        QCOMPARE(m_alarmService->alarmRules().size(), 2);
    }

    void testDisabledRuleDoesNotTrigger()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_disabled");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 60.0;
        rule.enabled = false; // 禁用
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 100.0);
        QCOMPARE(triggeredSpy.count(), 0);
    }

    // ── 多条规则同 tag ───────────────────────────────────

    void testMultipleRulesSameTag()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule low;
        low.id = QStringLiteral("r_low");
        low.tagName = QStringLiteral("tank.pressure");
        low.condition = AlarmCondition::LessThan;
        low.threshold = 30.0;
        low.enabled = true;
        m_alarmService->addAlarmRule(low);

        AlarmRule high;
        high.id = QStringLiteral("r_high");
        high.tagName = QStringLiteral("tank.pressure");
        high.condition = AlarmCondition::GreaterThan;
        high.threshold = 80.0;
        high.enabled = true;
        m_alarmService->addAlarmRule(high);

        // 值 = 90: high 规则触发
        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 90.0);
        QCOMPARE(triggeredSpy.count(), 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);

        // 值 = 20: high 规则满足清除条件→自动清除，low 规则触发→新告警
        // 最终 1 条活跃（low 告警）
        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 20.0);
        QCOMPARE(triggeredSpy.count(), 2);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);
    }

    // ── 告警历史 ─────────────────────────────────────────

    void testAlarmHistoryTracksAllEvents()
    {
        AlarmRule rule;
        rule.id = QStringLiteral("rule_history");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 80.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        // 记录基线，避免跨测试累积干扰
        const int baselineHistory = m_alarmService->alarmHistory().size();

        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 90.0);
        QCOMPARE(m_alarmService->alarmHistory().size(), baselineHistory + 1);

        const auto active = m_alarmService->activeAlarms();
        m_alarmService->clearAlarm(active.first().id);
        QCOMPARE(m_alarmService->alarmHistory().size(), baselineHistory + 2);
    }

    // ── 非数值 tag 不触发 ───────────────────────────────

    void testNonNumericTagIgnored()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        m_tagService->registerTag(QStringLiteral("alarm.message"), QStringLiteral("string"));

        AlarmRule rule;
        rule.id = QStringLiteral("rule_string");
        rule.tagName = QStringLiteral("alarm.message");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 0.0;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("alarm.message"), QStringLiteral("hello"));
        QCOMPARE(triggeredSpy.count(), 0);
    }

    // ── 告警优先级 ───────────────────────────────────────

    void testAlarmPriorityFields()
    {
        AlarmRule rule;
        rule.id = QStringLiteral("rule_priority");
        rule.tagName = QStringLiteral("tank.pressure");
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 60.0;
        rule.priority = AlarmPriority::Critical;
        rule.message = QStringLiteral("临界压力");
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        m_tagService->updateTagValue(QStringLiteral("tank.pressure"), 70.0);

        const auto active = m_alarmService->activeAlarms();
        QCOMPARE(active.size(), 1);
        QCOMPARE(active.first().priority, QStringLiteral("critical"));
        QCOMPARE(active.first().tagValue, 70.0);
        QCOMPARE(active.first().message, QStringLiteral("临界压力"));
    }
    // ── 变化率告警 ───────────────────────────────────────

    void testRateOfChangeAlarm()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);
        QSignalSpy clearedSpy(m_alarmService, &AlarmService::alarmCleared);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_roc");
        rule.tagName = QStringLiteral("motor.speed");
        rule.condition = AlarmCondition::RateOfChange;
        rule.rocThreshold = 5.0;
        rule.rocWindowMs = 2000;
        rule.priority = AlarmPriority::High;
        rule.message = QStringLiteral("转速变化过快");
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        // 3 次快速值变化: 0→10→21 (d/dt ≈ 5.5 > 5)
        m_tagService->updateTagValue(QStringLiteral("motor.speed"), 10.0);
        m_tagService->updateTagValue(QStringLiteral("motor.speed"), 21.0);

        // d/dt ≈ 5.5，应触发
        QVERIFY(triggeredSpy.count() >= 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);
        QVERIFY(m_alarmService->activeAlarms().first().condition == QStringLiteral("d/dt"));

        // 回落到起始值 → 窗口内 d/dt ≈ 0 → 应自动清除
        m_tagService->updateTagValue(QStringLiteral("motor.speed"), 10.0);
        m_tagService->updateTagValue(QStringLiteral("motor.speed"), 10.0);

        QVERIFY2(clearedSpy.count() >= 1,
                 qPrintable(QStringLiteral("expected auto-clear when d/dt=0, cleared=%1")
                            .arg(clearedSpy.count())));
    }

    // ── 位模式告警 ───────────────────────────────────────

    void testBitPatternAlarm()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);
        QSignalSpy clearedSpy(m_alarmService, &AlarmService::alarmCleared);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_bitpattern");
        rule.tagName = QStringLiteral("device.status");
        rule.condition = AlarmCondition::BitPattern;
        rule.bitMask = 0b0011; // bit 0 + bit 1
        rule.priority = AlarmPriority::High;
        rule.message = QStringLiteral("状态位异常");
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        // 0b0111 (7) & 0b0011 (3) == 0b0011 (3) → 触发
        m_tagService->updateTagValue(QStringLiteral("device.status"), 7);
        QCOMPARE(triggeredSpy.count(), 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 1);
        QVERIFY(m_alarmService->activeAlarms().first().condition == QStringLiteral("bitmask"));

        // 0b0100 (4) & 0b0011 (3) == 0b0000 (0) ≠ bitMask → 清除
        m_tagService->updateTagValue(QStringLiteral("device.status"), 4);
        QCOMPARE(clearedSpy.count(), 1);
        QCOMPARE(m_alarmService->activeAlarms().size(), 0);
    }

    void testBitPatternNonIntegerReturnsFalse()
    {
        QSignalSpy triggeredSpy(m_alarmService, &AlarmService::alarmTriggered);

        AlarmRule rule;
        rule.id = QStringLiteral("rule_bitpattern_string");
        rule.tagName = QStringLiteral("alarm.text");
        rule.condition = AlarmCondition::BitPattern;
        rule.bitMask = 0b0001;
        rule.enabled = true;
        m_alarmService->addAlarmRule(rule);

        // 字符串值无法转换为 double → onTagValueChanged 直接返回
        m_tagService->updateTagValue(QStringLiteral("alarm.text"), QStringLiteral("hello"));

        QCOMPARE(triggeredSpy.count(), 0);
        QCOMPARE(m_alarmService->activeAlarms().size(), 0);
    }
};

QTEST_MAIN(TestAlarmService)
#include "test_alarmservice.moc"
