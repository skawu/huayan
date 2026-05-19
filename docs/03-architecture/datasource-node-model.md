# DataSourceNode 最小模型

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-19
> 关联：#151、#273、#152

## 模型定位

DataSourceNode 是 ProjectDocument 中定义外部数据来源的最小模型。每个 DataSourceNode 描述一类协议的连接配置和点位映射。

DataSourceNode 不包含实时协议实现，只包含配置和元数据。协议实现由对应的 Adapter（如 ModbusAdapter）负责。

## 最小字段

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| id | string | ✅ | 数据源唯一标识 |
| type | string | ✅ | 数据源类型：`static` / `mock` / `modbusTcp` |
| name | string | | 数据源名称，用于日志和 UI |
| enabled | bool | | 是否启用，默认 true |
| config | object | | 协议特定配置（host/port/retry 等） |
| tagMappings | array | | 点位映射列表 |

### tagMappings 字段

| 字段 | 类型 | 必需 | 说明 |
|------|------|------|------|
| tagName | string | ✅ | 关联的 tag 名称 |
| address | int | ✅ | 寄存器地址（Modbus） |
| quantity | int | | 寄存器数量，默认 1 |
| slaveId | int | | 从站 ID，默认 1 |
| registerType | string | | 寄存器类型：`holding`/`input`/`coil` |
| dataType | string | | 数据类型：`uint16`/`int16`/`uint32`/`int32`/`float32` |
| scale | double | | 缩放系数，默认 1.0 |
| offset | double | | 偏移量，默认 0.0 |

## 三种数据源类型

### static

适用于恒定值的测试场景。Adapter 以固定频率返回预设值。

```json
{
  "id": "static-temp",
  "type": "static",
  "name": "温度恒定模拟",
  "enabled": true,
  "config": {
    "values": { "temperature": 23.5, "pressure": 0.8 }
  }
}
```

### mock

适用于 Quality 状态验证场景。通过 `MockTagService` 提供固定值、周期变化值和 Quality 状态变化。

```json
{
  "id": "mock-quality",
  "type": "mock",
  "name": "质量变化模拟",
  "enabled": true,
  "config": {
    "points": [
      { "name": "temperature", "dataType": "double", "simulation": "periodic" },
      { "name": "pressure", "dataType": "double", "simulation": "fixed" },
      { "name": "motor_status", "dataType": "string", "simulation": "periodic" },
      { "name": "quality_check", "dataType": "double", "simulation": "quality-change" }
    ]
  }
}
```

### modbusTcp

适用于真实 Modbus TCP 设备连接。

```json
{
  "id": "modbus-pump",
  "type": "modbusTcp",
  "name": "水泵 Modbus",
  "enabled": true,
  "config": {
    "host": "192.168.1.100",
    "port": 502,
    "timeoutMs": 1000,
    "retryCount": 3,
    "reconnectIntervalMs": 5000,
    "pollingIntervalMs": 1000
  },
  "tagMappings": [
    { "tagName": "pump_pressure", "address": 0, "quantity": 1,
      "registerType": "holding", "dataType": "uint16", "scale": 0.1 },
    { "tagName": "pump_status", "address": 1, "quantity": 1,
      "registerType": "coil" }
  ]
}
```

## 数据流关系

```text
DataSourceNode → Config → ProtocolAdapter → tagValueReceived
                                                   ↓
                                              RuntimeDataBridge
                                                   ↓
                                              TagService (tag + quality)
                                                   ↓
                                              BindingEngine → UI Property
```

- DataSourceNode.tagMappings 中的 `tagName` 与 ProjectDocument.tags 中的 `name` 对应
- DataSourceNode.config 被 ProtocolAdapter.configure() 消费
- DataSourceNode 本身不直接参与 Runtime 数据流，它只提供配置入口

## 与 #273 的一致性

DataSourceNode 位于 ProjectDocument 的 `dataSources` 字段中：

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Runtime Minimal Demo",
  "dataSources": [
    {
      "id": "mock-quality",
      "type": "mock",
      "name": "质量变化模拟",
      "enabled": true,
      "tagMappings": []
    }
  ],
  "tags": [...],
  "pages": [...]
}
```

## 当前实现状态

- C++ 类 `DataSourceNode`：已实现（shared/core/project/datasourcenode.h/cpp）
- 单元测试：test_datasourcenode（11 用例，覆盖序列化和错误处理）
- ProjectDocument 顶层示例中的 dataSources 占位：待补充
