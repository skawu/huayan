> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# Huayan SCADA V1.1.0.0 PRD：Modbus TCP ProtocolAdapter 数据源节点

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

## 1. 产品定位

Modbus TCP 在 Huayan 中不是“协议接入功能”，而是 **ProtocolAdapter 数据源节点**。

它定义的是：

```text
Modbus Device → ProtocolAdapter(ModbusTCP) → DataSourceNode → RuntimeDataBridge → DataFlow
```

Modbus TCP 的价值不是让 UI 直接读寄存器，而是把外部工业设备抽象为统一数据源节点，供 DataFlow、AlarmState、TrendService 复用。

## 2. 背景

V1.0.0.0 主要依赖静态数据和样例数据。V1.1.0.0 需要从“页面展示”进入“运行模型”阶段，其中真实设备数据必须通过统一 ProtocolAdapter 进入 Runtime，而不能让组件、页面或 QML 直接绑定协议。

## 3. 用户场景

集成商在工程模型中定义一个 ModbusTCP 数据源节点：

```text
Node: modbus_pump_station
Adapter: ModbusTCP
Points: pressure / current / running
Output Tags: pump_01_pressure / pump_01_current / pump_01_running
```

Runtime 加载工程后创建 ProtocolAdapter 节点，周期读取寄存器，把结果写入 RuntimeDataBridge。Binding UI 定义的 DataFlow 再把这些 tags 驱动到画面组件。

## 4. 功能范围

### 4.1 ProtocolAdapter 节点定义

- 支持 ModbusTCP adapter 类型。
- 支持 host、port、unitId、pollIntervalMs。
- 支持 enabled 开关。
- Adapter 作为 Runtime 数据源节点注册。

### 4.2 点位到 Tag 映射

- 支持 holding register / input register 的最小只读能力。
- 支持 address、dataType、scale、tagName。
- 支持 number / bool 基础映射。
- 每个点位输出到 RuntimeDataBridge 的 tag cache。

### 4.3 节点状态

- connected
- disconnected
- badConfig
- readError
- stale

### 4.4 与模型服务协同

- DataFlow 消费 Modbus 输出 tags。
- AlarmState 可基于 Modbus 输出 tags 触发状态机。
- TrendService 可对 Modbus 输出 tags 采样。
- QML 不直接连接 Modbus。

### 4.5 验证入口

- 提供 mock、模拟器或文档化验证路径。
- 至少一个测试工程展示 Modbus 数据源节点驱动 DataFlow。

## 5. 不做什么

- 不做完整 Modbus 功能码覆盖。
- 不做写寄存器。
- 不做安全关键控制。
- 不做复杂轮询调度优化。
- 不做生产级断线重连策略。
- 不做协议插件市场。

## 6. 数据模型示例

```json
{
  "dataSources": [
    {
      "id": "modbus_pump_station",
      "type": "protocolAdapter.modbusTcp",
      "host": "127.0.0.1",
      "port": 502,
      "unitId": 1,
      "pollIntervalMs": 1000,
      "points": [
        {
          "name": "pressure",
          "register": "holding",
          "address": 40001,
          "dataType": "number",
          "scale": 0.1,
          "tag": "pump_01_pressure"
        }
      ]
    }
  ]
}
```

## 7. 验收标准

- Runtime 可创建 ModbusTCP ProtocolAdapter 数据源节点。
- Runtime 可从 mock 或测试设备读取至少 3 个点位。
- 点位输出写入 RuntimeDataBridge tags。
- DataFlow 可消费这些 tags 并驱动画面组件。
- 连接失败时节点状态为 disconnected 或 readError，Runtime 不崩溃。
- 配置错误时节点状态为 badConfig，并输出明确日志。
- 文档说明 Modbus TCP 是数据源节点，不是 UI 直连协议。
- 不影响 V1.0.0.0 静态/样例数据链路。

## 8. 建议执行模型

- DeepSeek：ProtocolAdapter 抽象、节点状态、RuntimeDataBridge 边界、PR 审查。
- Trae：mock、配置解析、最小读取链路、样例验证。

## 9. 建议分支

`feature/v1.1-modbus-protocol-adapter`
