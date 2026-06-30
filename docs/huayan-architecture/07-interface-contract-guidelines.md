# Huayan 服务接口契约规范

## 文档定位卡

| 项目 | 内容 |
|---|---|
| 文档名称 | Huayan 服务接口契约规范 |
| 文档层级 | L4/L5 接口契约 |
| 文档目的 | 规定服务开发前必须明确的数据接口、事件接口和数据结构契约 |
| 目标读者 | 架构师、研发负责人、开发人员、测试人员 |
| 关注粒度 | 接口级 / 契约级 |
| 上游输入 | 技术架构设计说明书、服务设计说明书 |
| 下游输出 | OpenAPI、Protobuf、AsyncAPI、JSON Schema、开发任务、测试用例 |
| 本文档包含 | 接口契约原则、方法接口、事件接口、数据结构、错误码、版本管理 |
| 本文档不包含 | 服务内部代码实现、业务场景优先级、产品定位 |
| 后续文档 | 各服务接口定义文件、测试用例、开发 Issue |

## 1. 基本原则

如果 Huayan 采用微服务或模块化服务架构，每个服务在开发前必须完成接口契约定义。

接口契约至少包括：

1. 对外方法接口；
2. 输入数据结构；
3. 输出数据结构；
4. 事件订阅；
5. 事件发布；
6. 错误码；
7. 权限要求；
8. 版本策略。

## 2. 接口类型

| 接口类型 | 说明 | 示例 |
|---|---|---|
| Command 接口 | 会改变系统状态的操作 | createAlarmRule、acknowledgeAlarm |
| Query 接口 | 只查询数据，不改变状态 | queryActiveAlarms、getTagValue |
| Event 接口 | 服务之间的异步事件 | TagValueChanged、AlarmRaised |
| Management 接口 | 健康检查、配置重载、版本信息 | healthCheck、reloadConfig |

## 3. 方法接口契约模板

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

## 4. 数据结构契约模板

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

## 5. 事件契约模板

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

## 6. 错误码规范

错误码应按服务前缀组织。

| 服务 | 错误码前缀 | 示例 |
|---|---|---|
| AlarmService | ALARM | ALARM_NOT_FOUND |
| TrendService | TREND | TREND_POINT_NOT_FOUND |
| ActionService | ACTION | ACTION_PERMISSION_DENIED |
| TagService | TAG | TAG_NOT_FOUND |
| RuntimeService | RUNTIME | RUNTIME_MODEL_LOAD_FAILED |

错误码定义模板：

| 错误码 | HTTP/gRPC 状态 | 错误说明 | 是否可重试 | 处理建议 |
|---|---|---|---|---|
| ALARM_NOT_FOUND | 404 | 报警不存在 | 否 | 检查 alarmId |

## 7. 版本管理

| 类型 | 版本策略 |
|---|---|
| 方法接口 | 不兼容变更必须升版本 |
| 数据结构 | 新增可选字段允许兼容升级 |
| 事件结构 | 事件必须包含 eventVersion |
| 错误码 | 已发布错误码不得变更语义 |

## 8. 开发前冻结要求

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

## 9. AlarmService 示例契约摘要

| 类别 | 内容 |
|---|---|
| 输入 | 报警规则、实时点位值、对象状态、用户确认动作 |
| 输出 | 当前报警、历史报警、报警事件、报警统计 |
| 对外方法 | createAlarmRule、updateAlarmRule、deleteAlarmRule、queryActiveAlarms、queryAlarmHistory、acknowledgeAlarm、clearAlarm |
| 订阅事件 | TagValueChanged、ObjectStateChanged |
| 发布事件 | AlarmRaised、AlarmAcknowledged、AlarmCleared |

## 10. TrendService 示例契约摘要

| 类别 | 内容 |
|---|---|
| 输入 | 趋势配置、实时点位值、查询条件 |
| 输出 | 实时趋势、历史趋势、统计结果 |
| 对外方法 | createTrendConfig、updateTrendConfig、queryTrendSeries、queryTrendStatistics |
| 订阅事件 | TagValueChanged |
| 发布事件 | TrendDataStored、TrendConfigChanged |

## 11. 接口契约与 Issue 的关系

开发 Issue 不应该重新发明接口。

```text
服务设计说明书
  ↓
接口契约
  ↓
开发 Issue
  ↓
代码实现
```

Issue 只能引用或细化已定义的接口契约，不应在开发任务中临时决定服务对外数据和方法。
