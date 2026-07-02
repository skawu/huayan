---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# 接入域微服务开发输入规格

> 文档编码：HY-MSDI-AD-001  
> 文档名称：接入域微服务开发输入规格  
> 状态：正式发布  
> 适用范围：adapter 域后台微服务代码开发输入

## 1. 文档目的

本文档定义 Huayan adapter 域后台微服务的开发输入。adapter 服务负责外部协议或外部系统接入、数据采集、写入路由、质量码转换和诊断上报。

adapter 服务不管理工程模型，不保存长期历史，不执行设计期资产管理，不绕过动作服务直接执行控制写入。

## 2. 服务清单

| 服务 | 主责 |
|---|---|
| `hy-service-adapter-simulation` | 模拟数据源、模拟写入、离线验证。 |
| `hy-service-adapter-rest` | REST 外部系统读写。 |
| `hy-service-adapter-mqtt` | MQTT 消息订阅、发布和映射。 |
| `hy-service-adapter-modbus` | Modbus TCP 连接、寄存器读写和映射。 |
| `hy-service-adapter-opcua` | OPC UA 节点浏览、订阅和写入。 |
| `hy-service-adapter-can` | CAN 通道接入和帧映射。 |
| `hy-service-adapter-video` | 图像通道接入、视频状态和控制入口映射。 |

## 3. 通用数据对象

| 对象 | 字段 |
|---|---|
| `AdapterConnection` | `connectionId`、`adapterType`、`endpoint`、`parameters`、`state`、`createdAt`。 |
| `AdapterMapping` | `mappingId`、`adapterType`、`connectionRef`、`externalAddress`、`targetTag`、`dataType`、`transform`。 |
| `AdapterDataPoint` | `mappingId`、`targetTag`、`value`、`dataType`、`quality`、`timestamp`。 |
| `AdapterWriteCommand` | `commandId`、`connectionRef`、`externalAddress`、`value`、`timeoutMs`、`idempotencyKey`。 |
| `AdapterWriteResult` | `commandId`、`success`、`quality`、`finishedAt`、`errorCode`、`message`。 |
| `AdapterState` | `adapterType`、`connectionId`、`state`、`lastError`、`updatedAt`。 |

## 4. 通用接口契约

| 方法 | 请求对象 | 响应对象 | 权限点 | 审计 |
|---|---|---|---|---:|
| `OpenConnection` | `AdapterConnectionOpenRequest` | `AdapterConnectionState` | `adapter.connection.open` | 是 |
| `CloseConnection` | `AdapterConnectionCloseRequest` | `AdapterConnectionState` | `adapter.connection.close` | 是 |
| `ReadData` | `AdapterReadRequest` | `AdapterReadResult` | `adapter.data.read` | 否 |
| `SubscribeData` | `AdapterSubscribeRequest` | `AdapterSubscription` | `adapter.data.subscribe` | 否 |
| `WriteData` | `AdapterWriteCommand` | `AdapterWriteResult` | `adapter.data.write` | 是 |
| `GetAdapterState` | `AdapterStateRequest` | `AdapterState` | `adapter.state.read` | 否 |
| `ValidateMapping` | `AdapterMappingValidationRequest` | `AdapterMappingValidationResult` | `adapter.mapping.validate` | 否 |

## 5. 质量码

| 质量码 | 说明 |
|---|---|
| `Good` | 数据有效。 |
| `Bad` | 数据无效。 |
| `Uncertain` | 数据不确定。 |
| `Stale` | 数据过期。 |
| `Disconnected` | 连接断开。 |
| `MappingError` | 映射错误。 |
| `WriteRejected` | 写入被拒绝。 |

## 6. 通用事件契约

| 事件 | 触发条件 |
|---|---|
| `AdapterConnectionOpened` | 连接打开成功。 |
| `AdapterConnectionClosed` | 连接关闭。 |
| `AdapterConnectionFailed` | 连接失败。 |
| `AdapterDataReceived` | 接收到有效数据。 |
| `AdapterDataQualityChanged` | 数据质量变化。 |
| `AdapterWriteSucceeded` | 写入成功。 |
| `AdapterWriteFailed` | 写入失败。 |
| `AdapterMappingInvalid` | 映射非法。 |

## 7. 通用错误码

