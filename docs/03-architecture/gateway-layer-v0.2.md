# Huayan Gateway Layer V0.2

状态：canonical-draft  
更新时间：2026-06-16

## 1. 定位

Gateway Layer 是 Huayan 的协议接入框架，用于将外部协议数据转换为 Huayan 内部实时运行数据通道。

`gateways/` 是标准 C++ 网关框架和适配器库形态，不是 UI 层，也不是工程模型层。

独立部署的服务入口仍然使用 `services/hy-adapter-*` 平齐目录。

## 2. 目录结构

```text
gateways/
├─ core/
│  ├─ HyGatewayAdapter.h
│  ├─ HyGatewayRegistry.h
│  └─ HyGatewayRuntime.h
├─ model/
│  ├─ HyProtocolMessage.h
│  ├─ HyDeviceEndpoint.h
│  └─ HyGatewayConfig.h
├─ bus/
│  └─ HyGatewayBusBridge.h
└─ adapters/
   ├─ mqtt/
   ├─ modbus/
   ├─ opcua/
   └─ can/
```

## 3. 数据流

```text
External protocol
  -> HyGatewayAdapter
  -> HyProtocolMessage
  -> HyGatewayRuntime
  -> HyGatewayBusBridge
  -> HyEmbeddedBus
  -> HyTagService
  -> HyBindingService
  -> Runtime Bridge
  -> UI
```

## 4. 职责边界

### HyGatewayAdapter

- 只负责协议数据到 `HyProtocolMessage` 的转换。
- 不直接写 `HyTagService`。
- 不包含 UI 逻辑。
- 不解析工程模型。
- 不写历史库。

### HyGatewayRuntime

- 管理 adapter 生命周期。
- 接收 adapter 输出的 `HyProtocolMessage`。
- 通过 `HyGatewayBusBridge` 写入 `HyEmbeddedBus`。

### HyGatewayBusBridge

- 将 `HyProtocolMessage` 转换为 `HyBusMessage`。
- 是 Gateway Layer 和平台实时运行通道之间的边界。

## 5. Sparkplug 边界

Sparkplug 可作为 MQTT 实时运行数据的外部协议语义之一，但不作为 Huayan 所有数据的通用传输协议。

不走 Sparkplug 的内容：

- 工程文件
- 运行包
- 部署包
- 资源文件
- 视频流
- 音频流
- 历史批量查询
- 用户登录与权限管理

## 6. 合规要求

`gateways/` 默认使用标准 C++20，不依赖 Qt。

第三方协议库进入实现前必须经过许可证审查，避免 GPL-only、Commercial-only 或许可证不可控依赖进入核心链路。

## 7. 当前 V0.2 实现

当前已实现：

- `hy_gateway` 静态库目标。
- `HyProtocolMessage`。
- `HyGatewayAdapter`。
- `HyGatewayRuntime`。
- `HyGatewayBusBridge`。
- `HyMqttAdapter` 最小无外部依赖实现。
- `hy_gateway_mqtt_flow_test` smoke test。

当前 `HyMqttAdapter` 只提供标准 C++ 模拟入口，后续接入真实 MQTT 客户端前必须先完成依赖许可证审查。
