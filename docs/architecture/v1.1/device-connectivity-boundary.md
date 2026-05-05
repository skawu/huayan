# V1.1 设备接入边界（Modbus/MQTT 接口层，不实现）

> **文档状态**: 架构边界定义  
> **目标版本**: V1.1  
> **核心原则**: 定义接口层边界，不实现具体协议驱动

---

## 1. 文档目的

本文档定义 V1.1 中设备接入层的架构边界，明确：

- 设备接入层在整体架构中的位置
- Modbus/MQTT 协议适配器的接口契约
- V1.1 中哪些做、哪些不做
- 协议数据到 Tag 系统的映射策略

---

## 2. 架构位置

```
┌─────────────────────────────────────────────────────────────┐
│                    上层应用（UI 层）                          │
│  ┌──────────┐  ┌──────────┐  ┌──────────┐                  │
│  │ Widget   │  │ Binding  │  │ Action   │                  │
│  │ 渲染     │  │ Engine   │  │ Engine   │                  │
│  └──────────┘  └──────────┘  └──────────┘                  │
│         │            │             │                        │
│         ▼            ▼             ▼                        │
│  ┌─────────────────────────────────────────────────────┐   │
│  │              RuntimeDataBridge                       │   │
│  │  - tags 内存态管理                                    │   │
│  │  - getTagValue / setTagValue                         │   │
│  │  - tagValueChanged 信号                              │   │
│  └─────────────────────┬───────────────────────────────┘   │
│                        │                                    │
│                        ▼                                    │
│  ┌─────────────────────────────────────────────────────┐   │
│  │              ITagService 接口                        │   │
│  │  - 统一 tag 读写抽象                                  │   │
│  └─────────────────────┬───────────────────────────────┘   │
│                        │                                    │
│          ┌─────────────┴─────────────┐                     │
│          ▼                           ▼                     │
│  ┌──────────────┐          ┌──────────────────┐           │
│  │ MockTag      │          │ StaticTagService  │           │
│  │ Service      │          │ (JSON 文件加载)    │           │
│  └──────────────┘          └──────────────────┘           │
│                                                             │
│  ═════════════════════ V1.1 边界 ═══════════════════════    │
│                                                             │
│  ┌─────────────────────────────────────────────────────┐   │
│  │          协议适配器层（V1.1 只定义接口）              │   │
│  │                                                     │   │
│  │  ┌──────────────┐    ┌──────────────┐              │   │
│  │  │ Modbus       │    │ MQTT         │   ...        │   │
│  │  │ Adapter      │    │ Adapter      │              │   │
│  │  │ (接口定义)    │    │ (接口定义)    │              │   │
│  │  └──────────────┘    └──────────────┘              │   │
│  └─────────────────────────────────────────────────────┘   │
│                        │                                    │
│                        ▼                                    │
│  ┌─────────────────────────────────────────────────────┐   │
│  │              物理设备 / 外部系统                      │   │
│  │  Modbus TCP/RTU   ·   MQTT Broker   ·   ...         │   │
│  └─────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────┘
```

---

## 3. V1.1 边界原则

### 3.1 核心立场

> **V1.1 不实现任何真实协议驱动。**  
> **V1.1 只定义协议适配器的接口契约和接入位置。**

### 3.2 为什么 V1.1 不做

| 原因 | 说明 |
|------|------|
| 优先级 | V1.1 优先完成 Binding/Action 结构化模型闭环 |
| 依赖 | 协议驱动需要独立的连接管理、重连、超时等机制 |
| 测试 | 真实协议驱动需要硬件或模拟器环境 |
| 稳定性 | 协议层稳定性需要独立验证周期 |

### 3.3 V1.1 做什么

| 事项 | 说明 |
|------|------|
| 定义 IProtocolAdapter 接口 | 统一协议适配器抽象 |
| 定义 Modbus 适配器接口契约 | Modbus TCP/RTU 参数契约 |
| 定义 MQTT 适配器接口契约 | MQTT 客户端参数契约 |
| 定义协议配置数据模型 | 协议配置在工程模型中的位置 |
| 定义协议数据 → Tag 映射策略 | 协议数据如何写入 ITagService |

---

## 4. 协议适配器接口契约

### 4.1 IProtocolAdapter（通用抽象）

```cpp
class IProtocolAdapter : public QObject {
  Q_OBJECT
public:
  // 生命周期
  virtual bool connect() = 0;           // 建立连接
  virtual void disconnect() = 0;        // 断开连接
  virtual bool isConnected() const = 0; // 连接状态

  // 数据操作
  virtual bool readTag(const QString &tagName) = 0;   // 读取点位
  virtual bool writeTag(const QString &tagName, const QVariant &value) = 0; // 写入点位

  // 配置
  virtual void configure(const QVariantMap &config) = 0; // 配置适配器
  virtual QString adapterType() const = 0;  // 适配器类型标识

signals:
  void connected();                      // 连接成功
  void disconnected();                   // 断开连接
  void connectionError(const QString &error);  // 连接错误
  void tagValueReceived(const QString &tagName, const QVariant &value); // 收到点位值
  void tagValueWritten(const QString &tagName, bool success);  // 写入结果
};
```

