## Context

V0.2.0.0 Engineering Core 已实现 Basic FB 类型系统的基础设施：
- `FBTypeDefinition` 数据模型（类型名 + 事件/数据端口列表，JSON toJson/fromJson）
- `FBTypeRegistry` 运行时注册 + JSON 导入（loadFromDefinitions）
- `SIFBRegistry` 内置服务接口块（AIBlock/AOBlock/DIBlock/DOBlock）
- `Serializer` FB 类型定义数组序列化
- `ProjectDocumentModelAdapter` ProjectDocument ↔ DeviceModel/FBTypeDefinition 桥接

下一步需要 Composite FB：一个功能块内部包含由多个子 FB 和连接构成的网络拓扑。

## Goals / Non-Goals

**Goals:**
- CompositeFBTypeDefinition 数据模型（继承 FBTypeDefinition，扩展 internalFBNetwork）
- InternalFBNetwork 结构：子 FB 列表（按 typeName 引用）+ 连接列表（事件连接 + 数据连接）
- CompositeFB 运行时类：初始化时创建子 FB 实例，建立内部连接拓扑
- CompositeFB 序列化/反序列化（与 Serializer 格式字节级一致）
- FBTypeRegistry Composite 类型注册 + create() 多态分发
- Adapter 支持 Composite 分支
- 测试：Composite 类型定义、实例化、序列化往返、Registry 集成

**Non-Goals:**
- CompositeFB 的 ECC（执行控制图）— V0.3+
- 多层嵌套（depth>1）— V0.3+
- CompositeFB 参数化/模板化— V0.3+
- 子 FB 动态添加/移除— V0.3+

## Decisions

### Decision 1: 数据模型分层——CompositeFBTypeDefinition 独立于 FBTypeDefinition
- **方案**：新类 `CompositeFBTypeDefinition` 包含一个 FBTypeDefinition（元信息）+ InternalFBNetwork
- **理由**：FBTypeDefinition 已用于 Basic/SIFB 类型定义，添加 internalFBNetwork 字段将破坏现有模型简洁性；Composite 特有的 internalFBNetwork 数据应隔离到独立层
- **替代方案否决**：直接在 FBTypeDefinition 加可选 internalFBNetwork 字段（污染 Basic 类型数据模型）

### Decision 2: InternalFBNetwork 子 FB 按 typeName 引用，而非内联定义
- **方案**：`InternalFBNetwork::children` 为 `QVector<FBChildInstance>` 其中 `typeName` 引用已注册的 FBTypeDefinition
- **理由**：子 FB 类型定义应存储在 `fbTypes` 中统一管理；CompositeFBTypeDefinition 只存储实例化引用（类型名 + 实例名）
- **可序列化**：JSON 为 `{ "instanceName": "fb1", "typeName": "AIBlock" }`

### Decision 3: CompositeFB 继承 FunctionBlock，而非组合
- **方案**：`class CompositeFB : public FunctionBlock`
- **理由**：CompositeFB 在运行时表现为一个 FB 实例（有类型名、端口），应可通过 FBTypeRegistry 多态创建
- **子 FB 管理**：`CompositeFB` 持有 `QVector<FunctionBlock*> m_children`，在构造函数中按 internalFBNetwork 创建

### Decision 4: 连接模型复用现有 Connection 结构
- **方案**：复用 `src/iec61499/Connection.h` 中的 `Connection` 结构（已有 toJson/fromJson）
- **理由**：连接语义在 Basic FB、DeviceModel、Composite 中一致；避免重复定义
- **扩展**：CompositeFB 的连接在 `InternalFBNetwork` 中分 `eventConnections` 和 `dataConnections`

## Data Model

### CompositeFBTypeDefinition
```cpp
struct InternalFBNetwork {
    struct FBChildInstance {
        QString instanceName;  // 实例名（如 "ai1", "fb2"）
        QString typeName;      // 类型名（引用 FBTypeRegistry 中的定义）
    };
    QVector<FBChildInstance> children;
    QVector<Connection> eventConnections;
    QVector<Connection> dataConnections;

    QJsonObject toJson() const;
    static InternalFBNetwork fromJson(const QJsonObject &json);
    bool isValid() const;
    bool operator==(const InternalFBNetwork &other) const;
};

struct CompositeFBTypeDefinition {
    FBTypeDefinition meta;           // 继承的元信息（类型名、端口定义）
    InternalFBNetwork internalNetwork;

    QJsonObject toJson() const;
    static CompositeFBTypeDefinition fromJson(const QJsonObject &json);
    bool isValid() const;
};
```

### CompositeFB (runtime)
```cpp
class CompositeFB : public FunctionBlock {
public:
    explicit CompositeFB(const CompositeFBTypeDefinition &def);

    bool initialize() override;  // 创建子 FB，建立连接

private:
    CompositeFBTypeDefinition m_definition;
    QVector<FunctionBlock*> m_children;
};
```

## Risks / Trade-offs

| 风险 | 缓解 |
|------|------|
| CompositeFB 实例化时子 FB 类型必须在 Registry 中已注册 | 在 initialize() 中加类型存在性检查，未注册时返回 false |
| 连接引用无效的子 FB 实例名 | 连接验证：建连时校验 source/target 实例名存在于 children 中 |
| 序列化格式与现有 FBTypeDefinition JSON 不兼容 | CompositeFBTypeDefinition::toJson() 在 FBTypeDefinition 的 JSON 中追加 `internalNetwork` 字段 |
| Composite 嵌套深度限制（MVP=1）导致设计膨胀风险 | 在 isValid() 中严格校验 depth≤1 |
