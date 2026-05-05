# V1.1 AlarmService 架构（最小闭环）

> **文档状态**: 架构边界定义  
> **目标版本**: V1.1  
> **核心原则**: 定义最小告警闭环，不引入复杂告警规则引擎

---

## 1. 文档目的

本文档定义 V1.1 中 AlarmService 的最小架构边界，明确：

- 告警服务的核心职责与数据流
- 告警触发条件与生命周期
- IAlarmService 接口契约
- V1.1 最小闭环范围

---

## 2. 架构位置

```
┌─────────────────────────────────────────────────────────────┐
│                    上层应用（UI 层）                          │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────────┐  │
│  │ AlarmPanel   │  │ AlarmIndicator│  │ AlarmHistoryView │  │
│  │ 告警列表控件  │  │ 告警指示控件  │  │ 告警历史控件     │  │
│  └──────┬───────┘  └──────┬───────┘  └────────┬─────────┘  │
│         │                 │                    │             │
│         ▼                 ▼                    ▼             │
│  ┌─────────────────────────────────────────────────────┐   │
│  │              IAlarmService 接口                      │   │
│  │  - 告警查询 / 确认 / 清除                             │   │
│  │  - 告警事件通知                                      │   │
│  └─────────────────────┬───────────────────────────────┘   │
│                        │                                    │
│                        ▼                                    │
│  ┌─────────────────────────────────────────────────────┐   │
│  │              AlarmEngine（V1.1 新增）                 │   │
│  │  - 监听 tag 值变化                                    │   │
│  │  - 比较阈值，触发告警                                  │   │
│  │  - 管理告警状态机                                      │   │
│  │  - 生成告警事件                                        │   │
│  └──────────┬──────────────────┬────────────────────────┘   │
│             │                  │                            │
│             ▼                  ▼                            │
│  ┌──────────────────┐  ┌──────────────────┐                │
│  │ ITagService      │  │ AlarmStore       │                │
│  │ tagValueChanged  │  │ 告警内存态存储    │                │
│  └──────────────────┘  └──────────────────┘                │
│                                                             │
│  ═════════════════════ V1.1 边界 ═══════════════════════    │
│                                                             │
│  不纳入 V1.1：                                               │
│  - 告警持久化（数据库）                                       │
│  - 告警通知（邮件/短信）                                      │
│  - 告警规则引擎（复杂表达式）                                  │
│  - 告警分级/ escalation                                       │
└─────────────────────────────────────────────────────────────┘
```

---

## 3. 核心数据流

### 3.1 告警触发链路

```
ITagService                    AlarmEngine                  AlarmStore
    │                              │                          │
    │  tagValueChanged(tag, value) │                          │
    │─────────────────────────────▶│                          │
    │                              │                          │
    │                              │  查找该 tag 的告警规则    │
    │                              │  ┌──────────────────┐   │
    │                              │  │ AlarmRule{       │   │
    │                              │  │   tagName,       │   │
    │                              │  │   condition,     │   │
    │                              │  │   threshold,     │   │
    │                              │  │   priority,      │   │
    │                              │  │   message        │   │
    │                              │  │ }               │   │
    │                              │  └──────────────────┘   │
    │                              │                          │
    │                              │  比较 value vs threshold │
    │                              │  ┌──────────────────┐   │
    │                              │  │ value > threshold │   │
    │                              │  │ → 触发告警        │   │
    │                              │  │ value ≤ threshold │   │
    │                              │  │ → 清除告警        │   │
    │                              │  └──────────────────┘   │
    │                              │                          │
    │                              │  更新告警状态            │
    │                              │─────────────────────────▶│
    │                              │  alarmStateChanged()     │
    │                              │─────────────────────────▶│
    │                              │  UI 层刷新告警显示       │
```

### 3.2 告警确认链路

```
用户                          AlarmEngine                  AlarmStore
    │                              │                          │
    │  acknowledgeAlarm(alarmId)    │                          │
    │─────────────────────────────▶│                          │
    │                              │                          │
    │                              │  更新告警状态为已确认     │
    │                              │─────────────────────────▶│
    │                              │  alarmStateChanged()     │
    │                              │─────────────────────────▶│
    │                              │  UI 层刷新告警显示       │
```

---

## 4. 告警生命周期

### 4.1 状态机

```
        ┌─────────────────────────────────────────────────┐
        │                 告警生命周期                       │
        │                                                   │
        │    tag 值超限         用户确认         tag 值恢复   │
        │  ┌───────┐  ┌──────────────┐  ┌──────────────┐   │
        │  │ 正常   │──│ 告警中       │──│ 已确认       │   │
        │  │ (inactive)│ (active)     │  │ (acknowledged)│   │
        │  └───────┘  └──────────────┘  └──────┘───────┘   │
        │      ▲                                │           │
        │      │                                │           │
        │      └────────────────────────────────┘           │
        │              tag 值恢复（自动清除）                 │
        └─────────────────────────────────────────────────┘
```

