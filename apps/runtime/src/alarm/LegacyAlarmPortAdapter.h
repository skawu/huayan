#pragma once
/// Huayan V0.5.x — 既有 Qt 告警服务 → **应用层告警端口**适配器（`#2836` 片 b5-2；裁定 D89 / D91-a=A）
///
/// 角色：把 `apps/runtime` 既有的 `huayan::AlarmService`（QML 面存储的**唯一所有者**）
///       适配为**应用层端口** `huayan::application::runtime::IAlarmService`，供
///       `AlarmServiceFacade` 以"经端口"方式调用 `acknowledgeAlarm`。
///
/// ⚠️ **为什么必须有本适配器**（而非直接用 `MonitorAlarmService`）：
///   `MonitorAlarmService` 背后是 `MonitorRepository`（**另一个独立存储**）。若把 QML 的
///   `acknowledgeAlarm` 指向它，则"确认"写入 A 存储、而 QML 的 `activeAlarms()` 从 B 存储读
///   ⇒ **点击确认后告警不会消失**（分离存储缺陷）。本适配器包的是**既有 AlarmService 本体**，
///   保证「确认」与「读列表」**同源**。
///
/// ── 逐方法映射与有损点（按 D89「真实但不夸大」）──────────────────────
/// | 端口方法 | 映射 | 状态 |
/// |---|---|---|
/// | `acknowledgeAlarm(AlarmAck)` | `legacy.acknowledgeAlarm(alarmId)` → 合成 `AlarmEvent{eventType="acknowledged"}` | **支持** ✅ |
/// | `listActiveAlarms()` | `legacy.activeAlarms()` → `AlarmState{alarmId←id, active=true, acknowledged←state==Acknowledged, severity←priority, lastEventAt←triggeredAt 秒}` | **支持** ✅（**有损**：无 tagName/threshold/message ⇒ 不足以支撑 UI 列表） |
/// | `getAlarmState(alarmId)` | 同上列表内查找；未命中 ⇒ `nullopt` | **支持** ✅ |
/// | `recoverAlarm(alarmId, operator_)` | `legacy.clearAlarm(alarmId)`（端口 `recover` ↔ 既有 `clear`）| **支持** ✅（口径映射，已登记） |
/// | `suppressAlarm(alarmId, operator_)` | — | **不支持**（既有 V1.1 明确不纳入抑制，见 `ialarmservice.h` 说明）⇒ **静默 no-op** |
/// | `raiseAlarm(RuntimeAlarm)` | — | **不支持**（既有除"规则触发"外无 raise 入口）⇒ 返回**合成标记事件**（`eventType="unsupported"`），**不伪造状态** |
///
/// 其他有损点：`AlarmEvent.eventId` 为**适配器合成**（形如 `<alarmId>@ack`），既有服务不返回事件 id；
/// `operator` 由端口入参透传进 `AlarmEvent.m_operator`，但**既有服务不落库**（无审计位点）。
///
/// 线程与所有权：非 QObject、无状态、可重入；`legacy` 为**非拥有引用**（生命周期由调用方保证）。

#include <huayan/application/runtime/IRuntimeServices.h>

#include "core/services/impl/alarmservice.h"

#include <chrono>
#include <optional>
#include <string>
#include <vector>

namespace huayan::adapters::alarm {

/// ⚠️ **命名空间事实（本载体取证，2026-09-19）**：既有 `AlarmService` 当前位于**全局命名空间**
/// （其依赖的 `AlarmRule`/`AlarmEvent`/`IAlarmService` 已收敛到 `huayan::runtime::alarm`，但
/// **`AlarmService` 本体未随之收敛** —— `#2835` global-ns 归零未覆盖该文件）。
/// 此处显式取全局符号并加注：将来该类入命名空间时，**只需改此处**（否则编译期即报错）。
using ::AlarmService;

class LegacyAlarmPortAdapter final : public application::runtime::IAlarmService
{
public:
    explicit LegacyAlarmPortAdapter(AlarmService& legacy) : m_legacy(legacy) {}

