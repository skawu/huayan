# 华颜 V1 设备连接与协议策略

## 1. 文档目的

本文档定义华颜 V1 的设备连接策略，明确 QML 前端如何间接连接真实设备，以及 V1 后续版本中设备连接层的扩展方向。

**重要提示**：V1.0.0.0 **不包含**真实设备连接的实现，只提供设备连接的架构骨架和策略定位。

## 2. 当前架构状态

### 2.1 V1.0.0.0 架构定位

```
┌─────────────────────────────────────────────────────────────┐
│                      QML 前端层                              │
│                                                             │
│  Runtime (页面渲染、数据绑定、动作执行)                      │
│                                                             │
│  ⚠️ 注意：QML/Runtime 不直接连接真实设备                    │
└─────────────────────────────────────────────────────────────┘
                              │
                              │ TagValue (只读数据)
                              │ Action (只写动作)
                              ↓
┌─────────────────────────────────────────────────────────────┐
│                   数据抽象层 (V1.2+)                        │
│                                                             │
│  TagRegistry (点位注册表)                                   │
│  TagValue (数据值)                                          │
│  TagQuality (数据质量)                                       │
│  TagTimestamp (时间戳)                                      │
└─────────────────────────────────────────────────────────────┘
                              │
                              │ Protocol (协议无关)
                              ↓
┌─────────────────────────────────────────────────────────────┐
│                   协议适配层 (V1.2+)                        │
│                                                             │
│  OPC UA Adapter                                             │
│  Modbus TCP Adapter                                         │
│  Custom Protocol Adapter                                     │
└─────────────────────────────────────────────────────────────┘
                              │
                              │ 工业协议
                              ↓
┌─────────────────────────────────────────────────────────────┐
│                      真实工业设备层                          │
│                                                             │
│  PLC、传感器、执行器等 (用户自备)                            │
└─────────────────────────────────────────────────────────────┘
```

### 2.2 V1 不包含的内容

| 组件 | V1 状态 | V1.2+ 状态 |
| --- | --- | --- |
| 数据接入服务 | 不包含 | 包含 |
| 协议适配层 | 不包含 | 包含 |
| 真实设备连接 | 不包含 | 包含 |
| OPC UA | 不包含 | 支持 |
| Modbus TCP | 不包含 | 支持 |

## 3. QML 前端如何间接连接真实设备

### 3.1 数据流动路径

```
真实设备
    ↓ (采集)
协议适配层 (V1.2+)
    ↓ (解析)
数据接入服务 (V1.2+)
    ↓ (更新)
TagRegistry
    ↓ (通知)
Runtime Binding System
    ↓ (传播)
QML 组件属性
    ↓ (渲染)
界面显示
```

### 3.2 点位（Tag）的概念

**Tag** 是华颜系统中数据交互的基本单元，类似于工业自动化中的"数据点"或"变量"。

| Tag 属性 | 说明 | 示例 |
| --- | --- | --- |
| name | 点位名称 | "plant_status" |
| dataType | 数据类型 | "string", "int", "double" |
| value | 当前值 | "稳定运行" |
| quality | 数据质量 | "good", "bad", "uncertain" |
| timestamp | 更新时间 | "2026-04-22T10:30:00" |

### 3.3 Binding 模型

```json
{
  "id": "binding-1",
  "sourceType": "tag",
  "sourceRef": "plant_status",
  "sourcePath": "value",
  "targetProperty": "text",
  "transformExpression": "",
  "enabled": true
}
```

**绑定流程**：
1. Binding System 从 TagRegistry 获取 Tag 值
2. 应用 transformExpression（如果有）
3. 将结果设置到目标组件属性

### 3.4 Action 模型

```json
{
  "id": "action-1",
  "type": "writeTag",
  "title": "switchValve",
  "trigger": "clicked",
  "parameters": {
    "tag": "valve_position",
    "value": "open"
  }
}
```

**动作流程**：
1. 用户触发事件 (clicked)
2. Action Handler 接收事件
3. Action Handler 执行 writeTag
4. TagRegistry 写入设备
5. 设备响应后，Tag 值更新
6. Binding System 感知变化，更新界面

## 4. 设备连接建议放在哪一层

### 4.1 分层建议

