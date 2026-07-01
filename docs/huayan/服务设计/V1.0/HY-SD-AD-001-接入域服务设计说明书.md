# 接入域服务设计说明书

> 文档编码：HY-SD-AD-001  
> 文档名称：接入域服务设计说明书  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan adapter 域后台微服务  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan 接入域后台微服务的职责边界、交互接口、数据对象、事件、部署和测试要求。

## 2. 架构原则

接入域服务按协议或外部系统拆分，负责连接、采集、写入路由、质量码转换和诊断。接入映射模型属于工程模型，实时状态属于运行状态服务，动作授权和互锁属于运行动作服务。

## 3. 服务清单

| 服务编码 | 服务名称 | 中文名 |
|---|---|---|
| HY-SD-AD-OPCUA-012 | `hy-service-adapter-opcua` | OPC UA 接入服务 |
| HY-SD-AD-MODBUS-013 | `hy-service-adapter-modbus` | Modbus 接入服务 |
| HY-SD-AD-MQTT-014 | `hy-service-adapter-mqtt` | MQTT 接入服务 |
| HY-SD-AD-CAN-015 | `hy-service-adapter-can` | CAN 接入服务 |
| HY-SD-AD-REST-016 | `hy-service-adapter-rest` | REST 接入服务 |
| HY-SD-AD-VIDEO-017 | `hy-service-adapter-video` | 图像通道接入服务 |
| HY-SD-AD-SIMULATION-018 | `hy-service-adapter-simulation` | 模拟接入服务 |

## 4. 统一接口和数据

| 方法 | 请求数据 | 响应数据 | 说明 |
|---|---|---|---|
| `OpenConnection` | `AdapterConnectionOpenRequest` | `AdapterConnectionState` | 打开外部连接或通道。 |
| `CloseConnection` | `AdapterConnectionCloseRequest` | `AdapterConnectionState` | 关闭外部连接或通道。 |
| `ReadData` | `AdapterReadRequest` | `AdapterReadResult` | 主动读取外部数据。 |
| `SubscribeData` | `AdapterSubscribeRequest` | `AdapterSubscription` | 建立外部数据订阅或周期采集。 |
| `WriteData` | `AdapterWriteCommand` | `AdapterWriteResult` | 执行动作服务路由来的写入命令。 |
| `GetAdapterState` | `AdapterStateRequest` | `AdapterState` | 查询接入服务状态。 |

| 数据对象 | 字段 |
|---|---|
| `AdapterConnection` | `connectionId`、`adapterType`、`endpoint`、`parameters`、`state` |
| `AdapterMapping` | `mappingId`、`adapterType`、`connectionRef`、`externalAddress`、`targetTag`、`transform` |
| `AdapterDataPoint` | `mappingId`、`targetTag`、`value`、`dataType`、`quality`、`timestamp` |
| `AdapterWriteCommand` | `commandId`、`connectionRef`、`externalAddress`、`value`、`timeoutMs`、`idempotencyKey` |
| `AdapterWriteResult` | `commandId`、`success`、`quality`、`finishedAt`、`errorCode` |

## 5. 各服务专属设计

| 服务编码 | 专属接口 | 专属数据对象 | 事件 |
|---|---|---|---|
| HY-SD-AD-OPCUA-012 | `BrowseNodes`、`ReadNodes`、`SubscribeNodes`、`WriteNode` | `OpcUaConnection`、`OpcUaNodeMapping` | `AdapterConnected`、`AdapterDisconnected`、`AdapterDataChanged`、`AdapterWriteFailed` |
| HY-SD-AD-MODBUS-013 | `ReadRegisters`、`WriteRegisters`、`GetPollState` | `ModbusConnection`、`ModbusRegisterMapping` | `AdapterConnected`、`AdapterDisconnected`、`AdapterDataChanged`、`AdapterPollFailed` |
| HY-SD-AD-MQTT-014 | `SubscribeTopics`、`PublishMessage`、`GetTopicState` | `MqttConnection`、`MqttTopicMapping` | `AdapterConnected`、`AdapterDisconnected`、`MqttMessageReceived`、`AdapterWriteFailed` |
| HY-SD-AD-CAN-015 | `OpenChannel`、`SendFrame`、`GetChannelState` | `CanChannel`、`CanFrameMapping` | `AdapterConnected`、`AdapterDisconnected`、`CanFrameReceived`、`AdapterWriteFailed` |
| HY-SD-AD-REST-016 | `PollEndpoint`、`CallEndpoint`、`ExecuteRestWrite` | `RestConnection`、`RestEndpointMapping` | `AdapterConnected`、`AdapterDisconnected`、`RestCallSucceeded`、`RestCallFailed` |
| HY-SD-AD-VIDEO-017 | `OpenVideoConnection`、`ListVideoChannels`、`GetVideoChannelState`、`ResolveStreamRef`、`ExecuteVideoAction` | `VideoConnection`、`VideoChannelMapping`、`VideoStreamRef`、`VideoActionCommand` | `VideoChannelOnline`、`VideoChannelOffline`、`VideoStreamChanged`、`VideoActionFailed` |
| HY-SD-AD-SIMULATION-018 | `LoadSimulationScenario`、`StartSimulation`、`StopSimulation`、`SetSimulatedValue`、`GetSimulationState` | `SimulationScenario`、`SimulationPoint`、`SimulationRuntimeState` | `SimulationStarted`、`SimulationStopped`、`SimulationValueChanged` |

## 6. 权限、审计与诊断

接入服务的写入命令必须来自 `hy-service-runtime-action`，普通采集不记录审计，写入命令、连接配置变更和人工调试操作必须记录审计。诊断指标包括连接状态、读取延迟、写入成功率、断线次数、队列积压和质量码异常数量。

## 7. 部署与测试

接入域服务统一数据目录为 `/userdata/huayan/adapter/{adapter-type}`，日志目录为 `/userdata/huayan/logs/{service-name}`。测试覆盖连接、读取、订阅、写入、断线恢复、映射缺失、质量码转换和动作路由。

## 8. V1.0 不支持范围

1. 不设置大而全 adapter gateway；
2. 不支持协议热插拔插件机制；
3. adapter 服务不承担工程模型编辑；
4. adapter 服务不承担长期历史存储。

## 9. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
