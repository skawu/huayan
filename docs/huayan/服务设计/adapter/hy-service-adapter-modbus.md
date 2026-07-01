# hy-service-adapter-modbus 服务设计说明书

> Status: review-draft
> Service: `hy-service-adapter-modbus`
> Category: `adapter`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 文档目的

定义 Modbus 接入服务的职责、边界、交互、数据和待评审问题。

## 2. 服务定位

`hy-service-adapter-modbus` 负责 Modbus TCP/RTU 连接、寄存器读写、轮询调度、质量码转换和诊断上报。它不管理工程模型，不解释业务规则，不保存运行历史。

## 3. 架构上下文

```text
Modbus 设备或网关
↔ hy-service-adapter-modbus
→ hy-service-runtime-state
hy-service-runtime-action
→ hy-service-adapter-modbus
```

## 4. 基本信息

| 项目 | 内容 |
|---|---|
| 服务中文名 | Modbus 接入服务 |
| 主要调用方 | `runtime-engine`、`runtime-action` |
| 主要依赖服务 | `runtime-state`、`diagnostics-health`、`governance-audit` |
| 主要数据对象 | `ModbusConnection`、`ModbusRegisterMapping`、`AdapterDataPoint`、`AdapterWriteCommand` |

## 5. 职责与边界

职责包括连接管理、轮询读取、批量读写、数据类型转换、质量码映射、超时重试、诊断。接入映射归工程模型，实时状态归 `runtime-state`，动作授权归 `runtime-action` 和安全服务。

## 6. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `OpenConnection` | `OpenModbusConnectionRequest` | `AdapterConnectionState` | 打开连接。 |
| `ReadRegisters` | `ReadRegistersRequest` | `AdapterReadResult` | 读取寄存器。 |
| `WriteRegisters` | `AdapterWriteCommand` | `AdapterWriteResult` | 写入寄存器。 |
| `GetConnectionState` | `GetConnectionStateRequest` | `AdapterConnectionState` | 查询连接。 |

事件：`AdapterConnected`、`AdapterDisconnected`、`AdapterDataChanged`、`AdapterPollFailed`、`AdapterWriteFailed`。

## 7. 数据设计

本服务拥有连接状态、轮询任务和协议诊断状态；读取接入映射；向 `runtime-state` 发布状态更新；不得修改工程模型和运行规则。

## 8. 核心流程

```text
轮询周期触发
→ 按 ModbusRegisterMapping 合并读取
→ 转换数据类型和质量码
→ 发送 RuntimeState update
```

## 9. 治理与诊断

支持轮询分组、超时、重试、连接隔离、写入限流和慢设备隔离。指标包括连接数、轮询耗时、读取失败数、写入失败数、超时次数。

## 10. 部署与实例策略

进程名 `hy-service-adapter-modbus`。多实例可按连接或设备分片，同一连接只能一个实例主控。

## 11. 测试要求

覆盖连接、轮询读取、批量读取、写入、超时、重连、质量码转换和映射错误。

## 12. 设计约束

不得保存运行历史；不得绕过动作服务写入；不得把寄存器地址写死在核心服务逻辑中。

## 13. 待评审问题

RTU 串口参数、TCP 连接池、轮询合并策略、字节序和数据类型转换规则需协议接入规范细化。

## 14. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
