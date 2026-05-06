# Huayan SCADA V1.1.0.0 PRD：Modbus TCP 最小闭环

目标版本：V1.1.0.0

文档状态：PRD 草案，供负责人审查与研发排期使用。

边界说明：
- 不回压 V1.0.0.0 发布。
- V1.1.0.0 只建立 Modbus TCP 只读最小闭环。
- 不将 Huayan 包装为完整工业现场 SCADA。

## 背景
V1.0.0.0 主要依赖静态数据和样例数据。V1.1.0.0 需要从样例数据走向真实工业数据接入。Modbus TCP 是常见工业协议，适合作为第一批 RuntimeDataBridge 外部数据源。

## 目标
建立 Modbus TCP 到 RuntimeDataBridge 的只读点位接入最小闭环，使 Runtime 能从 mock 或测试设备读取点位，并通过 bindingModels 驱动画面显示。

## 用户场景
集成商在本地启动 Modbus TCP mock，配置 3 个寄存器点位：压力、电流、运行状态。Runtime 周期读取这些点位，写入 RuntimeDataBridge，泵站样例页面中的数值卡片和状态灯随数据变化。

## 功能范围
### 数据源配置
- 支持 Modbus TCP 数据源定义。
- 支持 host、port、unitId。
- 支持连接启停和基础状态反馈。

### 点位配置
- 支持保持寄存器或输入寄存器读取。
- 支持地址、数据类型、缩放系数、tag 名称映射。
- 支持 number / bool 基础映射。

### RuntimeDataBridge 集成
- 读取结果写入 RuntimeDataBridge tag cache。
- QML 组件仍通过 bindingModels 消费 tag，不直接连接 Modbus。

### 诊断能力
- 连接失败显示 disconnected 或 bad 状态。
- 地址错误、类型错误、超时应有日志输出。
- Runtime 不因 Modbus 异常崩溃。

### 验证样例
- 提供 mock、脚本或文档化验证路径。
- 至少一个样例或测试工程展示 Modbus tag 驱动 UI。

## 不做什么
- 不做完整 Modbus 功能码覆盖。
- 不做写寄存器能力。
- 不做安全关键控制。
- 不做复杂轮询调度优化。
- 不做生产级断线重连策略。
- 不做协议插件市场。

## 配置示例
```json
{
  "dataSources": [
    {
      "id": "modbus_demo",
      "type": "modbusTcp",
      "host": "127.0.0.1",
      "port": 502,
      "unitId": 1,
      "points": [
        {"tag": "pump_01_pressure", "register": "holding", "address": 40001, "dataType": "number", "scale": 0.1},
        {"tag": "pump_01_running", "register": "holding", "address": 40002, "dataType": "bool"}
      ]
    }
  ]
}
```

## 验收标准
- Runtime 可从 Modbus TCP mock 或测试设备读取至少 3 个点位。
- 读取结果能写入 RuntimeDataBridge。
- Runtime 页面能通过 bindingModels 显示这些 tag。
- 连接失败时 Runtime 不崩溃，并输出明确状态或日志。
- 有最小 mock、脚本或文档化验证路径。
- 文档说明 Modbus 点位配置方式。
- 不影响 V1.0.0.0 静态/样例数据链路。

## 建议执行模型
- DeepSeek：协议边界、RuntimeDataBridge 接口、验收设计。
- Trae：mock、配置解析、最小读取链路、样例验证。

## 建议分支
`feature/v1.1-modbus-tcp-minimal`