### 4.2 适配器注册机制

```cpp
class ProtocolAdapterRegistry {
public:
  // 注册适配器类型
  static void registerAdapter(const QString &type,
                              std::function<IProtocolAdapter*()> factory);

  // 创建适配器实例
  static IProtocolAdapter* createAdapter(const QString &type);

  // 获取已注册的适配器类型列表
  static QStringList availableAdapters();
};
```

---

## 5. Modbus 适配器接口契约

### 5.1 配置参数

```typescript
interface ModbusConfig {
  // 连接参数
  transport: "tcp" | "rtu";         // 传输层协议
  host?: string;                     // TCP 主机地址（TCP 模式）
  port?: number;                     // TCP 端口，默认 502（TCP 模式）
  serialPort?: string;               // 串口名（RTU 模式）
  baudRate?: number;                 // 波特率，默认 9600（RTU 模式）
  dataBits?: number;                 // 数据位，默认 8（RTU 模式）
  stopBits?: "1" | "2";             // 停止位，默认 "1"（RTU 模式）
  parity?: "none" | "even" | "odd"; // 校验位，默认 "none"（RTU 模式）

  // 通信参数
  slaveId: number;                   // 从站 ID
  timeoutMs?: number;                // 超时时间，默认 1000ms
  retryCount?: number;               // 重试次数，默认 3
  reconnectIntervalMs?: number;      // 重连间隔，默认 5000ms

  // 点位映射
  tagMappings: ModbusTagMapping[];   // tag 映射表
}
```

### 5.2 Tag 映射

```typescript
interface ModbusTagMapping {
  tagName: string;                   // 系统内 tag 名称
  registerType: "coil" | "discreteInput" | "holdingRegister" | "inputRegister";
  address: number;                   // 寄存器地址（0-based）
  dataType: "bool" | "int16" | "uint16" | "int32" | "uint32" | "float32";
  byteOrder?: "bigEndian" | "littleEndian";  // 字节序，默认 bigEndian
  scale?: number;                    // 缩放系数，默认 1.0
  offset?: number;                   // 偏移量，默认 0
  readOnly?: boolean;                // 是否只读
  pollingIntervalMs?: number;        // 轮询间隔，默认 1000ms
}
```

### 5.3 数据流

```
Modbus 设备                    ModbusAdapter              ITagService
    │                              │                          │
    │  建立 TCP/RTU 连接            │                          │
    │◄─────────────────────────────│                          │
    │                              │                          │
    │  轮询读取保持寄存器            │                          │
    │◄───── 03 Read H.R. ─────────│                          │
    │────── register values ──────▶│                          │
    │                              │  根据 tagMappings 转换    │
    │                              │  tagValueReceived()      │
    │                              │─────────────────────────▶│
    │                              │  ITagService 更新 tag 值  │
    │                              │  tagValueChanged 信号     │
    │                              │─────────────────────────▶│
    │                              │  BindingEngine 更新 UI   │
    │                              │                          │
    │  用户点击写入                  │                          │
    │                              │◄── setTagValue() ───────│
    │◄──── 06 Write S.R. ─────────│                          │
    │────── write response ──────▶│                          │
    │                              │  tagValueWritten()       │
    │                              │─────────────────────────▶│
```

---

## 6. MQTT 适配器接口契约

### 6.1 配置参数

```typescript
interface MqttConfig {
  // 连接参数
  brokerUrl: string;                 // Broker 地址，如 "tcp://192.168.1.100:1883"
  clientId: string;                  // 客户端 ID
  username?: string;                 // 用户名
  password?: string;                 // 密码
  keepAliveInterval?: number;        // 保活间隔，默认 60s
  cleanSession?: boolean;            // 清洁会话，默认 true

  // 通信参数
  reconnectIntervalMs?: number;      // 重连间隔，默认 5000ms
  qos?: 0 | 1 | 2;                  // 默认 QoS，默认 1
  timeoutMs?: number;                // 超时时间，默认 5000ms

  // 点位映射
  tagMappings: MqttTagMapping[];     // tag 映射表
}
```

### 6.2 Tag 映射

```typescript
interface MqttTagMapping {
  tagName: string;                   // 系统内 tag 名称
  topic: string;                     // MQTT 主题
  payloadPath?: string;              // JSON 路径，如 "data.temperature"
  dataType: "string" | "number" | "boolean" | "json";
  qos?: 0 | 1 | 2;                  // 该映射的 QoS
  readOnly?: boolean;                // 是否只读
  writeTopic?: string;               // 写入主题（与 topic 不同时）
  writePayloadTemplate?: string;     // 写入负载模板，如 '{"cmd": "set", "value": ${value}}'
}
```

### 6.3 数据流