| 层次 | 建议位置 | 说明 |
| --- | --- | --- |
| 协议适配层 | V1.2+ 独立模块 | 负责与特定设备通信 |
| 数据接入服务 | V1.2+ 核心服务 | 负责点位管理和数据分发 |
| Runtime | 保持不变 | 只消费数据，不发起连接 |

### 4.2 分层原因

1. **协议变化频繁**：工业协议种类多，协议适配层独立便于扩展
2. **Runtime 稳定性**：Runtime 应保持稳定，不应随协议变化而变化
3. **维护性**：分层后，协议问题只在适配层解决，不影响上层

## 5. V1 先支持什么类型的接入骨架

### 5.1 V1.0.0.0 提供的骨架

| 骨架 | 说明 | 状态 |
| --- | --- | --- |
| Tag 抽象 | Tag 数据结构定义 | 已完成 |
| Binding 模型 | 数据绑定机制 | 已完成 |
| Action 模型 | 动作执行机制 | 已完成 |
| TagRegistry 接口 | 点位注册表接口 | 已完成 |

### 5.2 V1.2 计划支持的接入

| 接入类型 | 说明 | 优先级 |
| --- | --- | --- |
| OPC UA | 工业标准协议 | P0 |
| Modbus TCP | 通用工业协议 | P1 |
| 模拟数据 | 用于测试 | P2 |

### 5.3 数据点位接入骨架

```cpp
// V1 提供的 TagRegistry 接口 (shared/core/)
class TagRegistry {
public:
    virtual QString getTagValue(const QString& tagName) = 0;
    virtual void setTagValue(const QString& tagName, const QVariant& value) = 0;
    virtual void subscribe(const QString& tagName, TagCallback callback) = 0;
    virtual void unsubscribe(const QString& tagName) = 0;
};

// V1.2 数据接入服务实现
class DataAccessService : public TagRegistry {
public:
    // 连接设备
    bool connectDevice(const DeviceConfig& config);

    // 断开设备
    void disconnectDevice(const QString& deviceId);

    // 读取点位
    QString getTagValue(const QString& tagName) override;

    // 写入点位
    void setTagValue(const QString& tagName, const QVariant& value) override;

    // 订阅点位变化
    void subscribe(const QString& tagName, TagCallback callback) override;

private:
    QMap<QString, ProtocolAdapter*> m_adapters;
    QMap<QString, TagInfo> m_tags;
};
```

## 6. 协议适配层的大致位置

### 6.1 协议适配层架构

```
┌─────────────────────────────────────────────────────────────┐
│                   数据接入服务 (DataAccessService)           │
│                                                             │
│  - TagRegistry 实现                                         │
│  - 点位管理                                                 │
│  - 数据分发                                                 │
└─────────────────────────────────────────────────────────────┘
                              │
                              │ 协议无关接口
                              ↓
┌─────────────────────────────────────────────────────────────┐
│                   协议适配层 (ProtocolAdapter)               │
│                                                             │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐        │
│  │ OPC UA      │  │ Modbus TCP  │  │ Custom      │        │
│  │ Adapter     │  │ Adapter     │  │ Adapter     │        │
│  └─────────────┘  └─────────────┘  └─────────────┘        │
└─────────────────────────────────────────────────────────────┘
                              │
                              │ 设备特有协议
                              ↓
┌─────────────────────────────────────────────────────────────┐
│                        真实设备                              │
│                                                             │
│  ┌─────────────┐  ┌─────────────┐  ┌─────────────┐       │
│  │ PLC 1       │  │ PLC 2       │  │ 传感器网络   │       │
│  └─────────────┘  └─────────────┘  └─────────────┘       │
└─────────────────────────────────────────────────────────────┘
```

### 6.2 协议适配器接口

```cpp
// 协议适配器基类
class ProtocolAdapter {
public:
    virtual ~ProtocolAdapter() = default;

    // 连接设备
    virtual bool connect(const DeviceConfig& config) = 0;

    // 断开连接
    virtual void disconnect() = 0;

    // 读取单个点位
    virtual QVariant readTag(const QString& tagName) = 0;

    // 写入单个点位
    virtual bool writeTag(const QString& tagName, const QVariant& value) = 0;

    // 批量读取
    virtual QMap<QString, QVariant> readTags(const QStringList& tagNames) = 0;

    // 订阅点位变化
    virtual void subscribeTags(const QStringList& tagNames) = 0;
};
```