| 错误码 | 说明 |
|---|---|
| `ADAPTER_PARAM_ERROR` | 参数非法。 |
| `ADAPTER_CONNECTION_FAILED` | 连接失败。 |
| `ADAPTER_CONNECTION_NOT_FOUND` | 连接不存在。 |
| `ADAPTER_READ_FAILED` | 读取失败。 |
| `ADAPTER_WRITE_FAILED` | 写入失败。 |
| `ADAPTER_MAPPING_INVALID` | 映射非法。 |
| `ADAPTER_DATA_TYPE_MISMATCH` | 数据类型不匹配。 |
| `ADAPTER_TIMEOUT` | 操作超时。 |
| `ADAPTER_UNSUPPORTED_OPERATION` | 操作不受支持。 |

## 8. 各服务专属输入

### 8.1 simulation

| 项目 | 内容 |
|---|---|
| 连接参数 | `simulationProfile`、`seed`、`updateIntervalMs`。 |
| 专属接口 | `LoadSimulationProfile`、`SetSimulationValue`、`ResetSimulation`。 |
| 测试 | 无外部设备时可生成稳定模拟数据；写入模拟值后状态可读。 |

### 8.2 rest

| 项目 | 内容 |
|---|---|
| 连接参数 | `baseUrl`、`authType`、`headers`、`timeoutMs`。 |
| 外部地址 | URL path、query、JSON path。 |
| 专属接口 | `TestRestEndpoint`、`ReloadRestMapping`。 |
| 测试 | HTTP 错误码映射正确；超时返回明确错误。 |

### 8.3 mqtt

| 项目 | 内容 |
|---|---|
| 连接参数 | `brokerUrl`、`clientId`、`usernameRef`、`passwordRef`、`qos`。 |
| 外部地址 | topic、payload path。 |
| 专属接口 | `PublishMessage`、`ReloadTopicMapping`。 |
| 测试 | topic 订阅、消息解析、质量码、断线重连。 |

### 8.4 modbus

| 项目 | 内容 |
|---|---|
| 连接参数 | `host`、`port`、`unitId`、`timeoutMs`、`byteOrder`。 |
| 外部地址 | registerType、address、count、scale。 |
| 专属接口 | `ReadRegister`、`WriteRegister`、`ValidateRegisterMapping`。 |
| 测试 | 读写寄存器、地址越界、类型转换、超时。 |

### 8.5 opcua

| 项目 | 内容 |
|---|---|
| 连接参数 | `endpointUrl`、`securityMode`、`securityPolicy`、`userToken`。 |
| 外部地址 | nodeId、namespace、attribute。 |
| 专属接口 | `BrowseNodes`、`SubscribeNode`、`WriteNode`。 |
| 测试 | 节点读取、订阅、写入、断线恢复。 |

### 8.6 can

| 项目 | 内容 |
|---|---|
| 连接参数 | `channel`、`baudRate`、`frameFormat`、`filter`。 |
| 外部地址 | frameId、byteOffset、bitOffset、length、scale。 |
| 专属接口 | `OpenCanChannel`、`SendCanFrame`、`ReloadFrameMapping`。 |
| 测试 | 帧解析、帧发送、映射错误、总线断开。 |

### 8.7 video

| 项目 | 内容 |
|---|---|
| 连接参数 | `streamUrl`、`protocol`、`channelId`、`authRef`。 |
| 外部地址 | channelId、streamPath、controlPath。 |
| 专属接口 | `OpenVideoChannel`、`GetVideoChannelState`、`SendVideoControl`。 |
| 测试 | 通道状态、控制路由、离线诊断。 |

## 9. 通用配置项

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | 对应服务名称 | 服务名称。 |
| `adapterRoot` | string | `/userdata/huayan/adapter` | adapter 根目录。 |
| `connectionRoot` | string | `/userdata/huayan/adapter/connections` | 连接配置目录。 |
| `diagnosticsEnabled` | bool | `true` | 诊断上报开关。 |
| `writeTimeoutMs` | int | `3000` | 写入默认超时。 |
| `logLevel` | string | `info` | 日志级别。 |

## 10. 测试验收

1. 连接打开和关闭测试通过；
2. 读取数据并转换为统一状态值；
3. 写入命令具备幂等控制；
4. 映射缺失返回明确错误；
5. 数据类型不匹配返回明确错误；
6. 断线诊断事件正确；
7. adapter 不保存长期历史；
8. adapter 不绕过动作服务执行控制写入。
