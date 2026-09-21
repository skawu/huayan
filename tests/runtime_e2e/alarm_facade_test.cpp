// Huayan V0.5.x — 告警**混合外观**（`AlarmServiceFacade`）+ **同源适配器**（`LegacyAlarmPortAdapter`）
// 转发单测（`#2836` 片 b5-2；裁定 D89 / **D91-a=A**）
//
// 目的：证明"混合最小接线"的两个关键性质 ——
//   ① `AlarmServiceFacade::acknowledgeAlarm` **确实经应用层端口**（用测试替身计数/抄参数）；
//   ② 其余方法与 4 个信号**确实走既有** `AlarmService`（直通/转发，QML 契约不变）；
//   ③ `LegacyAlarmPortAdapter` 的端口语义映射正确（含 2 项**不支持**方法的显式行为）。
//
// 口径（按 D89「真实但不夸大」）：本载体端口覆盖率 = **1/7 QML 方法**（仅 `acknowledgeAlarm`）。
//
// ⚠️ 命名空间注意：`huayan::domain::runtime::AlarmEvent`（核心域）与
//   `huayan::runtime::alarm::AlarmEvent`（Qt/UI 面，含 Q_GADGET）**同名不同物**（D48 已登记）。
//   本测试一律用命名空间别名显式区分，避免 `using` 冲突。

#include "alarm/AlarmServiceFacade.h"
#include "alarm/LegacyAlarmPortAdapter.h"

#include <huayan/application/runtime/IRuntimeServices.h>

#include <QSignalSpy>
#include <QTest>

#include <optional>
#include <string>
#include <vector>

namespace dom = huayan::domain::runtime;            // 核心域（应用层端口）
namespace qta = huayan::runtime::alarm;             // Qt/UI 面（既有服务）

using huayan::adapters::alarm::LegacyAlarmPortAdapter;
using huayan::application::runtime::IAlarmService;
using qta::AlarmServiceFacade;
using ::AlarmService;  // 既有类仍在全局命名空间（见 LegacyAlarmPortAdapter.h 的命名空间事实说明）

namespace {

/// 测试替身：只记录端口调用（用于证明"经端口"），不触碰任何存储。
class FakeAlarmPort final : public IAlarmService
{
public:
    dom::AlarmEvent raiseAlarm(const dom::RuntimeAlarm& alarm) override
    {
        ++raiseCount;
        dom::AlarmEvent event;
        event.alarmId = alarm.alarmId;
        event.eventType = "raised";
        return event;
    }

    dom::AlarmEvent recoverAlarm(std::string_view alarmId, std::string_view) override
    {
        ++recoverCount;
        dom::AlarmEvent event;
        event.alarmId = std::string(alarmId);
        event.eventType = "recovered";
        return event;
    }

    dom::AlarmEvent acknowledgeAlarm(const dom::AlarmAck& ack) override
    {
        ++ackCount;
        lastAck = ack;
        dom::AlarmEvent event;
        event.alarmId = ack.alarmId;
        event.eventType = "acknowledged";
        event.m_operator = ack.acknowledgedBy;
        event.createdAt = ack.acknowledgedAt;
        return event;
    }

    void suppressAlarm(std::string_view, std::string_view) override { ++suppressCount; }

    std::optional<dom::AlarmState> getAlarmState(std::string_view) const override
    {
        return std::nullopt;
    }

    std::vector<dom::AlarmState> listActiveAlarms() const override { return {}; }

    int raiseCount = 0;
    int recoverCount = 0;
    int ackCount = 0;
    int suppressCount = 0;
    dom::AlarmAck lastAck{};
};

}  // namespace

class AlarmFacadeTest : public QObject
{
    Q_OBJECT

private slots:
    /// ★ 核心断言：`acknowledgeAlarm` **经端口**（端口收到 `AlarmAck{alarmId}`，且带秒级时间戳）。
    void acknowledge_goes_through_port()
    {
        AlarmService legacy(nullptr);
        FakeAlarmPort port;
        AlarmServiceFacade facade(port, legacy);

        QCOMPARE(port.ackCount, 0);
        facade.acknowledgeAlarm(QStringLiteral("alm-42"));
        QCOMPARE(port.ackCount, 1);
        QCOMPARE(QString::fromStdString(port.lastAck.alarmId), QStringLiteral("alm-42"));
        QVERIFY(port.lastAck.acknowledgedAt > 0);  // 外观补当前秒（秒基准，与项目一致）
    }

