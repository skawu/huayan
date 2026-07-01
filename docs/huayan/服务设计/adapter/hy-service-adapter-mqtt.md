# hy-service-adapter-mqtt 服务设计说明书

> Status: review-draft
> Service: `hy-service-adapter-mqtt`
> Category: `adapter`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 文档目的

定义 MQTT 接入服务的职责、边界、交互、数据和待评审问题。

## 2. 服务定位

`hy-service-adapter-mqtt` 负责 MQTT 连接、Topic 订阅、消息解析、状态映射、消息发布和诊断。它不管理工程模型，不保存运行历史，不承担 Huayan 内部通用消息总线职责。

## 3. 架构上下文

```text
MQTT Broker
↔ hy-service-adapter-mqtt
→ hy-service-runtime-state
hy-service-runtime-action
→ hy-service-adapter-mqtt
```

## 4. 基本信息

| 项目 | 内容 |
|---|---|
| 服务中文名 | MQTT 接入服务 |
| 主要调用方 | `runtime-engine`、`runtime-action` |
| 主要依赖服务 | `runtime-state`、`diagnostics-health`、`governance-audit` |
| 主要数据对象 | `MqttConnection`、`MqttTopicMapping`、`MqttPayloadMapping`、`AdapterWriteCommand` |

## 5. 职责与边界

职责包括连接管理、Topic 订阅、消息解析、Topic 发布、质量码映射、断线重连和诊断。接入映射归工程模型，实时状态归 `runtime-state`，动作写入由 `runtime-action` 路由。

## 6. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `OpenConnection` | `OpenMqttConnectionRequest` | `AdapterConnectionState` | 连接 Broker。 |
| `SubscribeTopics` | `SubscribeMqttTopicsRequest` | `AdapterSubscription` | 订阅 Topic。 |
| `PublishMessage` | `AdapterWriteCommand` | `AdapterWriteResult` | 发布消息。 |
| `GetConnectionState` | `GetConnectionStateRequest` | `AdapterConnectionState` | 查询连接。 |

事件：`AdapterConnected`、`AdapterDisconnected`、`MqttMessageReceived`、`AdapterWriteSucceeded`、`AdapterWriteFailed`。

## 7. 数据设计

本服务拥有连接状态、订阅状态和消息解析状态；读取 Topic 映射；向 `runtime-state` 发布状态更新；不得修改工程模型和运行规则。

## 8. 核心流程

```text
收到 MQTT 消息
→ 按 MqttTopicMapping 解析 payload
→ 转换数据类型和质量码
→ 发送 RuntimeState update
```

## 9. 治理与诊断

支持连接重连、订阅限流、消息解析失败隔离、发布超时和连接诊断。

## 10. 部署与实例策略

进程名 `hy-service-adapter-mqtt`。多实例按连接或 Topic 分片，避免重复订阅造成重复状态写入。

## 11. 测试要求

覆盖连接、订阅、消息解析、发布、重连、无效 payload、重复消息和质量码转换。

## 12. 设计约束

不得作为 Huayan 内部通用消息总线；不得保存历史；不得绕过动作服务发布写入。

## 13. 待评审问题

QoS、Topic 通配符、payload 格式、重复消息去重和连接安全参数需接入规范细化。

## 14. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
