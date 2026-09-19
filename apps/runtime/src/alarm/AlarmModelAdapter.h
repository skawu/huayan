#pragma once
/// Huayan V0.5.2.0 — 告警模型适配器（#2836 片2，裁定 D46=A）
///
/// 角色：把**核心域模型**（`huayan::domain::runtime::AlarmEvent`，服务侧/领域层）
///       与 **Qt/UI 面模型**（`huayan::runtime::alarm::AlarmEvent`，经 `IAlarmService`
///       暴露给 QML 的 `alarmService` 上下文属性）显式互转。
///
/// 为什么需要它：`#2836` 取证确认两套模型并存是**分层结果**（核心 vs UI 投影），
///   但二者之间**没有适配层** —— 本文件即为该缺口的显式落地。
///
/// ── 映射口径（裁定 D48 / D49 / D50 + 实证修正，2026-09-19）─────────────
/// | 核心 `domain::runtime::AlarmEvent` | Qt `runtime::alarm::AlarmEvent` | 口径 |
/// |---|---|---|
/// | `eventId` | `id` | **1:1** |
/// | `m_operator` | `operatorName` | **1:1**（Qt 侧字段于 D49 新增） |
/// | `createdAt` (int64) | `triggeredAt` (QDateTime) | 时间戳换算，**秒基准 UTC**（见下 ⚠️） |
/// | `eventType` | `state` | `raised→Active` / `acknowledged→Acknowledged` / `recovered→Inactive`；**`suppressed→Inactive`【有损·待定，D48/D49】** |
/// | `alarmId` | `ruleId` | **不映射【有损·D48】**：核心 `alarmId` 是"告警实例"，Qt `ruleId` 是"规则"，语义待定 ⇒ 本适配器**不填充** `ruleId`，由调用方按上下文自行补齐 |
/// | （无） | `tagName` / `tagValue` / `threshold` / `condition` / `priority` / `message` / `acknowledgedAt` / `clearedAt` | **单向投影**：Qt 侧快照字段由规则与触发上下文补齐；核心侧无对应 ⇒ 反向转换不携带 |
///
/// ⚠️ **时间基准（对 D50 的实证修正，已登记 `#2836`）**：D50 裁定"毫秒 epoch UTC"，
///   但实测**生产者一律为秒**：
///     - `services/hy-service-runtime-monitor/src/MonitorRepository.cpp`：`nowSec()` =
///       `std::chrono::duration_cast<std::chrono::seconds>(…).count()`，并 `createdAt = nowSec()`；
///     - Qt 侧 `apps/runtime/src/alarm/AlarmRule.h`：`QDateTime::currentSecsSinceEpoch()`。
///   ⇒ 本适配器按**秒**换算（`QDateTime::fromSecsSinceEpoch(…, Qt::UTC)` / `toSecsSinceEpoch()`）。
///   若后续统一改为毫秒（D50 原意），只需改本文件两处换算 + 生产者的 `nowSec()`。
///
/// 线程与所有权：纯值语义、无状态、可重入（无全局状态、无 I/O）。

#include <QDateTime>
#include <QString>

#include <string>

#include <huayan/domain/runtime/RuntimeModels.h>

#include "core/services/ialarmservice.h"

namespace huayan::adapters::alarm {

/// 核心 `eventType` → Qt `AlarmState`。
/// 已知取值：`raised` / `recovered` / `acknowledged` / `suppressed`（见核心模型注释）。
/// 未知取值与 `suppressed` 一律映射为 `Inactive`（**有损**，见文件头说明）。
[[nodiscard]] runtime::alarm::AlarmState toQtState(const std::string &eventType);

/// Qt `AlarmState` → 核心 `eventType` 的确定性逆映射：
/// `Active→"raised"` / `Acknowledged→"acknowledged"` / `Inactive→"recovered"`。
[[nodiscard]] std::string toCoreEventType(runtime::alarm::AlarmState state);

/// 核心域事件 → Qt/UI 面事件。
/// **不填充** Qt 独有快照字段（`tagName`/`tagValue`/`threshold`/`condition`/`priority`/
/// `message`/`acknowledgedAt`/`clearedAt`）与 `ruleId`（D48）——由调用方补齐。
[[nodiscard]] runtime::alarm::AlarmEvent toQtEvent(const domain::runtime::AlarmEvent &core);

/// Qt/UI 面事件 → 核心域事件。
/// 仅取 `id` / `operatorName` / `triggeredAt` / `state` 四项；其余（含 `ruleId`）在核心侧
/// 无对应位点或被判为有损（D48）⇒ 不写入。`triggeredAt` 非法时 `createdAt` 置 0。
[[nodiscard]] domain::runtime::AlarmEvent toCoreEvent(const runtime::alarm::AlarmEvent &qt);

} // namespace huayan::adapters::alarm