    /// 既有直通：未注册规则/无 tag 时列表为空，且这些方法**不触达端口**（证明"走既有"）。
    void legacy_methods_are_direct_and_do_not_touch_port()
    {
        AlarmService legacy(nullptr);
        FakeAlarmPort port;
        AlarmServiceFacade facade(port, legacy);

        QVERIFY(facade.activeAlarms().isEmpty());
        QVERIFY(facade.alarmHistory().isEmpty());
        QVERIFY(facade.alarmRules().isEmpty());
        facade.clearAlarm(QStringLiteral("nope"));
        facade.removeAlarmRule(QStringLiteral("nope"));
        facade.addAlarmRules({});
        QCOMPARE(port.ackCount + port.raiseCount + port.recoverCount + port.suppressCount, 0);
    }

    /// 4 个既有信号被**原样转发**（以 `alarmCleared` 为可触发样本；其余验证连接可用、不崩）。
    void legacy_signals_are_forwarded()
    {
        AlarmService legacy(nullptr);
        FakeAlarmPort port;
        AlarmServiceFacade facade(port, legacy);

        QSignalSpy clearedSpy(&facade, &AlarmServiceFacade::alarmCleared);
        QSignalSpy triggeredSpy(&facade, &AlarmServiceFacade::alarmTriggered);
        QVERIFY(clearedSpy.isValid());
        QVERIFY(triggeredSpy.isValid());

        emit legacy.alarmCleared(QStringLiteral("alm-1"));
        QCOMPARE(clearedSpy.count(), 1);
        QCOMPARE(clearedSpy.at(0).at(0).toString(), QStringLiteral("alm-1"));
    }

    /// 适配器：端口"支持"映射（含 `recover ↔ clear` 口径映射、`listActiveAlarms` 投影）。
    void adapter_supported_mappings()
    {
        AlarmService legacy(nullptr);
        LegacyAlarmPortAdapter adapter(legacy);

        QVERIFY(adapter.listActiveAlarms().empty());
        QVERIFY(!adapter.getAlarmState("none").has_value());

        dom::AlarmAck ack;
        ack.alarmId = "alm-1";
        ack.acknowledgedBy = "op-1";
        const auto acknowledged = adapter.acknowledgeAlarm(ack);
        QCOMPARE(QString::fromStdString(acknowledged.eventType), QStringLiteral("acknowledged"));
        QCOMPARE(QString::fromStdString(acknowledged.alarmId), QStringLiteral("alm-1"));
        QCOMPARE(QString::fromStdString(acknowledged.m_operator), QStringLiteral("op-1"));
        QCOMPARE(QString::fromStdString(acknowledged.eventId), QStringLiteral("alm-1@ack"));  // 合成 id（有损登记）
        QVERIFY(acknowledged.createdAt > 0);

        const auto recovered = adapter.recoverAlarm("alm-1", "op-2");
        QCOMPARE(QString::fromStdString(recovered.eventType), QStringLiteral("recovered"));
        QCOMPARE(QString::fromStdString(recovered.m_operator), QStringLiteral("op-2"));
    }

    /// 适配器：2 项**不支持**方法的显式行为（`suppress` 静默 no-op；`raise` 返回合成标记、**不伪造状态**）。
    void adapter_unsupported_methods_are_explicit()
    {
        AlarmService legacy(nullptr);
        LegacyAlarmPortAdapter adapter(legacy);

        adapter.suppressAlarm("alm-1", "op");  // 端口 void ⇒ 静默 no-op
        QVERIFY(adapter.listActiveAlarms().empty());

        dom::RuntimeAlarm alarm;
        alarm.alarmId = "alm-9";
        const auto raised = adapter.raiseAlarm(alarm);
        QCOMPARE(QString::fromStdString(raised.eventType), QStringLiteral("unsupported"));
        QCOMPARE(QString::fromStdString(raised.alarmId), QStringLiteral("alm-9"));
        QVERIFY(raised.eventId.empty());  // 不伪造事件 id
    }
};

QTEST_MAIN(AlarmFacadeTest)
#include "alarm_facade_test.moc"