```
MQTT Broker                    MqttAdapter                ITagService
    │                              │                          │
    │  建立连接                     │                          │
    │◄──── CONNECT ───────────────│                          │
    │────── CONNACK ─────────────▶│                          │
    │                              │                          │
    │  订阅主题                     │                          │
    │◄──── SUBSCRIBE ─────────────│                          │
    │────── SUBACK ──────────────▶│                          │
    │                              │                          │
    │  收到消息                     │                          │
    │────── PUBLISH ─────────────▶│                          │
    │                              │  解析 JSON payload       │
    │                              │  根据 payloadPath 提取    │
    │                              │  tagValueReceived()      │
    │                              │─────────────────────────▶│
    │                              │  ITagService 更新 tag 值  │
    │                              │                          │
    │  用户点击写入                  │                          │
    │                              │◄── setTagValue() ───────│
    │                              │  构造写入 payload         │
    │────── PUBLISH ─────────────▶│                          │
```

---

## 7. 协议配置在工程模型中的位置

### 7.1 ProjectModel 扩展（V1.1 预留）

```typescript
interface ProjectModel {
  // ... 现有字段

  // V1.1 新增：协议配置（预留，不实现）
  protocolConfigs?: ProtocolConfig[];
}

interface ProtocolConfig {
  id: string;                        // 配置唯一标识
  adapterType: "modbus" | "mqtt";    // 适配器类型
  enabled: boolean;                  // 是否启用
  config: ModbusConfig | MqttConfig; // 适配器具体配置
  description?: string;              // 描述
}
```

### 7.2 存储位置

```
.hy 工程文件结构（V1.1 扩展）：
{
  "documentVersion": "1.1",
  "documentType": "project",
  "project": {
    "projectId": "...",
    "name": "...",
    "tags": [...],
    "pages": [...],
    "protocolConfigs": [     // V1.1 新增，预留字段
      {
        "id": "modbus-001",
        "adapterType": "modbus",
        "enabled": false,
        "config": { ... }
      }
    ]
  }
}
```

---

## 8. 协议数据到 Tag 的映射策略

### 8.1 映射时机

```
协议适配器启动时：
1. 读取 tagMappings 配置
2. 为每个 mapping 建立 tagName → 协议地址的映射表
3. 启动轮询或订阅

协议数据到达时：
1. 根据协议地址查找对应的 tagName
2. 执行数据类型转换（scale, offset, byteOrder）
3. 调用 ITagService::setTagValue(tagName, convertedValue)
4. ITagService 触发 tagValueChanged 信号
5. BindingEngine 自动更新 UI
```

### 8.2 类型转换规则

| 协议原始类型 | 转换后类型 | 转换规则 |
|-------------|-----------|----------|
| bool (coil) | boolean | 直接映射 |
| int16 | number | 原始值 × scale + offset |
| uint16 | number | 原始值 × scale + offset |
| int32 | number | 原始值 × scale + offset |
| uint32 | number | 原始值 × scale + offset |
| float32 | number | 原始值 × scale + offset |
| string (MQTT) | string | 直接映射 |
| JSON (MQTT) | object | 解析后按 payloadPath 提取 |

---

## 9. V1.1 明确不纳入范围

| 事项 | 原因 | 规划版本 |
|------|------|----------|
| Modbus TCP 驱动实现 | 需要独立连接管理 | V1.2+ |
| Modbus RTU 驱动实现 | 需要串口管理 | V1.2+ |
| MQTT 客户端实现 | 需要 MQTT 协议栈 | V1.2+ |
| OPC UA 适配器 | 复杂度高 | V2.0+ |
| 协议配置 UI | 需要协议配置面板 | V1.2+ |
| 连接状态监控 | 需要连接管理 | V1.2+ |
| 断线重连机制 | 需要状态机 | V1.2+ |
| 批量数据采集优化 | 需要性能调优 | V1.2+ |
| 协议网关/转发 | 超出 SCADA 范围 | V2.0+ |

---

## 10. V1.1 可做的准备工作

| 事项 | 说明 | 工作量 |
|------|------|--------|
| IProtocolAdapter 接口定义 | 头文件 + 虚函数声明 | 小 |
| ProtocolAdapterRegistry 骨架 | 工厂注册机制 | 小 |
| protocolConfigs 模型定义 | ProjectModel 扩展字段 | 小 |
| 协议配置 JSON Schema | schema 定义文件 | 中 |
| 协议适配器单元测试框架 | 测试基类 + mock 适配器 | 中 |

---

## 11. 相关文档

- [Device Connectivity & Protocol Strategy V1](../device-connectivity-and-protocol-strategy-v1.md) — V1 设备连接策略
- [System Architecture V1](../system-architecture-v1.md) — 系统架构
- [Project Model V1](../project-model-v1.md) — 工程模型定义
- [Tag Service Backends](../tag-service-backends.md) — Tag 服务后端
- [Core Services](../core-services.md) — 核心服务层
