# Protocols 协议层（ADR-006）

`src/protocols` 是**受控基础设施适配层**：定义协议无关契约（canonical），并收口 Modbus、MQTT、OPC UA 等工业协议实现。

## 目录结构

```
src/protocols/
├── include/huayan/protocols/
│   └── IProtocolAdapter.h      # canonical 契约（Qt-free；值类型用 Huayan::Core::HyValue）
├── mqtt/
│   ├── PahoMqttAdapter.h/.cpp  # MQTT 适配器（wrapper over 既有网关实现；ADR-006 最小安全起步）
│   └── CMakeLists.txt          # target: hy_protocols_mqtt
├── modbus/                     # 待归位（网关侧仍为 README 桩）
├── opcua/                      # 待归位（网关侧仍为 README 桩）
├── can/                        # 待归位
└── CMakeLists.txt
```

## 契约与实现

- **契约（headless，Qt-free）**：`huayan::protocols::IProtocolAdapter` + `MqttAdapterConfig` / `ModbusAdapterConfig`。值类型复用 `Huayan::Core::HyValue`（避免第二套值规范源）。
- **实现目标**：每个协议一个子目录，从 `hy_protocols` 契约派生；传输依赖经受控 wrapper 引入，领域/应用层不得直接依赖厂商 SDK。
- **当前进度**：仅 MQTT 已以 wrapper 方式归位（`hy_protocols_mqtt`，组合既有 `hy_gateway` 的 `HyMqttAdapter`）。Modbus/OPC UA/CA 网关实现尚为 README 桩，待后续 Atomic Task 归位。

## 与既有实现的归位关系

既有协议实现散落在 `src/gateways/adapters/`（真实传输，如 `HyMqttAdapter`）、`src/adapters/`（hy_adapters）、`src/qt-shared/core/services/`（QObject 版 `IProtocolAdapter`、`DataSourceManager`）。`src/protocols` 是 ADR-006 指定的 canonical 家；迁移顺序、对消费方影响与回滚方式见：

→ `architecture-blueprint/T5-protocol-unification-migration.md`

## Targets

- `hy_protocols`（INTERFACE）：canonical 契约。
- `hy_protocols_mqtt`（STATIC）：MQTT 实现（wrapper）。

