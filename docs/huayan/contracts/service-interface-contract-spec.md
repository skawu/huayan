# Huayan 服务接口契约规范

## 1. 文档定位

本文档用于定义 Huayan 服务开发前必须明确的接口契约要求。

如果 Huayan 采用微服务或模块化服务架构，每个服务在开发前必须完成对外数据、方法接口、事件接口、错误码、权限和版本规则定义。

## 2. 基本原则

接口契约先于开发任务。

```text
服务设计
  ↓
接口契约
  ↓
开发任务
  ↓
代码实现
```

开发 Issue 不应临时决定服务对外数据和方法。

## 3. 接口契约范围

接口契约至少包括：

| 契约内容 | 说明 |
|---|---|
| 方法接口 | 服务对外提供的命令、查询、管理接口 |
| 输入结构 | 请求对象、字段、类型、校验规则 |
| 输出结构 | 响应对象、字段、类型、错误返回 |
| 事件订阅 | 本服务订阅哪些事件 |
| 事件发布 | 本服务发布哪些事件 |
| 错误码 | 服务级错误码和处理建议 |
| 权限要求 | 接口调用所需权限 |
| 版本策略 | 接口和事件结构版本管理规则 |

## 4. 接口类型

| 接口类型 | 说明 | 示例 |
|---|---|---|
| Command 接口 | 会改变系统状态的操作 | createAlarmRule、acknowledgeAlarm |
| Query 接口 | 只查询数据，不改变状态 | queryActiveAlarms、getTagValue |
| Event 接口 | 服务之间的异步事件 | TagValueChanged、AlarmRaised |
| Management 接口 | 健康检查、配置重载、版本信息 | healthCheck、reloadConfig |

## 5. 方法接口契约

| 字段 | 说明 |
|---|---|
| 接口名称 | 方法名称，使用清晰动词 |
| 接口类型 | Command / Query / Management |
| 所属服务 | 服务名称 |
| 输入结构 | 请求对象名称 |
| 输出结构 | 响应对象名称 |
| 权限要求 | 访问该接口需要的权限 |
| 幂等性 | 是否支持幂等 |
| 错误码 | 可能返回的错误码 |
| 说明 | 接口业务说明 |

示例：

| 字段 | 示例 |
|---|---|
| 接口名称 | acknowledgeAlarm |
| 接口类型 | Command |
| 所属服务 | AlarmService |
| 输入结构 | AcknowledgeAlarmRequest |
| 输出结构 | AlarmResponse |
| 权限要求 | alarm:acknowledge |
| 幂等性 | 是 |
| 错误码 | ALARM_NOT_FOUND、ALARM_ALREADY_ACKED、PERMISSION_DENIED |
| 说明 | 确认指定报警 |

## 6. 数据结构契约

字段定义必须包含：

| 字段 | 说明 |
|---|---|
| name | 字段名称 |
| type | 字段类型 |
| required | 是否必填 |
| default | 默认值 |
| description | 字段说明 |
| validation | 校验规则 |
| example | 示例值 |

示例：

```json
{
  "name": "AcknowledgeAlarmRequest",
  "fields": [
    {
      "name": "alarmId",
      "type": "string",
      "required": true,
      "description": "报警 ID"
    },
    {
      "name": "comment",
      "type": "string",
      "required": false,
      "description": "确认备注"
    }
  ]
}
```

## 7. 事件契约

| 字段 | 说明 |
|---|---|
| 事件名称 | 事件类型名称 |
| 发布服务 | 事件由哪个服务发布 |
| 触发条件 | 什么时候发布该事件 |
| 事件版本 | 事件结构版本 |
| 事件载荷 | 事件数据结构 |
| 消费方 | 哪些服务订阅该事件 |
| 幂等键 | 用于消费者幂等处理的字段 |
| 顺序要求 | 是否需要保证顺序 |

示例：

```json
{
  "eventType": "AlarmRaised",
  "eventVersion": "v1",
  "eventId": "uuid",
  "occurredAt": "datetime",
  "payload": {
    "alarmId": "string",
    "objectId": "string",
    "alarmRuleId": "string",
    "level": "HIGH",
    "message": "string"
  }
}
```

## 8. 错误码规范

错误码应按服务前缀组织。

| 服务 | 错误码前缀 | 示例 |
|---|---|---|
| AlarmService | ALARM | ALARM_NOT_FOUND |
| TrendService | TREND | TREND_POINT_NOT_FOUND |
| ActionService | ACTION | ACTION_PERMISSION_DENIED |
| TagService | TAG | TAG_NOT_FOUND |
| RuntimeService | RUNTIME | RUNTIME_MODEL_LOAD_FAILED |

错误码定义应包含：

| 错误码 | 状态 | 错误说明 | 是否可重试 | 处理建议 |
|---|---|---|---|---|
| ALARM_NOT_FOUND | 404 | 报警不存在 | 否 | 检查 alarmId |

## 9. 版本管理

| 类型 | 版本策略 |
|---|---|
| 方法接口 | 不兼容变更必须升版本 |
| 数据结构 | 新增可选字段允许兼容升级 |
| 事件结构 | 事件必须包含 eventVersion |
| 错误码 | 已发布错误码不得变更语义 |

## 10. 开发前冻结要求

进入开发前，服务必须完成以下内容：

| 项目 | 是否必须 |
|---|---|
| 服务职责边界 | 必须 |
| 方法接口清单 | 必须 |
| 输入输出数据结构 | 必须 |
| 事件订阅和发布清单 | 必须 |
| 错误码 | 必须 |
| 权限要求 | 必须 |
| 验收标准 | 必须 |
| 内部实现细节 | 可后续补充 |

## 11. 示例：AlarmService 契约摘要

| 类别 | 内容 |
|---|---|
| 输入 | 报警规则、实时点位值、对象状态、用户确认动作 |
| 输出 | 当前报警、历史报警、报警事件、报警统计 |
| 对外方法 | createAlarmRule、updateAlarmRule、deleteAlarmRule、queryActiveAlarms、queryAlarmHistory、acknowledgeAlarm、clearAlarm |
| 订阅事件 | TagValueChanged、ObjectStateChanged |
| 发布事件 | AlarmRaised、AlarmAcknowledged、AlarmCleared |

## 12. 示例：TrendService 契约摘要

| 类别 | 内容 |
|---|---|
| 输入 | 趋势配置、实时点位值、查询条件 |
| 输出 | 实时趋势、历史趋势、统计结果 |
| 对外方法 | createTrendConfig、updateTrendConfig、queryTrendSeries、queryTrendStatistics |
| 订阅事件 | TagValueChanged |
| 发布事件 | TrendDataStored、TrendConfigChanged |
