# Adapter 开发指南

> 文档编码：HY-DEV-AD-001  
> 文档名称：Adapter 开发指南  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan 外部协议和外部系统接入服务开发  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义新增 `hy-service-adapter-*` 服务的开发规范，确保新增接入服务不破坏 Huayan 的工程模型、运行状态、动作编排和诊断边界。

## 2. Adapter 定位

Adapter 服务负责外部系统连接、数据采集、写入路由、质量码转换和诊断上报。Adapter 不管理工程模型，不保存长期历史，不直接执行用户权限判断，不绕过运行动作服务。

## 3. 标准服务命名

```text
hy-service-adapter-{adapter-name}
```

示例：

```text
hy-service-adapter-opcua
hy-service-adapter-modbus
hy-service-adapter-mqtt
hy-service-adapter-can
hy-service-adapter-rest
```

## 4. 标准接口

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `OpenConnection` | `AdapterConnectionOpenRequest` | `AdapterConnectionState` | 打开连接或通道。 |
| `CloseConnection` | `AdapterConnectionCloseRequest` | `AdapterConnectionState` | 关闭连接或通道。 |
| `ReadData` | `AdapterReadRequest` | `AdapterReadResult` | 主动读取数据。 |
| `SubscribeData` | `AdapterSubscribeRequest` | `AdapterSubscription` | 建立订阅或轮询任务。 |
| `WriteData` | `AdapterWriteCommand` | `AdapterWriteResult` | 执行动作路由来的写入命令。 |
| `GetAdapterState` | `AdapterStateRequest` | `AdapterState` | 查询 Adapter 状态。 |

## 5. 标准数据对象

| 对象 | 字段 |
|---|---|
| `AdapterConnection` | `connectionId`、`adapterType`、`endpoint`、`parameters`、`state` |
| `AdapterMapping` | `mappingId`、`adapterType`、`connectionRef`、`externalAddress`、`targetTag`、`transform` |
| `AdapterDataPoint` | `mappingId`、`targetTag`、`value`、`dataType`、`quality`、`timestamp` |
| `AdapterWriteCommand` | `commandId`、`connectionRef`、`externalAddress`、`value`、`timeoutMs`、`idempotencyKey` |
| `AdapterWriteResult` | `commandId`、`success`、`quality`、`finishedAt`、`errorCode` |

## 6. 与核心服务关系

| 关系 | 要求 |
|---|---|
| 与 engineering-project | 只读取 AdapterMappingModel，不修改工程模型。 |
| 与 runtime-state | 将采集结果写入 runtime-state。 |
| 与 runtime-action | 只接受 runtime-action 路由的写入命令。 |
| 与 storage-history | 不直接写长期历史。 |
| 与 diagnostics-health | 上报连接、采集、写入和质量码异常。 |
| 与 governance-audit | 人工调试写入和配置变更必须审计。 |

## 7. 质量码转换

Adapter 必须将外部系统状态转换为 Huayan 统一质量码：

| 质量码 | 说明 |
|---|---|
| `Good` | 数据有效。 |
| `Bad` | 数据无效。 |
| `Uncertain` | 数据不确定。 |
| `Stale` | 数据过期。 |
| `Disconnected` | 连接断开。 |
| `MappingError` | 映射错误。 |

## 8. 诊断要求

Adapter 必须上报以下诊断事件：

1. 连接失败；
2. 连接断开；
3. 订阅失败；
4. 读取失败；
5. 写入失败；
6. 映射缺失；
7. 数据类型转换失败；
8. 队列积压；
9. 质量码异常。

## 9. 测试要求

| 测试项 | 要求 |
|---|---|
| 连接测试 | 能打开和关闭连接。 |
| 读取测试 | 能读取外部数据并转换为 AdapterDataPoint。 |
| 写入测试 | 能接受 AdapterWriteCommand 并返回结果。 |
| 映射测试 | 映射缺失和类型错误能返回明确错误。 |
| 断线测试 | 断线后状态和诊断正确。 |
| 压力测试 | 高频数据输入下不阻塞核心服务。 |

## 10. V1.0 不支持范围

1. Adapter 不作为内部通用消息总线；
2. Adapter 不保存工程模型；
3. Adapter 不保存长期历史；
4. Adapter 不绕过 runtime-action 执行控制写入；
5. Adapter 不作为行业业务逻辑容器。

## 11. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
