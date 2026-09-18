/// test_alarmmodeladapter.cpp — #2836 片2：告警模型适配器口径测试
///
/// 断言对象（裁定 D48 / D49 / D50 + 实证修正）：
///   ① 1:1 映射：`eventId↔id`、`m_operator↔operatorName`；
///   ② 时间基准：`createdAt`(int64, **秒**) ↔ `triggeredAt`(QDateTime, UTC)；
///   ③ 状态表：raised→Active / acknowledged→Acknowledged / recovered→Inactive
///      / suppressed→Inactive【有损，待定】/ 未知→Inactive；逆映射确定性；
///   ④ **D48 有损字段**：`alarmId` ↔ `ruleId` **双向都不映射**（留空）；
///   ⑤ Qt 独有快照字段不由适配器伪造（单向投影，由调用方补齐）；
///   ⑥ 健壮性：非法 `triggeredAt` ⇒ 核心 `createdAt = 0`。
#include <QtTest/QtTest>

#include <QDateTime>
#include <QString>

#include <string>

#include "AlarmModelAdapter.h"

using huayan::adapters::alarm::toCoreEvent;
using huayan::adapters::alarm::toCoreEventType;
using huayan::adapters::alarm::toQtEvent;
using huayan::adapters::alarm::toQtState;

namespace {

constexpr std::int64_t kSecs = 1700000003; ///< 固定秒级时间戳（实证基准：秒）

huayan::domain::runtime::AlarmEvent coreSample()
{
    huayan::domain::runtime::AlarmEvent core;
    core.eventId = "e1";
    core.alarmId = "a1";
    core.eventType = "raised";
    core.m_operator = "alice";
    core.createdAt = kSecs;
    return core;
}

} // namespace

class AlarmModelAdapterTest : public QObject
{
    Q_OBJECT

private slots:
    /// ① + ② + ⑤：正向映射的 1:1 字段、时间基准与"不伪造快照"
    void forward_maps_identity_operator_and_time()
    {
        const huayan::runtime::alarm::AlarmEvent qt = toQtEvent(coreSample());

        QCOMPARE(qt.id, QStringLiteral("e1"));
        QCOMPARE(qt.operatorName, QStringLiteral("alice"));
        QCOMPARE(qt.triggeredAt.toSecsSinceEpoch(), static_cast<qint64>(kSecs));
        QCOMPARE(qt.triggeredAt.timeSpec(), Qt::UTC);
        QCOMPARE(static_cast<int>(qt.state),
                 static_cast<int>(huayan::runtime::alarm::AlarmState::Active));

        // ⑤ 单向投影：Qt 独有快照字段与 ruleId 均不由适配器填充
        QVERIFY(qt.ruleId.isEmpty());
        QVERIFY(qt.tagName.isEmpty());
        QVERIFY(qt.message.isEmpty());
        QCOMPARE(qt.tagValue, 0.0);
        QVERIFY(!qt.acknowledgedAt.isValid());
        QVERIFY(!qt.clearedAt.isValid());
    }

    /// ③ 状态映射表（含 suppressed 的有损口径与未知取值）
    void state_mapping_table()
    {
        using huayan::runtime::alarm::AlarmState;
        QCOMPARE(static_cast<int>(toQtState("raised")), static_cast<int>(AlarmState::Active));
        QCOMPARE(static_cast<int>(toQtState("acknowledged")),
                 static_cast<int>(AlarmState::Acknowledged));
        QCOMPARE(static_cast<int>(toQtState("recovered")), static_cast<int>(AlarmState::Inactive));
        // suppressed：Qt 无抑制态 ⇒ 有损落为 Inactive（D48/D49 记为待定）
        QCOMPARE(static_cast<int>(toQtState("suppressed")), static_cast<int>(AlarmState::Inactive));
        QCOMPARE(static_cast<int>(toQtState("unknown-type")), static_cast<int>(AlarmState::Inactive));

        // 逆映射是确定性的（Inactive → recovered）
        QCOMPARE(QString::fromStdString(toCoreEventType(AlarmState::Active)), QStringLiteral("raised"));
        QCOMPARE(QString::fromStdString(toCoreEventType(AlarmState::Acknowledged)),
                 QStringLiteral("acknowledged"));
        QCOMPARE(QString::fromStdString(toCoreEventType(AlarmState::Inactive)),
                 QStringLiteral("recovered"));
    }

    /// ④ D48：`alarmId` ↔ `ruleId` **双向都不映射**
    void d48_lossy_ruleId_not_mapped()
    {
        const huayan::runtime::alarm::AlarmEvent qt = toQtEvent(coreSample());
        QVERIFY2(qt.ruleId.isEmpty(),
                 "D48：核心 alarmId（告警实例）不得写入 Qt ruleId（规则）");

        huayan::runtime::alarm::AlarmEvent withRule;
        withRule.id = QStringLiteral("e9");
        withRule.ruleId = QStringLiteral("r7");
        const huayan::domain::runtime::AlarmEvent core = toCoreEvent(withRule);
        QVERIFY2(core.alarmId.empty(),
                 "D48：Qt ruleId 不得反向填充核心 alarmId");
    }

    /// ② + ③ 反向映射
    void reverse_maps_back()
    {
        huayan::runtime::alarm::AlarmEvent qt;
        qt.id = QStringLiteral("e2");
        qt.operatorName = QStringLiteral("bob");
        qt.triggeredAt = QDateTime::fromSecsSinceEpoch(1700000009, Qt::UTC);
        qt.state = huayan::runtime::alarm::AlarmState::Acknowledged;

        const huayan::domain::runtime::AlarmEvent core = toCoreEvent(qt);
        QCOMPARE(QString::fromStdString(core.eventId), QStringLiteral("e2"));
        QCOMPARE(QString::fromStdString(core.m_operator), QStringLiteral("bob"));
        QCOMPARE(core.createdAt, static_cast<std::int64_t>(1700000009));
        QCOMPARE(QString::fromStdString(core.eventType), QStringLiteral("acknowledged"));
    }

    /// ① 往返一致性（核心四字段）
    void round_trip_preserves_core_fields()
    {
        const huayan::domain::runtime::AlarmEvent src = coreSample();
        const huayan::domain::runtime::AlarmEvent back = toCoreEvent(toQtEvent(src));
        QCOMPARE(QString::fromStdString(back.eventId), QString::fromStdString(src.eventId));
        QCOMPARE(QString::fromStdString(back.m_operator), QString::fromStdString(src.m_operator));
        QCOMPARE(back.createdAt, src.createdAt);
        QCOMPARE(QString::fromStdString(back.eventType), QString::fromStdString(src.eventType));
    }

    /// ⑥ 健壮性：非法时间 ⇒ 0（不写入 ≥1970 之外的哨兵值）
    void invalid_timestamp_maps_to_zero()
    {
        huayan::runtime::alarm::AlarmEvent qt;
        qt.id = QStringLiteral("e3");
        QVERIFY(!qt.triggeredAt.isValid());
        QCOMPARE(toCoreEvent(qt).createdAt, static_cast<std::int64_t>(0));
    }
};

QTEST_MAIN(AlarmModelAdapterTest)
#include "test_alarmmodeladapter.moc"
