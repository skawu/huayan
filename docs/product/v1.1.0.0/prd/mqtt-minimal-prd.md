> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# Huayan SCADA V1.1.0.0 PRD：MQTT ProtocolAdapter 数据源节点

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

## 1. 产品定位

MQTT 在 Huayan 中不是“消息协议接入功能”，而是 **ProtocolAdapter 数据源节点**。

它定义的是：

```text
MQTT Broker / Topic → ProtocolAdapter(MQTT) → DataSourceNode → RuntimeDataBridge → DataFlow
```

MQTT 的价值是把边缘网关、IoT 设备或消息总线抽象为统一数据源节点，而不是让页面或组件直接订阅 topic。

## 2. 背景

V1.1.0.0 需要把外部消息输入纳入统一运行模型。MQTT 易于本地 mock 和社区复现，适合作为 ProtocolAdapter 模型的轻量验证路径。

## 3. 用户场景

用户在工程中定义 MQTT 数据源节点：

```text
Node: mqtt_pump_gateway
Adapter: MQTT
Topic: huayan/demo/pump
Fields: pressure / running / alarm
Output Tags: pump_01_pressure / pump_01_running / pump_01_alarm
```

Runtime 连接 broker 后订阅 topic，解析 payload，把字段写入 RuntimeDataBridge。DataFlow、AlarmState 和 TrendService 再复用这些 tag。

## 4. 功能范围

### 4.1 ProtocolAdapter 节点定义

- 支持 MQTT adapter 类型。
- 支持 host、port、clientId。
- username/password 可选。
- 支持 enabled 开关。
- Adapter 作为 Runtime 数据源节点注册。

### 4.2 Topic 到 Tag 映射

- 支持 topic 配置。
- 支持 JSON payload 字段映射。
- 支持 string / number / bool 基础类型。
- 映射输出到 RuntimeDataBridge tag cache。

### 4.3 节点状态

- connected
- disconnected
- badConfig
- parseError
- stale

### 4.4 与模型服务协同

- DataFlow 消费 MQTT 输出 tags。
- AlarmState 可基于 MQTT 输出 tags 触发状态机。
- TrendService 可对 MQTT 输出 tags 采样。
- QML 不直接订阅 MQTT topic。

### 4.5 验证入口

- 提供本地 mock 或脚本发送 MQTT 消息。
- 至少一个测试工程展示 MQTT 数据源节点驱动 DataFlow。

## 5. 不做什么

- 不做复杂 QoS 策略管理。
- 不做 TLS 证书完整管理。
- 不做云平台专属适配。
- 不做复杂 JSONPath 表达式。
- 不做消息持久化。
- 不做生产级断线重连策略。

## 6. 数据模型示例

```json
{
  "dataSources": [
    {
      "id": "mqtt_pump_gateway",
      "type": "protocolAdapter.mqtt",
      "host": "127.0.0.1",
      "port": 1883,
      "clientId": "huayan-runtime-demo",
      "mappings": [
        {
          "topic": "huayan/demo/pump",
          "field": "pressure",
          "tag": "pump_01_pressure",
          "dataType": "number"
        }
      ]
    }
  ]
}
```

## 7. 验收标准

- Runtime 可创建 MQTT ProtocolAdapter 数据源节点。
- MQTT topic 数据可更新至少 3 个 RuntimeDataBridge tags。
- DataFlow 可消费这些 tags 并驱动画面组件。
- broker 不可用时节点状态为 disconnected，Runtime 不崩溃。
- payload 解析失败时节点状态为 parseError，并输出明确日志。
- 有 mock、脚本或文档化验证路径。
- 文档说明 MQTT 是数据源节点，不是 UI 直连协议。
- 不影响 V1.0.0.0 静态/样例数据链路。

## 8. 建议执行模型

- DeepSeek：ProtocolAdapter 抽象、数据源节点状态、质量门槛、PR 审查。
- Trae：MQTT 接入实现、mock、样例验证。

## 9. 建议分支

`feature/v1.1-mqtt-protocol-adapter`