### 4.2 状态定义

| 状态 | 说明 | 触发条件 |
|------|------|----------|
| inactive | 正常状态，无告警 | tag 值在正常范围内 |
| active | 告警激活 | tag 值超过阈值 |
| acknowledged | 已确认（但可能仍超限） | 用户手动确认 |

### 4.3 状态转换规则

```
inactive → active:   tag 值超过阈值
active → acknowledged:  用户确认告警
active → inactive:   tag 值恢复到正常范围（自动清除）
acknowledged → inactive: tag 值恢复到正常范围（自动清除）
acknowledged → active:   tag 值再次超限（重新激活）
```

---

## 5. 接口契约

### 5.1 IAlarmService（V1.1 扩展）

```cpp
class IAlarmService : public QObject {
  Q_OBJECT
public:
  // 告警查询
  virtual QList<AlarmEvent> activeAlarms() const = 0;       // 当前活跃告警
  virtual QList<AlarmEvent> alarmHistory() const = 0;       // 告警历史（内存）

  // 告警操作
  virtual void acknowledgeAlarm(const QString &alarmId) = 0; // 确认告警
  virtual void clearAlarm(const QString &alarmId) = 0;       // 清除告警

  // 告警规则管理
  virtual void addAlarmRule(const AlarmRule &rule) = 0;     // 添加告警规则
  virtual void removeAlarmRule(const QString &ruleId) = 0;  // 移除告警规则
  virtual QList<AlarmRule> alarmRules() const = 0;          // 获取所有规则

signals:
  void alarmTriggered(const AlarmEvent &event);             // 告警触发
  void alarmAcknowledged(const QString &alarmId);           // 告警已确认
  void alarmCleared(const QString &alarmId);                // 告警已清除
  void alarmStateChanged(const AlarmEvent &event);          // 告警状态变化
};
```

### 5.2 数据模型

```typescript
interface AlarmRule {
  id: string;                        // 规则唯一标识
  tagName: string;                   // 监控的 tag 名称
  condition: ">" | "<" | ">=" | "<=" | "==" | "!=";  // 比较条件
  threshold: number;                 // 阈值
  priority: "low" | "medium" | "high" | "critical";   // 优先级
  message: string;                   // 告警消息模板
  enabled: boolean;                  // 是否启用
  hysteresis?: number;               // 回差（防抖），默认 0
}

interface AlarmEvent {
  id: string;                        // 告警事件唯一标识
  ruleId: string;                    // 关联的规则 ID
  tagName: string;                   // 触发告警的 tag 名称
  tagValue: number;                  // 触发时的 tag 值
  threshold: number;                 // 阈值
  condition: string;                 // 比较条件
  priority: string;                  // 优先级
  message: string;                   // 告警消息
  state: "active" | "acknowledged" | "inactive";  // 当前状态
  triggeredAt: string;               // 触发时间 (ISO 8601)
  acknowledgedAt?: string;           // 确认时间
  clearedAt?: string;                // 清除时间
}
```

---

## 6. AlarmEngine 核心逻辑

### 6.1 阈值比较逻辑

```
onTagValueChanged(tagName, value):
  1. 查找所有监控该 tagName 的 AlarmRule
  2. 对每个规则：
     a. 计算比较结果：value [condition] threshold
     b. 若条件满足且当前无活跃告警 → 创建 AlarmEvent(state=active)
     c. 若条件不满足且有活跃告警 → 清除告警(state=inactive)
     d. 若条件满足但已有已确认告警 → 保持 acknowledged 状态
  3. 更新 AlarmStore
  4. 发出 alarmStateChanged 信号
```

### 6.2 回差（Hysteresis）逻辑

```
目的：防止 tag 值在阈值附近频繁触发/清除告警（抖动）

实现：
- 触发阈值：value > threshold（上升沿触发）
- 清除阈值：value < (threshold - hysteresis)（下降沿带回差）

示例：
  threshold = 100, hysteresis = 5
  触发：value > 100
  清除：value < 95
  区间 [95, 100] 为回差带，不触发也不清除
```

---

## 7. 告警规则在工程模型中的位置

### 7.1 ProjectModel 扩展

```typescript
interface ProjectModel {
  // ... 现有字段

  // V1.1 新增：告警规则配置
  alarmRules?: AlarmRule[];
}
```

### 7.2 存储位置

