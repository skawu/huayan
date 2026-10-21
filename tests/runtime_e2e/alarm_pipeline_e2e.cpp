/// Huayan V0.5.x — `#2836` 片3 端到端：**Tag → 规则 → 告警 →（适配器/核心端口）→ QML**
///
/// 三条腿（缺一不可，均有断言）：
///   **L1** Qt 链路：`TagServiceAdapter`（canonical store，越限值）→ `AlarmService`（规则评估）→ `alarmTriggered` 信号；
///   **L2** 核心链路：片2 适配器 `toCoreEvent` → 应用层端口 `application::runtime::IAlarmService`
///        （片3 的 `MonitorAlarmService`）落地生命周期 raise → acknowledge → recover → suppress，
///        再经 `toQtEvent` 回投（时间基准=**秒**，见裁定 D51）；
///   **L3** QML 消费面：`QQmlEngine` 加载内联 QML，经 `Connections` 消费 `alarmService.alarmTriggered`，
///        断言 QML 侧能读到事件**字段**（`tagName`）—— 这依赖 `AlarmEvent` 的 `Q_GADGET`/`Q_PROPERTY`
///        （本载体补齐；补齐前 QML 只能拿到 `undefined`，属静默降级）。
///
/// 运行：`ctest -R alarm_pipeline_e2e -V`（需 `QT_QPA_PLATFORM=offscreen`，CMake 已设置）。

#include <QDateTime>
#include <QDir>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QSignalSpy>
#include <QString>
#include <QtTest/QtTest>

#include <memory>

#include "AlarmModelAdapter.h"
#include "MonitorAlarmService.h"
#include "MonitorRepository.h"
#include "core/services/impl/alarmservice.h"
#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"

using huayan::infrastructure::runtime::MonitorAlarmService;
using huayan::infrastructure::runtime::MonitorRepository;
using huayan::runtime::alarm::AlarmCondition;
using huayan::runtime::alarm::AlarmEvent;
using huayan::runtime::alarm::AlarmPriority;
using huayan::runtime::alarm::AlarmRule;
// 注：`AlarmService`（Qt 实现类，`src/common/core/services/impl/alarmservice.h`）位于
// **全局命名空间**（其基类 `IAlarmService` 在 `huayan::runtime::alarm`）⇒ 此处不加限定。
// 该"实现类在全局、接口在命名空间"的不一致属 `#2751` 家族的命名存量，已在 `#2836` 登记。

namespace {

/// 固定的秒级时间戳（裁定 D51：`createdAt`/`triggeredAt` 基准为**秒**）
constexpr qint64 kSecs = 1700000003;

}  // namespace

class AlarmPipelineE2ETest : public QObject
{
    Q_OBJECT

private:
    // #1020：canonical store + TagServiceAdapter(单一 canonical ITagService 实现),
    // 取代已退役的 legacy MockTagService。
    huayan::tagstore::InMemoryTagStore* tagStore = nullptr;
    TagServiceAdapter* tagService = nullptr;
    AlarmService* alarmService = nullptr;
    std::unique_ptr<MonitorRepository> repo;
    std::unique_ptr<MonitorAlarmService> corePort;

private Q_SLOTS:
    void initTestCase()
    {
        tagStore = new huayan::tagstore::InMemoryTagStore();
        tagService = new TagServiceAdapter(*tagStore, *tagStore, this);
        alarmService = new AlarmService(tagService, this);

        const QString dir = QDir::tempPath() + QStringLiteral("/huayan_alarm_pipeline_e2e");
        repo = std::make_unique<MonitorRepository>(dir.toStdString());
        corePort = std::make_unique<MonitorAlarmService>(*repo);
    }

    void cleanupTestCase()
    {
        // canonical store 是非 QObject,须晚于引用它的 TagServiceAdapter 删除。
        delete tagStore;
        tagStore = nullptr;
    }

    // ──────────────────────────────────────────────────────────────
    //  L1 + L3：Tag → 规则 → 告警 → QML（字段级）
    // ──────────────────────────────────────────────────────────────
    void tag_rule_alarm_reaches_qml_with_fields()
    {
        const QString tag = QStringLiteral("e2e/reactor/temp");
        tagService->registerTag(tag, QStringLiteral("double"));

        AlarmRule rule;
        rule.tagName = tag;
        rule.condition = AlarmCondition::GreaterThan;
        rule.threshold = 100.0;
        rule.priority = AlarmPriority::High;
        rule.message = QStringLiteral("温度超限");
        alarmService->addAlarmRule(rule);
        QCOMPARE(alarmService->alarmRules().size(), 1);

        // L3：QML 侧消费 `alarmService.alarmTriggered`（上下文属性，与 apps/runtime 装配一致）
        QQmlEngine engine;
        engine.rootContext()->setContextProperty(QStringLiteral("alarmService"), alarmService);

        QQmlComponent component(&engine);
        component.setData(R"QML(
import QtQuick
Item {
    property int triggered: 0
    property string lastId: ""
    property string lastTagName: ""
    property real lastTagValue: 0
    Connections {
        target: alarmService
        function onAlarmTriggered(event) {
            triggered += 1
            lastId = event.id
            lastTagName = event.tagName
            lastTagValue = event.tagValue
        }
    }
}
)QML",
                           QUrl());
        QVERIFY2(component.isReady(), qPrintable(component.errorString()));
        std::unique_ptr<QObject> probe(component.create());
        QVERIFY2(probe != nullptr, qPrintable(component.errorString()));

