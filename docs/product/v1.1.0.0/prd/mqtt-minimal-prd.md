# Huayan SCADA V1.1.0.0 PRD：MQTT 最小闭环

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

边界说明：
- 不回压 V1.0.0.0 发布。
- V1.1.0.0 只建立 MQTT 到 RuntimeDataBridge 的最小闭环。
- 不将 Huayan 包装为完整工业现场 SCADA。

## 背景
MQTT 常用于工业边缘网关、IoT 设备和轻量数据采集。Huayan V1.1.0.0 需要提供一种易于复现的外部数据输入方式，让用户不依赖真实 PLC 也能验证外部消息驱动画面。

## 目标
建立 MQTT topic 到 RuntimeDataBridge tag 的最小闭环，使 Runtime 能订阅 MQTT 消息，将 payload 字段映射为 tag，并通过 bindingModels 驱动画面显示。

## 用户场景
用户启动本地 MQTT broker 或 mock，向 `huayan/demo/pump` 发布 JSON 数据。Runtime 订阅 topic 后解析压力、运行状态、告警标志等字段，并刷新页面中的状态灯和数值卡片。

## 功能范围
### Broker 配置
- 支持 host、port、clientId。
- username/password 可选。
- 支持连接状态反馈。

### Topic 映射
- 支持 topic 到 tag 的配置。
- 支持 JSON payload 字段映射。
- 支持 string、number、bool 基础类型。

### RuntimeDataBridge 集成
- MQTT 消息写入 RuntimeDataBridge tag cache。
- QML 组件通过 bindingModels 消费 tag，不直接连接 MQTT。

### 诊断能力
- broker 不可达、topic 无数据、payload 解析失败应有日志。
- Runtime 不因 MQTT 连接异常或 payload 错误崩溃。

### 验证样例
- 提供本地 mock 或脚本发送 MQTT 消息。
- 至少一个样例或测试工程展示 MQTT tag 驱动 UI。

## 不做什么
- 不做复杂 QoS 策略管理。
- 不做 TLS 证书完整管理。
- 不做云平台专属适配。
- 不做复杂 JSONPath 表达式。
- 不做消息持久化。
- 不做生产级断线重连策略。

## 配置示例
```json
{
  "dataSources": [
    {
      "id": "mqtt_demo",
      "type": "mqtt",
      "host": "127.0.0.1",
      "port": 1883,
      "clientId": "huayan-runtime-demo",
      "mappings": [
        {"topic": "huayan/demo/pump", "field": "pressure", "tag": "pump_01_pressure", "dataType": "number"},
        {"topic": "huayan/demo/pump", "field": "running", "tag": "pump_01_running", "dataType": "bool"}
      ]
    }
  ]
}
```

## 验收标准
- MQTT topic 数据可更新至少 3 个 RuntimeDataBridge tags。
- Runtime 页面可通过 bindingModels 显示 MQTT 数据。
- 支持 JSON payload 的基础字段映射。
- broker 不可用或断线时 Runtime 不崩溃。
- payload 解析失败有明确日志。
- 有 mock、脚本或文档化验证路径。
- 文档说明 topic 到 tag 的映射方式。
- 不影响 V1.0.0.0 静态/样例数据链路。

## 建议执行模型
- DeepSeek：数据源抽象、质量门槛、PR 审查。
- Trae：MQTT 接入实现、mock、样例验证。

## 建议分支
`feature/v1.1-mqtt-minimal`