## 7. 数据点位、变量、告警、趋势、命令如何进入 Runtime

### 7.1 数据点位进入 Runtime

```
1. 工程文件定义 Tag
{
  "tags": [
    { "name": "plant_status", "dataType": "string" },
    { "name": "motor_speed", "dataType": "double" }
  ]
}

2. Runtime 初始化时向 TagRegistry 注册这些 Tag

3. TagRegistry 根据 Tag 类型建立与数据接入服务的连接

4. 数据接入服务开始采集设备数据

5. 数据变化通过 notify signal 通知 TagRegistry

6. TagRegistry 更新 Tag 值

7. Binding System 感知变化，传播到组件属性
```

### 7.2 告警进入 Runtime

```
1. 设备产生告警条件

2. 协议适配层检测到告警

3. 数据接入服务接收告警事件

4. Runtime 的告警管理模块接收告警

5. 告警显示组件 (IndustrialAlarmTable) 渲染告警列表

6. 用户确认告警后，发送 ack 动作

7. 动作写入设备，设备确认告警
```

### 7.3 趋势数据进入 Runtime

**注意**：V1.0.0.0 不包含趋势历史功能，V1.1 计划支持。

```
趋势数据路径：
1. 数据接入服务定期存储历史数据 (V1.1)
2. Runtime 请求历史数据 (V1.1)
3. 趋势组件 (IndustrialTrendPanel) 渲染曲线 (V1.1)
```

### 7.4 命令进入 Runtime

```
命令执行路径：
1. 用户在界面上触发动作 (如点击按钮)
2. Action Handler 接收事件
3. Action Handler 执行 writeTag 动作
4. TagRegistry.writeTag() 调用数据接入服务
5. 数据接入服务通过协议适配层写入设备
6. 设备执行命令，状态变化
7. 设备状态变化通过数据采集路径回传
8. 界面更新反映命令执行结果
```

## 8. IEC 61499 / 4diac 在设备与工业扩展中的未来位置

### 8.1 IEC 61499 定位

IEC 61499 是工业自动化领域的功能块标准，用于分布式控制系统。

**在华的扩展定位**（V1.2+ 研究，V2.0 可能实现）：

| 场景 | 定位 |
| --- | --- |
| 功能块执行 | 可在 Runtime 中执行 IEC 61499 功能块 |
| 分布式控制 | 支持多个 Runtime 节点协同 |
| 事件驱动 | 替代当前的简单事件/动作模型 |

### 8.2 4diac 定位

4diac 是 Eclipse 下的 IEC 61499 实现，提供了开源的功能块库和运行时。

**在华的扩展定位**（V1.2+ 研究）：

| 组件 | 定位 |
| --- | --- |
| FORTE | 可能作为 Runtime 的执行引擎 |
| 功能块库 | 可能复用 4diac 标准功能块 |
| IDE 集成 | 可能与 Designer 集成 |

### 8.3 重要说明

1. **V1 不实现 IEC 61499 / 4diac**
2. **V1.2 只做技术研究，不做实现**
3. **V2.0 可能集成，具体方案待定**
4. **当前绑定/动作模型足够 V1 使用**

### 8.4 扩展预留

为未来 IEC 61499 集成预留的架构空间：

```
┌─────────────────────────────────────────────────────────────┐
│                    QML 前端层                                │
└─────────────────────────────────────────────────────────────┘
                              │
                              ↓
┌─────────────────────────────────────────────────────────────┐
│                   Runtime / IEC 61499 Engine (V2.0)          │
│                                                             │
│  ┌─────────────────┐    ┌─────────────────┐                │
│  │  当前 Binding/   │    │  IEC 61499     │                │
│  │  Action Model   │ +  │  Function Block │                │
│  └─────────────────┘    │  Engine        │                │
│                         └─────────────────┘                │
└─────────────────────────────────────────────────────────────┘
```

## 9. 总结

| 项目 | V1.0.0.0 | V1.2 |
| --- | --- | --- |
| 数据抽象层 | 接口定义 | 实现 |
| 协议适配层 | 不包含 | 实现 (OPC UA, Modbus) |
| 数据接入服务 | 不包含 | 实现 |
| 真实设备连接 | 不包含 | 实现 |
| IEC 61499 | 不包含 | 研究 |
| 4diac | 不包含 | 研究 |