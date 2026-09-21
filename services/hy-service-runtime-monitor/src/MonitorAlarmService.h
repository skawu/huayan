#pragma once
/// Huayan V0.5.x — 运行监控告警**端口适配器**（`#2836` 片3）
///
/// 角色：把 `huayan::infrastructure::runtime::MonitorRepository`（进程内告警存储）
///       适配为**应用层端口** `huayan::application::runtime::IAlarmService`，
///       使服务侧/应用侧可以只依赖端口，而不依赖具体的仓储实现。
///
/// 为什么取"显式适配"而非"让仓储直接实现端口"（片3 的两种落地之一）：
///   - 语义不一致：仓储面向"事件流水 + 状态"，`raiseAlarm → RuntimeAlarm`、
///     `getAlarmState → 值`；端口面向"操作即返回事件"，`raiseAlarm → AlarmEvent`、
///     `getAlarmState → optional`；
///   - 层次一致：仓储属 infrastructure、端口属 application。让仓储 `: public IAlarmService`
///     会把应用层语义下沉到基础设施层（层次倒置）；适配器保持依赖方向
///     `application（端口）← infrastructure（适配器）→ repository`。
///
/// 端口方法 → 落地实现：
/// | 端口 | 落地 |
/// |---|---|
/// | `raiseAlarm(RuntimeAlarm) → AlarmEvent` | `repo.raiseAlarm()`（内部已记 `raised` 事件）→ 回传 `repo.latestEvent()` |
/// | `recoverAlarm(alarmId, op) → AlarmEvent` | `repo.recordEvent({…, "recovered", op, …})` |
/// | `acknowledgeAlarm(AlarmAck) → AlarmEvent` | `repo.recordEvent({…, "acknowledged", ack.acknowledgedBy, …})` |
/// | `suppressAlarm(alarmId, op)` | `repo.recordEvent({…, "suppressed", op, …})` |
/// | `getAlarmState(alarmId) → optional` | `repo.findAlarmState()`（可区分"不存在"与"未激活"） |
/// | `listActiveAlarms() → vector<AlarmState>` | `repo.listActiveAlarms("")` |
///
/// 已登记的**有损点**（显式、不静默）：
///   1. `AlarmAck::comment` / `AlarmAck::acknowledgedAt` 在核心 `AlarmEvent` 中**无对应字段**
///      ⇒ 本适配器不落地（`MonitorRepository::acknowledge()` 的同名 `comment` 参数同样未被使用，
///      属既有事实）；如需审计化 comment，须先扩展核心 `AlarmEvent`（另开载体）。
///   2. `RuntimeAlarm` 无"操作员"字段 ⇒ `raiseAlarm` 记录的 `raised` 事件 `m_operator` 为空串。
///   3. 对**未知 alarmId** 调用 `recoverAlarm`/`suppressAlarm` 仍会写入事件（保留审计线索而非静默丢弃）；
///      需要"存在性校验"的调用方可先调 `getAlarmState()`。
///
/// 线程：本类无状态、仅持仓储引用；线程安全由 `MonitorRepository` 的内部互斥量保证。

#include <huayan/application/runtime/IRuntimeServices.h>

#include <optional>
#include <string_view>
#include <vector>

#include "MonitorRepository.h"

namespace huayan::infrastructure::runtime {

/// 应用层告警端口的运行监控实现（`MonitorRepository` 适配器）。
class MonitorAlarmService final : public application::runtime::IAlarmService
{
public:
    explicit MonitorAlarmService(MonitorRepository& repository) noexcept
        : m_repo(repository) {}

    [[nodiscard]] domain::runtime::AlarmEvent raiseAlarm(
        const domain::runtime::RuntimeAlarm& alarm) override;

    [[nodiscard]] domain::runtime::AlarmEvent recoverAlarm(
        std::string_view alarmId, std::string_view operator_) override;

    [[nodiscard]] domain::runtime::AlarmEvent acknowledgeAlarm(
        const domain::runtime::AlarmAck& ack) override;

    void suppressAlarm(std::string_view alarmId, std::string_view operator_) override;

    [[nodiscard]] std::optional<domain::runtime::AlarmState> getAlarmState(
        std::string_view alarmId) const override;

    [[nodiscard]] std::vector<domain::runtime::AlarmState> listActiveAlarms() const override;

private:
    /// 记录一个"操作型"事件（recovered / acknowledged / suppressed）并返回它。
    /// 事件 id 与时间戳由 `MonitorRepository::recordEvent` 生成。
    [[nodiscard]] domain::runtime::AlarmEvent recordLifecycle(
        std::string_view alarmId, std::string_view eventType, std::string_view by);

    MonitorRepository& m_repo;
};

}  // namespace huayan::infrastructure::runtime
