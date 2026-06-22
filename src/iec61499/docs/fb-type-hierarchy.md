# FB Type Hierarchy & Composition Rules

> Status: canonical
> Scope: V0.2.0.0 Engineering Core
> Last updated: 2026-06-13
> 关联: #327 IEC 61499 FB 类型系统, #267 V0.2.0.0 Release Gate (checkpoint #7)

## Overview

Huayan IEC 61499 FB 类型系统定义四种功能块类型，通过 C++ 类层次实现：

```
FunctionBlock (abstract base)
├── BasicFunctionBlock
├── CompositeFunctionBlock
├── ServiceInterfaceFunctionBlock
└── SubapplicationBlock
```

## 继承规则

### 1. 基类 FunctionBlock

所有功能块共享的公共基类，定义：

- **名称**: `name` (QString)
- **类型**: `fbType` (FBType enum: BASIC / COMPOSITE / SERVICE_INTERFACE / SUBAPPLICATION)
- **版本**: `typeVersion` (QString, 默认 "1.0.0")
- **端口**: `eventInputs`, `eventOutputs`, `dataInputs`, `dataOutputs` (QList)
- **元数据**: `comment`, `customProperties`
- **序列化**: `toJson()` / `fromJson()` 虚方法

### 2. BasicFunctionBlock

基本功能块，含 ECC（执行控制图）状态机。

**特性**:
- 继承 `FunctionBlock`，构造函数自动设置 `fbType_ = FBType::BASIC`
- 包含 `ECCResource ecc` 结构：`states` (QList\<ECState\>), `transitions` (QList\<ECTransition\>), `initialState`
- `executeAlgorithm(name)` 虚方法 — 子类重载实现具体算法
- `triggerOutputEvent(name)` — 触发输出事件，发射 `outputEventTriggered` 信号
- JSON 序列化包含 `ecc` 子对象

**约束**:
- 必须至少有一个 `initialState`
- `states` 中的所有 state name 必须在 `transitions` 的 sourceState/targetState 中引用一致
- 算法由 ECCEngine 在运行时调度，基类为 NOP

### 3. CompositeFunctionBlock

复合功能块，由子功能块网络组成。

**特性**:
- 继承 `FunctionBlock`，构造函数自动设置 `fbType_ = FBType::COMPOSITE`
- 构造函数可接受 `CompositeFBTypeDefinition &def` — 从类型定义初始化
- 包含 `children` (QList\<FunctionBlock *\>) — 子 FB 列表
- 包含 `eventConnections` / `dataConnections` — 内部连接拓扑
- `initialize()` 方法 — 实例化内部子 FB
- JSON 序列化包含 `children`, `eventConnections`, `dataConnections`

**约束**:
- 内部可嵌套 **任意** FB 类型（包括另一个 Composite、Basic、SIFB、Subapplication）
- 嵌套深度不限（原则上，实际受资源约束）
- `children` 生命周期由外部管理（非拥有指针）
- 端口暴露：Composite 的端口与子 FB 连接后，外部可见端口由 Composite 定义

### 4. ServiceInterfaceFunctionBlock

服务接口功能块，适配外部协议服务。

**特性**:
- 继承 `FunctionBlock`，构造函数自动设置 `fbType_ = FBType::SERVICE_INTERFACE`
- 包含 `adapterType_` (QString) — 适配器类型标识 ("modbus", "mqtt", "opcua" 等)
- 包含 `adapterConfig` (QVariantMap) — 适配器配置参数
- JSON 序列化包含 `adapterType` 和 `adapterConfig`

**约束**:
- 不包含 ECC（不同于 BASIC 类型）
- 不含子 FB（不同于 COMPOSITE 类型）
- `adapterType` 标识对应的协议适配器由 ProtocolAdapter 链实现
- `adapterConfig` 结构因 adapterType 而异（由具体适配器定义）

### 5. SubapplicationBlock

子应用功能块，无独立类型定义，直接嵌套在资源内部。

**特性**:
- 继承 `FunctionBlock`，构造函数自动设置 `fbType_ = FBType::SUBAPPLICATION`
- 结构与 CompositeFunctionBlock 相似（`children`, `eventConnections`, `dataConnections`）
- 区别：没有独立的类型定义（不注册到 FBTypeRegistry）
- JSON 序列化包含 `children`, `eventConnections`, `dataConnections`

**约束**:
- 不具独立类型身份 — 与资源绑定定义
- 内部可嵌套任意 FB 类型
- `children` 生命周期由外部管理
- 不可在类型注册中心中独立注册

## 组合约束总结

| FB 类型 | 含 ECC | 含子 FB | 含 Adapter | 可注册 | 可嵌套 |
|---------|--------|---------|-----------|--------|--------|
| BASIC | ✅ | ❌ | ❌ | ✅ | 可作为 Composite/SubApp 的子 FB |
| COMPOSITE | ❌ | ✅ | ❌ | ✅ | 可作为 Composite/SubApp 的子 FB |
| SIFB | ❌ | ❌ | ✅ | ✅ | 可作为 Composite/SubApp 的子 FB |
| SUBAPPLICATION | ❌ | ✅ | ❌ | ❌ | 可作为 Composite 的子 FB |

## 端口规则

所有 FB 类型共享端口定义结构：

- **EventInput**: name (QString), WITH → DataInput 关联
- **EventOutput**: name (QString), WITH → DataOutput 关联
- **DataInput**: name (QString), dataType (QString), withEvents (QStringList)
- **DataOutput**: name (QString), dataType (QString), withEvents (QStringList)

