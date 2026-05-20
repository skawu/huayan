> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# Huayan SCADA V1.1.0.0 PRD：AlarmState 规则驱动状态机

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

## 1. 产品定位

AlarmService 不是“告警列表功能”，而是 **规则驱动的 AlarmState 状态机服务**。

它定义的是：

```text
RuleDefinition + DataFlow TagValue → AlarmStateMachine → Active / Acknowledged / Cleared
```

告警表只是 AlarmState 的一种 UI 投影，不是产品核心。核心是规则如何从数据流中计算状态、状态如何转换、状态如何被 Runtime 记录和展示。

## 2. 背景

V1.0.0.0 可以展示告警样式或占位列表，但没有真正的状态机。V1.1.0.0 需要从“显示告警行”升级为“规则驱动状态”，为后续权限审计、历史告警和分布式事件协同打基础。

## 3. 用户场景

泵站工程中定义一条规则：

```text
Rule: pump_pressure_high
Input: pump_01_pressure
Condition: > 1.2
State: normal → active → acknowledged → cleared
```

Runtime 运行时，AlarmState 服务监听 DataFlow 输出 tag。当压力超过阈值时，状态进入 active；用户确认后进入 acknowledged；压力恢复后进入 cleared。

## 4. 功能范围

### 4.1 规则定义

- 支持基于 tag 的规则。
- 支持条件：大于、小于、等于、不等于。
- 支持阈值、级别、消息、设备对象。
- 支持 enabled 开关。

### 4.2 状态机

- normal
- active
- acknowledged
- cleared

### 4.3 状态转换

- normal → active：规则条件成立。
- active → acknowledged：用户或模拟动作确认。
- acknowledged → cleared：条件恢复。
- active → cleared：允许未确认但已恢复的最小路径，需记录状态。

### 4.4 Runtime 输出

- 提供当前 AlarmState 列表给 QML。
- 支持告警数量摘要。
- 支持按级别、状态、时间排序。
- 输出结构化日志。

### 4.5 与模型服务协同

- AlarmState 输入来自 RuntimeDataBridge / DataFlow。
- EventFlow 可触发 acknowledge。
- TrendService 后续可与 AlarmState 关联展示。
- UI 不直接计算告警状态。

## 5. 不做什么

- 不做生产级告警历史库。
- 不做短信、邮件、语音通知。
- 不做权限控制下的确认。
- 不做复杂表达式规则。
- 不做告警联动控制。
- 不做审计合规能力。

## 6. 数据模型示例

```json
{
  "alarmRules": [
    {
      "id": "alarm_pump_pressure_high",
      "input": {
        "tag": "pump_01_pressure"
      },
      "condition": {
        "operator": ">",
        "threshold": 1.2
      },
      "level": "high",
      "message": "1# 泵出口压力过高",
      "enabled": true
    }
  ]
}
```

## 7. 验收标准

- 至少支持 3 条 AlarmState 规则。
- tag 值变化可驱动 normal → active。
- 用户或模拟动作可驱动 active → acknowledged。
- 条件恢复后可进入 cleared。
- 当前 AlarmState 可被告警表组件展示。
- UI 不直接计算告警条件。
- Runtime 不因错误规则崩溃，错误规则有明确日志。
- 文档说明 AlarmService 是规则驱动状态机，不是生产级报警系统。
- 不影响 V1.0.0.0 已有样例加载。

## 8. 建议执行模型

- DeepSeek：状态机模型、规则结构、状态转换边界、验收标准。
- Trae：QML 展示、样例、验证脚本和基础状态输出。

## 9. 建议分支

`feature/v1.1-alarm-state-machine`