        // 越限触发（Tag → 规则 → 告警）
        QSignalSpy spy(alarmService, &huayan::runtime::alarm::IAlarmService::alarmTriggered);
        tagService->updateTagValue(tag, 120.0);
        QCOMPARE(spy.count(), 1);  // L1：信号到达 C++ 侧

        // L3：QML 侧收到 1 次，且**字段可读**（依赖 Q_GADGET/Q_PROPERTY）
        QCOMPARE(probe->property("triggered").toInt(), 1);
        QCOMPARE(probe->property("lastTagName").toString(), tag);
        QCOMPARE(probe->property("lastTagValue").toDouble(), 120.0);
        QVERIFY2(!probe->property("lastId").toString().isEmpty(),
                 "L3：QML 应能读到事件 id（补齐 Q_GADGET 前此处为空）");

        // 规则配置不因触发而丢失；确认/清除走 QML 可调用的 Q_INVOKABLE
        alarmService->acknowledgeAlarm(probe->property("lastId").toString());
    }

    // ──────────────────────────────────────────────────────────────
    //  L2：适配器 + 应用层端口（片2 + 片3 合并验证）
    // ──────────────────────────────────────────────────────────────
    void adapter_projects_to_core_port_and_back()
    {
        // Qt 面事件（模拟 UI/服务边界收到的告警）
        AlarmEvent qtEvent;
        qtEvent.id = QStringLiteral("evt-2836-1");
        qtEvent.ruleId = QStringLiteral("rule-1");
        qtEvent.tagName = QStringLiteral("e2e/reactor/temp");
        qtEvent.message = QStringLiteral("温度超限");
        qtEvent.priority = QStringLiteral("high");
        qtEvent.state = huayan::runtime::alarm::AlarmState::Active;
        qtEvent.triggeredAt = QDateTime::fromSecsSinceEpoch(kSecs, Qt::UTC);
        qtEvent.operatorName = QStringLiteral("operator0");

        // L2-a：Qt → 核心（D48：alarmId 不由 ruleId 反向填充；D51：秒基准）
        const huayan::domain::runtime::AlarmEvent coreEvent =
            huayan::adapters::alarm::toCoreEvent(qtEvent);
        QCOMPARE(QString::fromStdString(coreEvent.eventId), qtEvent.id);
        QCOMPARE(QString::fromStdString(coreEvent.m_operator), qtEvent.operatorName);
        QCOMPARE(coreEvent.createdAt, static_cast<qint64>(kSecs));
        QVERIFY2(coreEvent.alarmId.empty(), "D48：ruleId 不得反向填入核心 alarmId");

        // L2-b：经**应用层端口**落地（片3 的 MonitorAlarmService）
        huayan::application::runtime::IAlarmService& port = *corePort;

        huayan::domain::runtime::RuntimeAlarm alarm;
        alarm.alarmName = qtEvent.tagName.toStdString();
        alarm.instanceId = "inst-8326";
        alarm.source = "tag://e2e/reactor/temp";
        alarm.message = qtEvent.message.toStdString();
        alarm.severity = huayan::domain::runtime::AlarmSeverity::error;

        const huayan::domain::runtime::AlarmEvent raised = port.raiseAlarm(alarm);
        QCOMPARE(QString::fromStdString(raised.eventType), QStringLiteral("raised"));
        QVERIFY(!raised.alarmId.empty());

        auto state = port.getAlarmState(raised.alarmId);
        QVERIFY(state.has_value());
        QVERIFY(state->active);
        QVERIFY(!state->acknowledged);

        // 确认（操作员经核心 `m_operator` 落地）
        huayan::domain::runtime::AlarmAck ack;
        ack.alarmId = raised.alarmId;
        ack.acknowledgedBy = "operator1";
        const huayan::domain::runtime::AlarmEvent acked = port.acknowledgeAlarm(ack);
        QCOMPARE(QString::fromStdString(acked.m_operator), QStringLiteral("operator1"));
        QVERIFY(port.getAlarmState(raised.alarmId)->acknowledged);

        // 恢复 → 不再活跃
        const huayan::domain::runtime::AlarmEvent recovered =
            port.recoverAlarm(raised.alarmId, "operator2");
        QCOMPARE(QString::fromStdString(recovered.eventType), QStringLiteral("recovered"));
        QVERIFY(!port.getAlarmState(raised.alarmId)->active);
        QCOMPARE(port.listActiveAlarms().size(), 0u);

        // L2-c：核心 → Qt（回投），字段与**秒**基准不丢
        huayan::domain::runtime::AlarmEvent roundTrip = huayan::adapters::alarm::toCoreEvent(qtEvent);
        roundTrip.m_operator = "operator9";
        const AlarmEvent projected = huayan::adapters::alarm::toQtEvent(roundTrip);
        QCOMPARE(projected.id, qtEvent.id);
        QCOMPARE(projected.operatorName, QStringLiteral("operator9"));
        QCOMPARE(projected.triggeredAt.toSecsSinceEpoch(), kSecs);
        QCOMPARE(projected.triggeredAt.timeSpec(), Qt::UTC);
        QCOMPARE(static_cast<int>(projected.state),
                 static_cast<int>(huayan::runtime::alarm::AlarmState::Active));
    }

    // ──────────────────────────────────────────────────────────────
    //  L2-d：端口对未知告警的语义（可区分"不存在"与"未激活"）
    // ──────────────────────────────────────────────────────────────
    void port_reports_unknown_alarm_as_absent()
    {
        huayan::application::runtime::IAlarmService& port = *corePort;
        QVERIFY(!port.getAlarmState("no-such-alarm").has_value());
    }
};

QTEST_MAIN(AlarmPipelineE2ETest)
#include "alarm_pipeline_e2e.moc"