**WITH 关系**: 通过 `DataPort.withEvents` 关联事件输入/输出端口名列表表示。

**数据类型**: 使用字符串标识（"INT", "REAL", "BOOL", "STRING", "ANY" 等），不限制具体取值范围 — 验证器 (V0.2.2.0) 负责类型兼容性检查。

## 版本管理

- 所有 FB 类型继承 `typeVersion` 属性 (QString, 默认 "1.0.0")
- 版本格式遵循语义化版本 (`MAJOR.MINOR.PATCH`)
- 向前兼容检测：V0.2.0.0 支持加载旧版本数据（向后兼容），不强制执行版本升级

## FBTypeRegistry 角色

`FBTypeRegistry` 是所有 FB 类型的中央注册中心，采用单例模式（`FBTypeRegistry::instance()`），提供以下核心能力：

| 能力 | 方法 | 说明 |
|------|------|------|
| **类型注册** | `registerType(typeName, factory)` | 注册工厂函数，按类型名创建 FB 实例 |
| **定义注册** | `registerType(FBTypeDefinition)` | 通过类型定义注册，存储定义用于导出 |
| **复合注册** | `registerType(CompositeFBTypeDefinition)` | 注册复合 FB 类型定义 |
| **实例创建** | `create(typeName)` | 按类型名创建 FB 实例（工厂模式） |
| **类型查询** | `contains(typeName)` | 检查类型是否已注册 |
| **类型注销** | `unregisterType(typeName)` | 从注册中心移除类型 |
| **类型列表** | `availableTypes()` | 返回所有已注册类型名列表 |
| **定义导出** | `registeredTypes()` | 返回所有已注册的类型定义列表 |
| **复合导出** | `compositeDefinitions()` | 返回所有已注册的复合类型定义列表 |
| **批量加载** | `loadFromDefinitions(types)` | 批量加载类型定义 |

`SIFBRegistry` 是 `FBTypeRegistry` 的补充，专门为 Service Interface FB 提供内置类型注册（如 Modbus、MQTT、OPC UA 驱动）。

**类型查找流程**:
1. 类型定义通过 `registerType()` 注册到 `FBTypeRegistry`
2. 序列化/反序列化时通过 `FBTypeRegistry::create()` 按类型名实例化
3. ProjectDocument Adapter 通过 `registeredTypes()` 获取所有定义以导入/导出

## 验证规则

V0.2.0.0 内置以下 FB 类型验证（见 `src/iec61499/validator/`）：

| 验证器 | 作用 |
|--------|------|
| name_uniqueness | 同一范围内 FB 名称唯一性 |
| cycle_detection | Composite 内部连接无循环依赖 |
| connection_type_check | 连接两端事件/数据类型兼容 |
| composite_port_check | Composite 端口定义与其内部连接一致 |
| unconnected_input_check | 检测未连接的强制输入 |
| dangling_output_check | 检测输出连接到已删除/不存在的目标 |
| sifb_config_check | SIFB adapter 配置完整性 |

## 代码示例

### 示例 1：注册并使用 BasicFunctionBlock

```cpp
#include "FBTypeRegistry.h"
#include "FunctionBlock.h"

// 1. 定义基本功能块子类
class CounterFB : public BasicFunctionBlock {
    Q_OBJECT
public:
    explicit CounterFB(QObject *parent = nullptr)
        : BasicFunctionBlock(parent)
    {
        setName("Counter");
        // 定义事件端口
        eventInputs.append({"INC", false});   // 递增触发
        eventOutputs.append({"DONE", true});  // 完成事件
        // 定义数据端口
        dataOutputs.append({"VALUE", "INT", true, {}});
        // 设置 ECC
        ecc.initialState = "IDLE";
        ecc.states.append({"IDLE", {}});
        ecc.states.append({"ACTIVE", {"increment"}});
        ecc.transitions.append({"IDLE", "ACTIVE", "INC", ""});
        ecc.transitions.append({"ACTIVE", "IDLE", "", ""});
    }
};

// 2. 注册到 FBTypeRegistry
FBTypeRegistry::instance().registerType(
    "CounterFB", []() { return new CounterFB(); });

// 3. 通过类型名创建实例
FunctionBlock *fb = FBTypeRegistry::instance().create("CounterFB");
// fb → 指向一个 CounterFB 实例，name = "Counter", fbType = BASIC
```

### 示例 2：组合 Composite 功能块

```cpp
#include "FBTypeRegistry.h"
#include "FunctionBlock.h"

// 1. 注册子 FB 类型
FBTypeRegistry::instance().registerType("SensorFB",
    []() { return new BasicFunctionBlock(); });

// 2. 通过 Composite 类型定义创建复合 FB
CompositeFBTypeDefinition def;
def.typeName = "SensorArray";
def.identifier = FBType::COMPOSITE;

// 3. 注册复合类型 → 工厂创建 CompositeFunctionBlock 实例
FBTypeRegistry::instance().registerType(def);

// 4. 在运行时实例化
FunctionBlock *composite = FBTypeRegistry::instance().create("SensorArray");
// composite → 指向 CompositeFunctionBlock 实例
auto *cfb = qobject_cast<CompositeFunctionBlock *>(composite);
// cfb->children 包含定义中配置的子 FB
```

这两个示例展示了从类型注册到运行时实例化的完整链路，对应 IEC 61499 中"类型定义 → 工厂注册 → 运行时创建"的架构模式。
