# hy-service-adapter-opcua 服务设计说明书

> Status: review-draft
> Service: `hy-service-adapter-opcua`
> Category: `adapter`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 文档目的

定义 OPC UA 接入服务的职责、边界、交互、数据和待评审问题。

## 2. 服务定位

`hy-service-adapter-opcua` 负责 OPC UA 连接管理、数据采集、数据写入路由、质量码转换和诊断上报。它不管理工程模型，不解释业务规则，不保存历史数据。

## 3. 架构上下文

```text
OPC UA 外部系统
↔ hy-service-adapter-opcua
→ hy-service-runtime-state
hy-service-runtime-action
→ hy-service-adapter-opcua
```

## 4. 基本信息

| 项目 | 内容 |
|---|---|
| 服务中文名 | OPC UA 接入服务 |
| 主要调用方 | `runtime-engine`、`runtime-action` |
| 主要依赖服务 | `runtime-state`、`diagnostics-health`、`governance-audit` |
| 主要数据对象 | `OpcUaConnection`、`OpcUaNodeMapping`、`AdapterDataPoint`、`AdapterWriteCommand` |

## 5. 职责与边界

职责包括连接管理、节点读取、订阅采集、写入转发、质量码映射、断线重连和诊断。接入映射模型归工程模型，实时状态归 `runtime-state`，动作授权归 `runtime-action` 和安全服务，历史归 `storage-history`。

## 6. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `OpenConnection` | `OpenOpcUaConnectionRequest` | `AdapterConnectionState` | 打开连接。 |
| `CloseConnection` | `CloseConnectionRequest` | `AdapterConnectionState` | 关闭连接。 |
| `ReadNodes` | `ReadOpcUaNodesRequest` | `AdapterReadResult` | 读取节点。 |
| `SubscribeNodes` | `SubscribeOpcUaNodesRequest` | `AdapterSubscription` | 订阅节点。 |
| `WriteNode` | `AdapterWriteCommand` | `AdapterWriteResult` | 写入节点。 |

事件：`AdapterConnected`、`AdapterDisconnected`、`AdapterDataChanged`、`AdapterWriteSucceeded`、`AdapterWriteFailed`。

## 7. 数据设计

本服务拥有连接状态、订阅状态和协议诊断状态；读取接入映射；向 `runtime-state` 发布状态更新；不得修改工程模型和运行规则。

## 8. 核心流程

```text
数据变化
→ 根据 OpcUaNodeMapping 转换数据类型和质量码
→ 发送 RuntimeState update
→ 发布 AdapterDataChanged
```

## 9. 治理与诊断

支持连接超时、重连、订阅限流、写入超时和连接隔离。指标包括连接数、订阅数、读取延迟、写入成功率、断线次数、重连次数。

## 10. 部署与实例策略

进程名 `hy-service-adapter-opcua`。多实例可按连接或项目分片，同一连接只能由一个实例主控。

## 11. 测试要求

覆盖连接、订阅、读取、写入、断线重连、质量码转换、映射缺失。

## 12. 设计约束

不得保存运行历史；不得绕过 `runtime-action` 执行写入；不得把外部节点结构写死到核心模型。

## 13. 待评审问题

安全策略、连接参数、节点浏览缓存、批量订阅策略需协议接入规范细化。

## 14. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