    // ── 不支持：既有服务无 raise 入口（不伪造状态，返回合成标记事件）──
    domain::runtime::AlarmEvent raiseAlarm(const domain::runtime::RuntimeAlarm& alarm) override
    {
        domain::runtime::AlarmEvent event;
        event.alarmId = alarm.alarmId;
        event.eventType = "unsupported";
        event.createdAt = nowSec();
        return event;
    }

    /// 端口 `recover` ↔ 既有 `clearAlarm`（口径映射；既有 V1.1 不区分 recover/clear）。
    domain::runtime::AlarmEvent recoverAlarm(std::string_view alarmId,
                                             std::string_view operator_) override
    {
        m_legacy.clearAlarm(QString::fromStdString(std::string(alarmId)));
        domain::runtime::AlarmEvent event;
        event.alarmId = std::string(alarmId);
        event.eventType = "recovered";
        event.m_operator = std::string(operator_);
        event.createdAt = nowSec();
        return event;
    }

    /// **本载体唯一被外观使用的端口方法**（D91-a=A）：确认写入**既有存储**（同源）。
    /// 有损：`AlarmAck.acknowledgedBy`/`comment`/`acknowledgedAt` 既有服务**无落库位点** ⇒ 不入库；
    /// 既有服务亦不返回事件 id ⇒ `eventId` 由适配器合成（`<alarmId>@ack`）。
    domain::runtime::AlarmEvent acknowledgeAlarm(const domain::runtime::AlarmAck& ack) override
    {
        m_legacy.acknowledgeAlarm(QString::fromStdString(ack.alarmId));
        domain::runtime::AlarmEvent event;
        event.eventId = ack.alarmId + "@ack";
        event.alarmId = ack.alarmId;
        event.eventType = "acknowledged";
        event.m_operator = ack.acknowledgedBy;
        event.createdAt = (ack.acknowledgedAt != 0) ? ack.acknowledgedAt : nowSec();
        return event;
    }

    /// **不支持**：既有 V1.1 明确不纳入告警抑制 ⇒ 静默 no-op（端口签名为 `void`）。
    void suppressAlarm(std::string_view alarmId, std::string_view operator_) override
    {
        (void)alarmId;
        (void)operator_;
    }

    std::optional<domain::runtime::AlarmState> getAlarmState(std::string_view alarmId) const override
    {
        for (const auto& state : listActiveAlarms()) {
            if (state.alarmId == alarmId) return state;
        }
        return std::nullopt;
    }

    /// 由既有 `activeAlarms()` 投影（**有损**：仅 `alarmId`/`acknowledged`/`severity`/`lastEventAt`）。
    std::vector<domain::runtime::AlarmState> listActiveAlarms() const override
    {
        std::vector<domain::runtime::AlarmState> out;
        const auto alarms = m_legacy.activeAlarms();
        out.reserve(static_cast<std::size_t>(alarms.size()));
        for (const auto& alarm : alarms) {
            domain::runtime::AlarmState state;
            state.alarmId = alarm.id.toStdString();
            state.active = true;
            state.acknowledged = (alarm.state == runtime::alarm::AlarmState::Acknowledged);
            state.suppressed = false;  // 既有 V1.1 无抑制
            state.severity = alarm.priority.toStdString();
            state.lastEventAt = alarm.triggeredAt.isValid() ? alarm.triggeredAt.toSecsSinceEpoch() : 0;
            out.push_back(std::move(state));
        }
        return out;
    }

private:
    /// 秒基准（与本项目既有生产者 `nowSec()` 一致）。
    static std::int64_t nowSec()
    {
        return std::chrono::duration_cast<std::chrono::seconds>(
                   std::chrono::system_clock::now().time_since_epoch())
            .count();
    }

    AlarmService& m_legacy;
};

}  // namespace huayan::adapters::alarm
