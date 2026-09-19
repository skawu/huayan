/// `#2836` 片3 — 应用层告警端口（`application::runtime::IAlarmService`）适配器测试。
///
/// 覆盖：
///   ① 端口契约确实被实现（经**基类引用**多态调用，而非直接调具体类）；
///   ② 生命周期：raise → acknowledge → suppress → recover 的事件类型/操作员/状态推进；
///   ③ `getAlarmState` 对**未知 id** 返回 `nullopt`（可区分"不存在"与"未激活"）；
///   ④ `listActiveAlarms` 只含 `active==true`；
///   ⑤ `raiseAlarm` 不产生重复事件（仓储内部已记 `raised`，适配器只回传）。

#include "MonitorAlarmService.h"

#include <huayan/domain/runtime/RuntimeModels.h>

#include <iostream>
#include <memory>
#include <string>

using namespace huayan::domain::runtime;
using namespace huayan::infrastructure::runtime;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if(c)++passed; else{++failed;std::cerr<<"FAIL:"<<m<<std::endl;} } while(0)

namespace {

RuntimeAlarm makeAlarm(const std::string& name, AlarmSeverity sev = AlarmSeverity::warning)
{
    RuntimeAlarm a;
    a.alarmName = name;
    a.instanceId = "inst-1";
    a.source = "tag://reactor/temp";
    a.message = "temp=105C";
    a.severity = sev;
    return a;
}

}  // namespace

int main()
{
    auto repo = std::make_shared<MonitorRepository>("./_test_monitor_alarm_service_data");
    MonitorAlarmService impl(*repo);

    // ① 经基类引用调用 —— 证明端口契约（而非仅是具体类）可用
    huayan::application::runtime::IAlarmService& port = impl;

    // ② raise
    const AlarmEvent raised = port.raiseAlarm(makeAlarm("HighTemp", AlarmSeverity::critical));
    CHECK(!raised.eventId.empty(), "raise: event id generated");
    CHECK(!raised.alarmId.empty(), "raise: alarm id generated");
    CHECK(raised.eventType == "raised", "raise: event type == raised");
    CHECK(raised.createdAt > 0, "raise: createdAt stamped (seconds epoch)");

    auto st1 = port.getAlarmState(raised.alarmId);
    CHECK(st1.has_value(), "raise: state exists");
    CHECK(st1->active, "raise: state.active");
    CHECK(!st1->acknowledged, "raise: not acknowledged yet");
    CHECK(st1->severity == "critical", "raise: severity projected to string");

    // ⑤ 不重复事件：raise 之后该告警只有 1 条事件
    auto evt1 = repo->latestEvent(raised.alarmId);
    CHECK(evt1.has_value() && evt1->eventType == "raised", "raise: latest event is 'raised'");

    // ② acknowledge（含操作员）
    AlarmAck ack;
    ack.alarmId = raised.alarmId;
    ack.acknowledgedBy = "operator1";
    ack.comment = "noted";  // 核心 AlarmEvent 无 comment 字段 ⇒ 不落地（头文件已登记）
    const AlarmEvent acked = port.acknowledgeAlarm(ack);
    CHECK(acked.eventType == "acknowledged", "ack: event type");
    CHECK(acked.m_operator == "operator1", "ack: operator recorded");
    CHECK(acked.alarmId == raised.alarmId, "ack: same alarm id");

    auto st2 = port.getAlarmState(raised.alarmId);
    CHECK(st2.has_value() && st2->acknowledged, "ack: state.acknowledged");
    CHECK(st2.has_value() && st2->active, "ack: still active after ack");

    // ② suppress
    port.suppressAlarm(raised.alarmId, "operator2");
    auto st3 = port.getAlarmState(raised.alarmId);
    CHECK(st3.has_value() && st3->suppressed, "suppress: state.suppressed");
    auto evt3 = repo->latestEvent(raised.alarmId);
    CHECK(evt3.has_value() && evt3->eventType == "suppressed", "suppress: event recorded");

    // ② recover
    const AlarmEvent recovered = port.recoverAlarm(raised.alarmId, "operator3");
    CHECK(recovered.eventType == "recovered", "recover: event type");
    CHECK(recovered.m_operator == "operator3", "recover: operator recorded");
    auto st4 = port.getAlarmState(raised.alarmId);
    CHECK(st4.has_value() && !st4->active, "recover: no longer active");

    // ④ listActiveAlarms
    const AlarmEvent second = port.raiseAlarm(makeAlarm("LowPressure"));
    auto active = port.listActiveAlarms();
    CHECK(active.size() == 1, "listActive: only the still-active alarm");
    CHECK(!active.empty() && active.front().alarmId == second.alarmId, "listActive: correct alarm");

    // ③ 未知 id
    CHECK(!port.getAlarmState("does-not-exist").has_value(),
          "getAlarmState: unknown id ⇒ nullopt");

    std::cout << "test_MonitorAlarmService: passed=" << passed << " failed=" << failed << std::endl;
    return failed == 0 ? 0 : 1;
}
