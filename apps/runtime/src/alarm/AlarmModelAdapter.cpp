/// Huayan V0.5.2.0 — AlarmModelAdapter 实现（#2836 片2）。
/// 映射口径与有损字段说明见头文件；本文件只做纯值转换（无状态、无 I/O）。

#include "AlarmModelAdapter.h"

namespace huayan::adapters::alarm {

namespace {

/// 时间戳换算（**秒基准 UTC**；依据见头文件 ⚠️ 节）。
[[nodiscard]] qint64 secsFromCore(std::int64_t createdAt)
{
    return static_cast<qint64>(createdAt);
}

[[nodiscard]] std::int64_t coreFromSecs(const QDateTime &dt)
{
    // 非法时间（未设置）→ 0，避免把 -1 之类的哨兵写入核心模型。
    return dt.isValid() ? static_cast<std::int64_t>(dt.toSecsSinceEpoch()) : std::int64_t{0};
}

} // namespace

runtime::alarm::AlarmState toQtState(const std::string &eventType)
{
    if (eventType == "raised")
        return runtime::alarm::AlarmState::Active;
    if (eventType == "acknowledged")
        return runtime::alarm::AlarmState::Acknowledged;
    // "recovered"、未知取值与 "suppressed" 均落为 Inactive：
    //   - recovered：语义精确（告警已恢复）；
    //   - suppressed：**有损**（Qt `AlarmState` 无抑制态，D48/D49 记为待定），
    //     当前取"Inactive（未激活）"这一保守解释；UI 暂无抑制展示需求。
    return runtime::alarm::AlarmState::Inactive;
}

std::string toCoreEventType(runtime::alarm::AlarmState state)
{
    switch (state) {
    case runtime::alarm::AlarmState::Active:
        return "raised";
    case runtime::alarm::AlarmState::Acknowledged:
        return "acknowledged";
    case runtime::alarm::AlarmState::Inactive:
        break;
    }
    return "recovered";
}

runtime::alarm::AlarmEvent toQtEvent(const domain::runtime::AlarmEvent &core)
{
    runtime::alarm::AlarmEvent qt;
    qt.id = QString::fromStdString(core.eventId);
    qt.operatorName = QString::fromStdString(core.m_operator);
    qt.triggeredAt = QDateTime::fromSecsSinceEpoch(secsFromCore(core.createdAt), Qt::UTC);
    qt.state = toQtState(core.eventType);
    // D48：`alarmId`（核心"告警实例"）**不**写入 Qt `ruleId`（"规则"）——语义待定，
    // 由调用方按上下文补齐；此处保持默认空串。
    // Qt 独有快照字段（tagName/tagValue/threshold/condition/priority/message/
    // acknowledgedAt/clearedAt）同样保持默认，由调用方补齐（单向投影）。
    return qt;
}

domain::runtime::AlarmEvent toCoreEvent(const runtime::alarm::AlarmEvent &qt)
{
    domain::runtime::AlarmEvent core;
    core.eventId = qt.id.toStdString();
    core.m_operator = qt.operatorName.toStdString();
    core.createdAt = coreFromSecs(qt.triggeredAt);
    core.eventType = toCoreEventType(qt.state);
    // D48：核心 `alarmId` 无 Qt 对应位点 ⇒ 留空；反向亦不把 `ruleId` 当作 `alarmId`。
    return core;
}

} // namespace huayan::adapters::alarm
