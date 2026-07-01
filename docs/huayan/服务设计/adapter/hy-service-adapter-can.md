# hy-service-adapter-can 服务设计说明书

> Status: review-draft
> Service: `hy-service-adapter-can`
> Category: `adapter`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 文档目的

定义 CAN 接入服务的职责、边界、交互、数据和待评审问题。

## 2. 服务定位

`hy-service-adapter-can` 负责 CAN 通道管理、帧收发、帧解析、状态映射、动作写入转发和诊断。它不管理工程模型，不保存运行历史，不把具体项目协议写死在核心服务边界中。

## 3. 架构上下文

```text
CAN 总线设备
↔ hy-service-adapter-can
→ hy-service-runtime-state
hy-service-runtime-action
→ hy-service-adapter-can
```

## 4. 基本信息

| 项目 | 内容 |
|---|---|
| 服务中文名 | CAN 接入服务 |
| 主要调用方 | `runtime-engine`、`runtime-action` |
| 主要依赖服务 | `runtime-state`、`diagnostics-health`、`governance-audit` |
| 主要数据对象 | `CanChannel`、`CanFrameMapping`、`AdapterDataPoint`、`AdapterWriteCommand` |

## 5. 职责与边界

职责包括 CAN 通道打开关闭、帧接收、帧发送、帧解析、质量码映射、总线诊断。帧映射归工程模型，实时状态归 `runtime-state`，动作授权归 `runtime-action` 和安全服务。

## 6. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `OpenChannel` | `OpenCanChannelRequest` | `AdapterConnectionState` | 打开 CAN 通道。 |
| `CloseChannel` | `CloseChannelRequest` | `AdapterConnectionState` | 关闭 CAN 通道。 |
| `SendFrame` | `AdapterWriteCommand` | `AdapterWriteResult` | 发送 CAN 帧。 |
| `GetChannelState` | `GetChannelStateRequest` | `AdapterConnectionState` | 查询通道状态。 |

事件：`AdapterConnected`、`AdapterDisconnected`、`CanFrameReceived`、`AdapterWriteSucceeded`、`AdapterWriteFailed`。

## 7. 数据设计

本服务拥有通道状态、收发队列状态和协议诊断状态；读取 CAN 映射；向 `runtime-state` 发布状态更新；不得修改工程模型和运行规则。

## 8. 核心流程

```text
收到 CAN 帧
→ 按 CanFrameMapping 解析字段
→ 转换数据类型和质量码
→ 发送 RuntimeState update
```

## 9. 治理与诊断

支持通道隔离、收发队列限流、错误帧统计、超时诊断和写入限流。

## 10. 部署与实例策略

进程名 `hy-service-adapter-can`。默认按通道单主，多实例需明确物理通道归属。

## 11. 测试要求

覆盖通道打开、帧接收、帧解析、帧发送、队列溢出、映射缺失和质量码转换。

## 12. 设计约束

不得把具体项目协议硬编码；不得保存历史；不得绕过动作服务发送控制帧。

## 13. 待评审问题

CAN FD 支持、帧编码规则、总线错误诊断、项目协议扩展方式需接入规范细化。

## 14. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