```json
{
  "documentVersion": "1.1",
  "project": {
    "projectId": "...",
    "name": "...",
    "tags": [...],
    "pages": [...],
    "alarmRules": [
      {
        "id": "alarm-001",
        "tagName": "boiler_temperature",
        "condition": ">",
        "threshold": 150,
        "priority": "high",
        "message": "锅炉温度过高: ${value}°C",
        "enabled": true,
        "hysteresis": 5
      },
      {
        "id": "alarm-002",
        "tagName": "tank_pressure",
        "condition": ">",
        "threshold": 10,
        "priority": "critical",
        "message": "罐体压力超限: ${value} bar",
        "enabled": true,
        "hysteresis": 0.5
      }
    ]
  }
}
```

---

## 8. V1.1 最小闭环范围

### 8.1 纳入范围

| 能力 | 说明 | 优先级 |
|------|------|--------|
| IAlarmService 接口扩展 | 增加告警规则管理、告警操作接口 | P0 |
| AlarmEngine 实现 | 监听 tag 变化，阈值比较，状态管理 | P0 |
| AlarmStore 内存态存储 | 活跃告警和历史告警的内存管理 | P0 |
| 告警规则加载 | 从 ProjectModel.alarmRules 加载 | P0 |
| 告警状态机 | inactive → active → acknowledged → inactive | P0 |
| 回差（Hysteresis） | 防抖机制 | P1 |
| 告警 UI 控件（AlarmPanel） | 告警列表显示 | P1 |
| 告警指示控件（AlarmIndicator） | 状态指示灯 | P1 |

### 8.2 明确不纳入 V1.1

| 能力 | 原因 | 规划版本 |
|------|------|----------|
| 告警持久化（SQLite/文件） | 需要数据库集成 | V1.2+ |
| 告警通知（邮件/短信） | 需要通知通道 | V1.2+ |
| 告警分级/升级（Escalation） | 需要规则引擎 | V1.2+ |
| 告警抑制/屏蔽 | 需要规则引擎 | V1.2+ |
| 告警统计/报表 | 需要持久化 | V1.2+ |
| 告警声音/动画 | 属于 UI 增强 | V1.2+ |
| 告警确认权限 | 需要 IAuthService | V2.0+ |
| 告警联动（触发 Action） | 需要跨服务调用 | V2.0+ |

---

## 9. 与现有 IAlarmService 的关系

### 9.1 当前状态（V1.0）

```cpp
// V1.0 仅接口占位
class IAlarmService : public QObject {
  Q_OBJECT
  // 无任何方法定义
};
```

### 9.2 V1.1 扩展

```cpp
// V1.1 扩展为完整接口
class IAlarmService : public QObject {
  Q_OBJECT
public:
  virtual QList<AlarmEvent> activeAlarms() const = 0;
  virtual QList<AlarmEvent> alarmHistory() const = 0;
  virtual void acknowledgeAlarm(const QString &alarmId) = 0;
  virtual void clearAlarm(const QString &alarmId) = 0;
  virtual void addAlarmRule(const AlarmRule &rule) = 0;
  virtual void removeAlarmRule(const QString &ruleId) = 0;
  virtual QList<AlarmRule> alarmRules() const = 0;

signals:
  void alarmTriggered(const AlarmEvent &event);
  void alarmAcknowledged(const QString &alarmId);
  void alarmCleared(const QString &alarmId);
  void alarmStateChanged(const AlarmEvent &event);
};
```

---

## 10. 执行示例

### 场景：锅炉温度监控

```
1. 工程配置告警规则：
   {
     "id": "alarm-boiler-001",
     "tagName": "boiler_temperature",
     "condition": ">",
     "threshold": 150,
     "priority": "high",
     "message": "锅炉温度过高: ${value}°C",
     "enabled": true,
     "hysteresis": 5
   }

2. Runtime 启动：
   - 加载 ProjectModel.alarmRules[]
   - AlarmEngine 注册告警规则
   - 开始监听 boiler_temperature 变化

3. 正常运行（无告警）：
   - boiler_temperature = 120 → 正常，无操作
   - boiler_temperature = 145 → 正常，无操作

4. 告警触发：
   - boiler_temperature = 155 → 超过阈值 150
   - AlarmEngine 创建 AlarmEvent(state=active)
   - AlarmStore 更新
   - alarmStateChanged 信号 → UI 显示告警

5. 用户确认：
   - 用户点击确认按钮
   - acknowledgeAlarm("alarm-boiler-001")
   - AlarmEvent.state = acknowledged
   - UI 更新告警状态

6. 温度回落：
   - boiler_temperature = 148 → 仍 > (150-5=145)，告警保持
   - boiler_temperature = 140 → < 145，告警清除
   - AlarmEvent.state = inactive
   - UI 更新告警状态
```

---

## 11. 相关文档

- [Core Services](../core-services.md) — 核心服务层（IAlarmService 占位）
- [Project Model V1](../project-model-v1.md) — 工程模型定义
- [Tag Service Backends](../tag-service-backends.md) — Tag 服务后端
- [System Architecture V1](../system-architecture-v1.md) — 系统架构
