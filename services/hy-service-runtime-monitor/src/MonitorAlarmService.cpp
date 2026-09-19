/// Huayan V0.5.x — MonitorAlarmService 实现（`#2836` 片3）。
/// 语义映射与有损点见头文件；本文件只做端口 → 仓储的委托，不持有额外状态。

#include "MonitorAlarmService.h"

namespace huayan::infrastructure::runtime {

domain::runtime::AlarmEvent MonitorAlarmService::recordLifecycle(
    std::string_view alarmId, std::string_view eventType, std::string_view by)
{
    domain::runtime::AlarmEvent evt;
    evt.alarmId   = std::string(alarmId);
    evt.eventType = std::string(eventType);
    evt.m_operator = std::string(by);
    // `recordEvent` 负责生成 eventId、写入时间戳（秒基准 epoch），
    // 并按 eventType 推进状态：recovered ⇒ active=false、
    // acknowledged ⇒ acknowledged=true、suppressed ⇒ suppressed=true。
    return m_repo.recordEvent(evt);
}

domain::runtime::AlarmEvent MonitorAlarmService::raiseAlarm(
    const domain::runtime::RuntimeAlarm& alarm)
{
    // 仓储在 `raiseAlarm` 内部已完成三件事：落库告警、初始化状态（active=true）、
    // 记录 `raised` 事件 ⇒ 此处只回传该事件，**不**重复 `recordEvent`（避免重复事件）。
    const domain::runtime::RuntimeAlarm raised = m_repo.raiseAlarm(alarm);

    if (auto evt = m_repo.latestEvent(raised.alarmId); evt.has_value()) {
        return *evt;
    }

    // 防御性分支：`raiseAlarm` 必然会写 `raised` 事件，正常路径不可达。
    domain::runtime::AlarmEvent fallback;
    fallback.eventId   = MonitorRepository::makeId("evt");
    fallback.alarmId   = raised.alarmId;
    fallback.eventType = "raised";
    return fallback;
}

domain::runtime::AlarmEvent MonitorAlarmService::recoverAlarm(
    std::string_view alarmId, std::string_view operator_)
{
    return recordLifecycle(alarmId, "recovered", operator_);
}

domain::runtime::AlarmEvent MonitorAlarmService::acknowledgeAlarm(
    const domain::runtime::AlarmAck& ack)
{
    // 注意：`ack.comment` 在核心 `AlarmEvent` 中无对应字段 ⇒ 不落地（见头文件有损点 1）。
    return recordLifecycle(ack.alarmId, "acknowledged", ack.acknowledgedBy);
}

void MonitorAlarmService::suppressAlarm(std::string_view alarmId, std::string_view operator_)
{
    (void)recordLifecycle(alarmId, "suppressed", operator_);
}

std::optional<domain::runtime::AlarmState> MonitorAlarmService::getAlarmState(
    std::string_view alarmId) const
{
    return m_repo.findAlarmState(alarmId);
}

std::vector<domain::runtime::AlarmState> MonitorAlarmService::listActiveAlarms() const
{
    return m_repo.listActiveAlarms("");
}

}  // namespace huayan::infrastructure::runtime
