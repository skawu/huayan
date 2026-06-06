> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/04-development/user-manual/alarm-configuration_EN.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan 报警配置指南

## 报警模型概述

Huayan 报警系统由三个核心概念组成：

### 严重级别（Severity）

| 级别 | 名称 | 说明 |
|------|------|------|
| 1 | Warning（警告） | 提示性报警，需关注但不紧急 |
| 2 | Critical（严重） | 需要操作员确认和处理的报警 |
| 3 | Emergency（紧急） | 需立即处理的紧急报警 |

### 报警类型（Type）

| 类型 | 标识符 | 说明 |
|------|--------|------|
| 高报 | HI | 值超过设定阈值时触发 |
| 高高报 | HI_HI | 值超过更高阈值时触发（二级告警） |
| 变化率报警 | ROC | 值的变化速率超过设定值时触发 |
| 低报 | LO | 值低于设定阈值时触发（预留） |
| 低低报 | LO_LO | 值低于更低阈值时触发（预留） |
| 数字量报警 | Digital | 数字状态变化触发（预留） |

### 报警数据源

报警规则自动绑定到项目中的 tag。每个 tag 可关联多个报警规则，支持同一 tag 同时配置高报和变化率报警。

## 在 .hy 项目报警规则

报警规则可以在 Designer 中的 AlarmConfigDialog 中配置，也可以通过 AlarmManager 提供的 QML 接口动态管理。

### 通过 AlarmManager QML 接口配置

AlarmManager 暴露以下方法给 QML：

- `addRule(tagId, type, threshold, description, severity, deadband)` — 添加报警规则
- `removeRule(ruleId)` — 删除规则
- `updateRule(ruleId, tagId, type, threshold, description, severity, deadband)` — 更新规则
- `setRuleEnabled(ruleId, enabled)` — 启用/禁用规则

### 规则参数说明

- **tagId**: 格式为 `area/device/tag`，与 MQTT tag 路径一致
- **threshold**: 触发阈值（double）
- **deadband**: 回滞区（hysteresis），防止阈值附近频繁触发/恢复
- **description**: 报警描述文本
- **severity**: `warning`, `critical`, `emergency`

## 配置报警阈值和回滞

### 阈值设置

以高报为例：
- 设定 `threshold = 100.0`
- 当 tag 值 ≥ 100.0 时触发报警
- 当 tag 值回落到 `100.0 - deadband` 以下时恢复

### 回滞区（Hysteresis / Deadband）

回滞区防止报警在阈值附近反复切换：
- 设置 `deadband = 5.0`，`threshold = 100.0`
- 触发条件：值 ≥ 100.0
- 恢复条件：值 < 95.0（即 threshold - deadband）
- 在 95.0 ~ 100.0 区间内，报警状态保持不变

### 变化率报警（ROC）

ROC 报警监控值的变化速度：
- threshold 表示每秒最大允许变化量
- 例如 `threshold = 10.0` 表示每秒变化超过 10.0 触发报警
- AlarmManager 对每个 tag 缓存前值和时间戳用于计算变化率

## 报警确认工作流

AlarmManager 实现完整的报警生命周期：

```
触发（raise）→ 确认（acknowledge）→ 清除（clear）
```

### 触发
- `evaluateTag()` 在每次 tag 值变化时被调用
- 如果值满足规则条件，创建 AlarmEvent 并发出 `alarmRaised` 信号
- 报警事件状态为 `Active`（未确认、未清除）

### 确认
- 操作员调用 `acknowledgeAlarm(eventId)` 确认单条报警
- 也可调用 `acknowledgeAll()` 确认所有未确认报警
- 确认后报警状态变为 `Acknowledged`
- 发出 `alarmAcknowledged` 信号

### 清除
- 当 tag 值恢复到正常范围（含回滞区）时自动或手动清除
- 调用 `clearAlarm(eventId)` 清除指定报警
- 清除后报警进入历史记录

## 报警日志和历史记录

### 存储

AlarmManager 使用 fcntl 锁保护的 JSON 文件持久化：

- `rules.json`: 所有报警规则定义
- `events.json`: 所有报警事件记录（含已清除的历史事件）

JSON 文件采用原子写入策略：先写临时文件，再 rename 到目标路径。

### 查询

QML 接口提供：
- `activeAlarmsAsVariant()` — 当前活跃报警列表（未清除）
- `alarmHistoryAsVariant()` — 完整报警历史（含已清除）
- `unacknowledgedCount()` — 未确认报警计数
- `alarmRulesAsVariant()` — 当前规则列表

### UI 组件

- **AlarmListPanel.qml**: 报警列表面板，显示活跃报警列表，支持确认操作
- **AlarmConfigDialog.qml**: 报警规则配置对话框，支持添加/编辑/删除规则
- **AlarmNotificationBar.qml**: 浮动通知栏，新报警时带滑入动画弹出

## 最佳实践

1. 对关键设备配置分级报警（HI + HI_HI），避免单一阈值导致漏报
2. 设置合理的 deadband（通常为阈值的 5%~10%），减少抖动
3. 对快速波动的 tag 优先使用 ROC 报警而非固定阈值
4. 定期检查报警历史，优化规则参数减少误报
5. 确认报警时应填写处理备注，便于审计追溯
