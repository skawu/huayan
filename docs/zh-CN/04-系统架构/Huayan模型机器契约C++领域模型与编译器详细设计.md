---
doc_id: HY-ARCH-MODEL-IMPLEMENTATION-001
title: Huayan 模型机器契约、C++ 领域模型与编译器详细设计
locale: zh-CN
document_type: model-machine-contract-domain-compiler-design
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: target
product_baseline: all
document_revision: "1.0"
owner: architecture-owner
reviewers: [product-owner, software-design-owner, runtime-owner, designer-owner, qa-owner]
approver: project-owner
approved_on: 2026-07-31
effective_on: 2026-07-31
last_reviewed: 2026-08-03
review_due: 2027-01-31
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-ARCH-MODEL-CORE-001
source_commit: null
supersedes: []
trace_links: ["#1195", "#1192", "#1189", "#1185", "#1182", "#1180", "#1176", "#1173", "#1171", "#1209", "#1210"]
generated_from: null
---

# Huayan 模型机器契约、C++ 领域模型与编译器详细设计

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-MODEL-IMPLEMENTATION-001 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-31 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

本文是 Huayan 模型体系 D1～D9 的最终实现设计基线，负责把已经冻结的模型语义转换为可实施、可验证、可演进的机器契约、标准 C++20 领域模型和模型编译流水线。

本文解决以下问题：

1. D1～D8 的语义分别由哪些机器契约承载；
2. ProjectDocument、ModelDefinition、CapabilityDefinition、RuntimeSnapshot、RuntimePackage 和资产契约如何分工；
3. 身份、版本、引用、类型、值事实、约束、诊断和证据如何统一表示；
4. 核心 C++20 类型如何避免字符串袋、Qt 侵入和重复模型；
5. 模型如何经过解析、链接、类型检查、符合性校验、迁移和投影编译形成运行交付物；
6. 当前弱类型 Schema、重复 C++ 模型和 UI/Runtime 直接耦合如何受控收敛；
7. 如何保证确定性构建、兼容演进、增量效率和完整校验权威性。

本文冻结目标结构、职责、依赖方向和接口语义，不直接提交 Schema 或 C++ 实现代码。

## 适用范围

本文适用于：

- 模型公共机器原语；
- 模型定义、能力定义、工业应用和约束定义 Schema；
- ProjectDocument 根持久化契约；
- RuntimeSnapshot 与 RuntimePackage 契约；
- Component、Kit、Template 与 AssetPackage 契约；
- 标准 C++20 领域模型、仓储接口和序列化边界；
- 模型解析、校验、兼容、迁移、投影与编译流水线；
- Designer、Runtime、Adapter、资产和发布系统接入；
- 现有过渡实现的兼容读取、迁移和废弃路线。

本文不定义具体业务工程实例，不把数据库表、QML 对象、协议节点或线程结构作为模型语义事实源。

## 目标读者

- 产品负责人、架构负责人和模型体系负责人；
- Designer、Runtime、工程服务、资产服务和发布服务开发人员；
- Schema、序列化、校验、迁移和编译器开发人员；
- 测试、质量、安全、实施和运维人员。

## 1. 设计基线与现状诊断

### 1.1 上位设计输入

D9 必须完整继承以下已经冻结的设计：

- D1：定义、实例、运行事实、稳定身份和引用边界；
- D2：名义类型、值语义、单位、量纲、数量种类、质量和时间；
- D3：强拥有组合、单父无环结构、二元关系内核和稳定实例身份；
- D4：状态域、命令生命周期、事件发生、因果、部分顺序和组合行为；
- D5：能力定义、要求、实现、符合性、可用性和方向相关兼容；
- D6：工业应用、数据连接、表现编排、规则、Action、监测和告警；
- D7：约束、三值求值、校验配置、版本、兼容、迁移和影响分析；
- D8：语义、工程、工作区、运行和交付五类事实及受控投影。

任何机器结构若无法表达上述语义，不允许通过删减语义来适配实现。

### 1.2 当前机器契约问题

当前 `schemas/project-document.schema.json` 仍是 ProjectDocument 持久化机器事实源，但存在以下目标差距：

- 使用 JSON Schema Draft-04；
- `objects`、`pages`、`actions`、`rules`、`alarms` 等核心数组没有元素级契约；
- 身份、版本和引用仍主要使用普通字符串；
- 类型、单位、质量、来源和时间没有统一公共原语；
- 工业对象语义与工程页面、Tag、Adapter 映射混合在同一弱类型聚合中；
- 无法表达 D3～D7 的结构、行为、能力、约束、兼容和迁移证据。

当前 `schemas/assets/kit.schema.json` 同时包含 Kit 聚合字段与 `objectTypes`、`variables`、`methods`、简化 `stateMachines`、外部 `baseType`，这些字段只能视为过渡表示，不能继续扩展为模型内核。

### 1.3 当前 C++ 模型问题

当前实现存在多套并行模型：

- `huayan::domain::engineering::ProjectDocument`；
- `Huayan::Project::HyProjectDocument`；
- Qt 侧 `ProjectDocument`/`ProjectModel`；
- `HyRuntimeModelSnapshot`；
- `EngineeringModels.h` 中大量字符串字段；
- Qt 依赖的 `ProjectValidator`。

主要问题包括：

1. 同一工程事实由多套类型重复表达；
2. `id`、`type`、`status`、`expression`、`config` 等大量字段缺少强类型；
3. `ModelAction`、`ModelRule`、`ModelObject` 无法承载 D1～D7 的正式语义；
4. Qt 校验器进入核心校验路径，违背核心标准 C++20 边界；
5. `HyRuntimeModelSnapshot` 以页面、Tag 和组件为中心，不能承载对象、能力、行为和执行计划；
6. 当前 `HyProjectModelEngine` 同时承担加载、校验和运行快照构建，但没有明确的解析、链接和编译阶段。

D9 的目标不是在这些结构上继续叠加字段，而是建立唯一目标模型，并通过兼容适配器逐步收敛。

## 2. 目标机器契约分层

### 2.1 总体分层

```text
模型语义契约
  ├─ 公共原语
  ├─ 类型系统
  ├─ ObjectTypeDefinition
  ├─ CapabilityDefinition
  ├─ IndustrialApplicationDefinition
  └─ ConstraintDefinition / MigrationPlan
          ↓ 引用、实例化、配置
ProjectDocument 工程根契约
          ↓ 解析、校验、锁定、编译
RuntimeSnapshot 运行语义快照
          ↓ 封装、摘要、签名
RuntimePackage 交付容器

资产契约
  ├─ Component
  ├─ Kit
  ├─ Template
  └─ AssetPackage
只引用、组织和分发模型语义与工程骨架
```

### 2.2 Schema 目标目录

目标目录如下：

```text
schemas/
├─ project-document.schema.json
├─ model/
│  ├─ common.schema.json
│  ├─ type-system.schema.json
│  ├─ object-definition.schema.json
│  ├─ capability-definition.schema.json
│  ├─ application-definition.schema.json
│  ├─ constraint-definition.schema.json
│  └─ migration-plan.schema.json
├─ runtime/
│  ├─ runtime-snapshot.schema.json
│  └─ runtime-package-manifest.schema.json
└─ assets/
   ├─ component.schema.json
   ├─ kit.schema.json
   ├─ template.schema.json
   └─ asset-package-manifest.schema.json
```

约束：

- `schemas/project-document.schema.json` 继续是唯一工程根 Schema；
- 不创建 `project-v2.schema.json`、`engineering-project.schema.json` 等竞争根契约；
- 公共和语义 Schema 通过 `$ref` 被 ProjectDocument、Runtime 和资产契约复用；
- Schema 逐步统一到 Draft 2020-12；
- Draft-04 到 2020-12 的切换必须通过显式版本和兼容读取完成，不允许静默替换。

### 2.3 依赖方向

```text
common
  ↓
type-system
  ↓
object / capability / application / constraint / migration
  ↓
project-document
  ↓
runtime-snapshot
  ↓
runtime-package-manifest

assets
  → 只引用 common、model 和工程骨架
  → 不反向定义 object/capability/application
```

禁止形成以下依赖：

- object-definition 依赖 ProjectDocument；
- 模型语义依赖 QML、Qt 类型或数据库字段；
- capability-definition 依赖 Kit；
- RuntimeSnapshot 反向成为 ProjectDocument 的编辑事实源；
- 协议 Schema 反向定义对象成员。

## 3. 公共机器原语

### 3.1 身份类型

机器契约必须区分：

- `DefinitionId`：定义谱系身份；
- `ElementId`：定义内部成员、部件声明、关系声明和能力元素身份；
- `ObjectInstanceId`：工程对象实例身份；
- `RelationInstanceId`：关系实例身份；
- `ExecutionId`：命令、Action、Plan 和迁移执行身份；
- `ArtifactId`：快照、包、资产包和构建产物身份；
- `ProjectId`、`RevisionId`、`IssueId` 等领域身份。

新建身份统一采用规范化小写 UUID 文本，新生成优先使用 UUIDv7。类型类别不编码进字符串，由字段和 C++ 强类型表达。

兼容读取器可以接收既有字符串 ID，但必须形成显式 `LegacyIdentityMapping`，不得按名称重新生成身份。

### 3.2 版本类型

- 定义、Schema、能力、约束、迁移计划和资产使用 SemVer 2.0；
- `ExactVersion` 表示已解析具体版本；
- `VersionRange` 只允许存在于编辑期选择、依赖声明和资产目录；
- 有效工程、发布基线、RuntimeSnapshot 和 RuntimePackage 必须保存 `ExactVersion`；
- 版本比较由专用解析器完成，禁止字符串大小比较；
- 已生效版本不可原地改写。

### 3.3 引用类型

规范引用包括：

```text
DefinitionRef
  definitionId
  exactVersion

ElementRef
  definitionRef
  elementId

ObjectRef
  projectId
  objectInstanceId

ObjectMemberRef
  objectRef
  memberElementRef

ArtifactRef
  artifactId
  exactVersion
  digest（交付场景必需）
```

编辑态可以保存未解析 `DefinitionSelector`，但不得进入有效工程和发布包。

名称、路径、数组下标、协议地址、QML objectName 和数据库主键不能替代规范引用。

### 3.4 类型引用

`TypeRef` 是判别联合，覆盖：

- 内建标量；
- EnumDefinitionRef；
- StructDefinitionRef；
- SemanticScalarDefinitionRef；
- CollectionType；
- ReferenceType；
- OptionalType；
- NullableType。

`Any` 不允许作为正式对象成员、命令参数、事件载荷或能力元素的最终类型。开放扩展必须使用带命名空间、版本和 Schema 的受控扩展类型。

### 3.5 值表示

机器值与 C++ 值均必须保持 D2 精度语义：

- Boolean：JSON boolean；
- Integer：JSON integer，进入 C++ 后使用任意精度或范围受控整数语义；
- Decimal：使用规范十进制字符串或系数加尺度表示，不经过 double；
- Real：JSON number，只允许有限值，NaN/Infinity 通过状态而非数值载荷表达；
- String：UTF-8；
- ByteString：base64url；
- Instant：RFC 3339 UTC 规范文本；
- Duration：ISO 8601 duration；
- Enum：保存枚举成员 `ElementId`，不保存显示名称；
- Struct：字段按 `ElementId` 关联，字段顺序不构成语义；
- Reference：使用结构化 Ref；
- Collection：显式元素类型、顺序语义和唯一性约束。

### 3.6 值事实

`ValueFact` 至少包括：

- `presence`：Present、Absent、Unknown、Invalid；
- `value`：仅 Present 时存在；
- `quality`：Good、Uncertain、Bad、Unknown；
- `sourceTime`；
- `receiveTime`；
- `processTime`；
- `source`；
- `causation` 与 `correlation`（需要时）；
- `substitution`：是否为替代值及替代策略。

`Null` 是允许的值载荷，不与 Absent、Unknown 或 Invalid 合并。

### 3.7 诊断与证据

统一 `Diagnostic` 结构包括：

- 稳定诊断代码；
- Blocker、Error、Warning、Info；
- 编译阶段；
- 目标身份和版本；
- 规范字段路径；
- 消息键和本地化参数；
- 证据集合；
- 相关目标；
- 影响范围；
- 建议修复；
- 是否允许受控例外。

诊断代码和结构是核心事实，中文或英文文本只是显示投影。

## 4. 模型语义机器契约

### 4.1 定义公共头

所有正式定义使用统一 `DefinitionHeader`：

- `definitionId`；
- `version`；
- `kind`；
- `name` 与本地化显示信息；
- `description`；
- `lifecycle`；
- `introducedAt`、`deprecatedAt`、`removedAt`；
- `supersedes`；
- `source` 和签名信息；
- `semanticDigest`。

定义内部元素使用 `ElementHeader`：

- `elementId`；
- `name`；
- `kind`；
- `optional`；
- `deprecated`；
- `semanticDigest`。

重命名不改变 ID；含义、方向或职责本质改变必须创建新 ElementId。

### 4.2 ObjectTypeDefinition

对象类型定义包含：

- DefinitionHeader；
- 类型专业化引用；
- 属性定义；
- 状态域定义；
- 命令定义；
- 事件定义；
- 部件声明；
- 关系声明；
- 约束引用；
- 能力实现；
- 表现提示和外部标准映射扩展。

属性、状态、命令和事件分别具有独立判别结构，不使用统一 `members: [{type:string,...}]` 字符串袋。

### 4.3 属性定义

属性定义至少包括：

- ElementHeader；
- TypeRef；
- 读取、写入或读写方向；
- 配置值、运行值或派生值语义；
- Optional 与 Nullable；
- 单位、量纲、数量种类；
- 值约束；
- 默认值或初始值声明；
- 时间、质量、来源要求；
- 写入确认和权威来源规则。

协议地址不属于属性定义。

### 4.4 状态域定义

状态域包括：

- 状态域 ElementId；
- 状态定义集合；
- 初始、同步、恢复和修正策略；
- 转换定义；
- 守卫和触发引用；
- 转换事件投影；
- 未知和未同步处理；
- 质量与来源要求。

状态名数组不构成完整状态域。

### 4.5 命令定义

命令定义包括：

- 输入、输出和结果 TypeRef；
- 接受前置条件；
- 权威成功完成条件；
- 拒绝、失败、取消和结果未知语义；
- 幂等策略和幂等键作用域；
- 并发策略；
- 超时与截止时间语义；
- 进度和结果可观察性；
- 状态与事件证据引用。

外部 Method 只能通过 Adapter 映射进入命令，不成为核心术语。

### 4.6 事件定义

事件定义包括：

- 事件 ElementId；
- 载荷 TypeRef；
- 来源对象约束；
- 时间、质量和来源要求；
- 因果、关联和来源序列要求；
- 去重和顺序保证；
- 修正/否定关系；
- 显式投影来源。

事件发生事实与消息投递事实使用不同机器类型。

### 4.7 部件与关系

部件声明包括：

- ElementId；
- 具体对象类型、能力要求或受控候选类型；
- 基数；
- 可选与变体规则；
- 生命周期和拥有规则；
- 内部关系约束。

关系定义包括：

- DefinitionHeader；
- 两个端点角色；
- 方向、对称和逆关系语义；
- 端点类型或能力要求；
- 基数、自关系和平行关系规则；
- 约束引用。

复杂多方联系必须提升为对象类型，不在关系实例中继续添加第三、第四端点。

### 4.8 CapabilityDefinition

能力定义包括：

- DefinitionHeader；
- 属性、状态域、命令和事件能力元素；
- 必需和可选元素；
- 必需和可选依赖能力；
- 输入/输出方向和兼容约束；
- 允许实现方式；
- 质量、时间、来源和行为保证。

对象类型的能力实现使用逐元素 `CapabilityElementMapping`，保存实现方式、目标正式成员和符合性证据。

### 4.9 IndustrialApplicationDefinition

工业应用定义包括：

- DefinitionHeader；
- 对象角色和能力要求；
- 数据连接定义；
- 页面与组件角色；
- 表现绑定；
- Trigger、Condition、Rule、Action、ActionPlan；
- 告警、趋势、历史和诊断监测定义；
- 应用约束和权限要求。

应用定义只引用对象正式成员和能力元素，不复制属性、命令或事件定义。

### 4.10 ConstraintDefinition 与 MigrationPlan

约束定义包括：

- 适用目标和上下文；
- 受类型表达式；
- 适用性；
- Satisfied、Violated、Unknown 语义；
- 默认诊断模板；
- 依赖的规则版本。

迁移计划包括：

- 源基线和目标基线；
- 定义和元素身份映射；
- 引用重写；
- 类型和值转换；
- 默认补齐；
- 拆分、合并和替换；
- 人工决策点；
- 前置/后置校验；
- 回退或前向修复策略；
- 计划摘要和签名。

## 5. ProjectDocument 根契约

### 5.1 根职责

ProjectDocument 是一个具体工程的设计期真相和持久化聚合，必须包含：

- 工程元数据和修订；
- 定义引用及具体版本锁定；
- 对象实例、部件拥有和关系实例；
- 工业应用实例、对象角色绑定和数据连接；
- 页面、组件、规则、Action 和监测配置；
- Adapter 映射与部署引用；
- 资产引用；
- 校验、迁移和解析证据摘要；
- 发布选择。

ProjectDocument 不保存 Runtime 当前值、当前状态、命令执行、事件发生和告警运行实例。

### 5.2 根结构目标

目标根字段按职责划分为：

```text
metadata
schemaVersion
revision
resolutionLock
objectGraph
applicationModel
presentationModel
adapterMappings
assetReferences
deploymentProfileRef
validationState
migrationState
releaseSelection
extensions
```

字段名是目标设计，不要求一次性替换当前结构；迁移必须保持旧格式可读并形成显式版本升级。

### 5.3 解析锁

`resolutionLock` 保存：

- 全部 DefinitionRef 的具体版本；
- 能力、约束、迁移和资产具体版本；
- 解析来源；
- 内容摘要；
- 解析器规则版本；
- 冲突和替代决策。

有效工程不得保留“最新版”或未解析 VersionRange。

### 5.4 工程对象图

`objectGraph` 保存：

- ObjectInstanceId；
- 直接 ObjectTypeDefinitionRef；
- 参数和受控配置；
- 部件实例与父对象；
- 关系实例和端点角色；
- 实例级能力符合性结果引用。

名称和树路径只用于显示，不构成引用。

### 5.5 工业应用实例

`applicationModel` 保存：

- IndustrialApplicationDefinitionRef；
- 对象角色到 ObjectInstanceRef 的绑定；
- 能力要求解析和证据；
- 数据连接实例；
- Rule、Action、ActionPlan 配置；
- 监测定义实例；
- 受控覆盖和参数。

### 5.6 表现和工作区边界

ProjectDocument 可以保存共享页面、组件实例、布局和表现绑定。个人选择、缩放、面板展开、临时过滤和调试断点默认保存到 Designer sidecar，不进入 ProjectDocument。

### 5.7 Schema 演进

ProjectDocument Schema 演进遵循：

1. 保留当前根路径；
2. 每个持久化版本有明确 `schemaVersion`；
3. 兼容读取器先解析旧版本，再迁移到目标内存模型；
4. 写出只使用当前批准版本；
5. 不在加载器中静默猜测字段含义；
6. 任何不可逆转换先 Dry Run，并保存迁移结果；
7. 旧文件历史不被重写。

## 6. Runtime 与交付契约

### 6.1 ResolvedProjectModel

编译器在 ProjectDocument 与 RuntimeSnapshot 之间生成内存态 `ResolvedProjectModel`：

- 所有版本选择已解析；
- 所有引用已链接；
- 类型、单位和能力已校验；
- 对象图和应用图完整；
- 约束和迁移结果已固定；
- 不包含未解析选择器和 UI 临时状态。

它是编译器内部权威 IR，不直接作为长期持久化事实源。

### 6.2 RuntimeSnapshot

RuntimeSnapshot 是不可变运行语义快照，至少包括：

- 源 ProjectId、RevisionId 和发布基线；
- 已解析定义闭包；
- 对象实例、结构和关系运行视图；
- 属性、状态、命令和事件入口索引；
- 能力绑定和可用性依赖；
- Adapter 端点与转换计划；
- 数据连接执行计划；
- Rule、Action 和 ActionPlan 执行计划；
- 告警、趋势、历史和诊断计划；
- 约束和接纳要求；
- 语义摘要和编译器版本。

RuntimeSnapshot 不保存 Runtime 当前事实。

### 6.3 RuntimePackageManifest

RuntimePackageManifest 包括：

- ArtifactId 和包版本；
- RuntimeSnapshot 摘要；
- 全部依赖和资产摘要；
- 目标平台和扩展要求；
- 编译器、Schema 和规则版本；
- 构建时间、构建输入和可重复构建信息；
- 完整性摘要和签名；
- 迁移、兼容和校验证据；
- 支持的回退目标。

包中不得存在 VersionRange、未解析引用和外部“最新版”。

### 6.4 Runtime State

运行状态使用独立存储和接口：

- ValueFact；
- StateFact 和 StateTransitionFact；
- CommandRequest、CommandExecution、CommandResult；
- EventOccurrence 与 EventDelivery；
- RuleEvaluation、ActionExecution、ActionPlanExecution；
- AlarmInstance、TrendSample、DiagnosticFact；
- CapabilityAvailability 和 RuntimeHealth。

当前视图可以重建，历史事实不可变。

## 7. 资产机器契约

### 7.1 Component

Component 机器契约只能声明：

- 组件身份和版本；
- Designer/Runtime 入口；
- 组件属性和表现参数；
- 对对象成员或能力元素的绑定要求；
- 所需资源和依赖；
- 权限和运行环境要求。

组件不重新定义工业对象属性、命令或状态。

### 7.2 Kit

Kit 目标契约只聚合版本化引用：

- ModelDefinitionRef；
- CapabilityDefinitionRef；
- ComponentRef；
- 规则、表达式、图形和 Adapter 扩展引用；
- 依赖 Kit；
- 兼容范围和资产闭包要求。

当前 `objectTypes`、`variables`、`methods`、`stateMachines`、`baseType` 进入 `legacySemanticPayload` 兼容读取区，禁止新增生产语义。迁移完成后从规范契约移除。

### 7.3 Template

Template 包括：

- Template 身份和版本；
- Kit 引用；
- ProjectDocument 骨架片段；
- 参数声明；
- 创建规则；
- 必需定义和资产；
- 创建后校验要求。

Template 创建工程后，工程实例拥有自己的稳定身份，不能继续依赖模板内部位置作为身份。

### 7.4 AssetPackage

AssetPackageManifest 包括：

- 包身份、版本和摘要；
- 资产清单和逐项摘要；
- 依赖闭包；
- 签名和来源；
- 许可和分类；
- 支持平台；
- 安装、升级和回退规则。

资产包是交付容器，不是模型语义事实源。

## 8. 标准 C++20 领域模型

### 8.1 模块划分

目标模块：

```text
huayan::model::foundation
huayan::model::types
huayan::model::object
huayan::model::capability
huayan::model::application
huayan::model::constraint
huayan::model::engineering
huayan::model::runtime
huayan::model::asset
huayan::model::compiler
huayan::model::validation
huayan::model::migration
huayan::model::serialization
```

核心模块不依赖 Qt、QML、数据库客户端、网络协议库和 UI 框架。

### 8.2 强类型身份

使用不同 C++ 值类型而非统一 `std::string`：

```text
DefinitionId
ElementId
ObjectInstanceId
RelationInstanceId
ProjectId
RevisionId
ExecutionId
ArtifactId
```

每个类型提供：

- 规范解析；
- 比较和哈希；
- 文本序列化；
- 空值禁止；
- 不隐式转换为其他 ID 类型。

### 8.3 版本与引用值对象

```text
SemanticVersion
VersionRange
DefinitionRef
ElementRef
ObjectRef
ObjectMemberRef
ArtifactRef
```

解析失败返回结构化 Result，不抛出不可定位的通用异常。

### 8.4 类型与值

C++ `TypeRef` 使用 `std::variant` 或等价判别联合；`Value` 使用明确变体：

- bool；
- Integer；
- Decimal；
- Real；
- UTF-8 String；
- ByteString；
- Instant；
- Duration；
- EnumValue；
- StructValue；
- CollectionValue；
- ReferenceValue；
- NullValue。

Decimal 使用专用精确类型，不使用 double 代替。时间使用 `std::chrono` 和明确时区/UTC 约束。

### 8.5 不可变定义

已解析定义以不可变值对象或 `shared_ptr<const T>` 暴露。修改通过 Builder 或定义修订命令产生新版本，不允许调用者原地修改已生效定义。

### 8.6 聚合根

主要聚合根：

- ObjectTypeDefinition；
- CapabilityDefinition；
- IndustrialApplicationDefinition；
- ConstraintDefinition；
- MigrationPlan；
- ProjectDocument；
- RuntimeSnapshot；
- RuntimePackageManifest；
- ComponentDefinition、KitDefinition、TemplateDefinition、AssetPackageManifest。

聚合根内部成员使用稳定 ID 索引，禁止依赖 vector 下标作为身份。

### 8.7 序列化隔离

领域类型不直接包含 JSON、QVariant、QObject、数据库 ORM 和协议类型。

使用独立适配器：

```text
JsonSchemaDocumentReader / Writer
LegacyProjectDocumentReader
ProjectDocumentSerializer
RuntimeSnapshotSerializer
AssetPackageSerializer
QtViewModelAdapter
ProtocolMappingAdapter
```

序列化 DTO 可以与领域类型结构不同，但映射必须有测试和诊断。

### 8.8 Result 与诊断

C++20 不依赖 `std::expected`。项目提供统一：

```text
Result<T>
  success(T)
  failure(DiagnosticSet)
```

禁止使用 `bool validate(...)` 作为权威校验接口。布尔值只能是结果的便捷投影。

### 8.9 仓储接口

核心接口包括：

- `IDefinitionRepository`：按身份和具体版本读取不可变定义；
- `IProjectRepository`：按 ProjectId/RevisionId 读取工程修订；
- `IAssetRepository`：按 ArtifactRef 读取资产；
- `IPackageRepository`：按摘要读取不可变运行包；
- `IMigrationRepository`：读取迁移计划；
- `IRuntimeFactStore`：保存运行事实，不实现工程编辑。

Repository 不负责猜测版本和静默迁移，解析与迁移由专门服务承担。

## 9. 模型编译器架构

### 9.1 编译器定位

模型编译器把工程和定义输入转换为可验证、可重复、不可变的运行投影。它不是 Runtime 执行器，也不是 Designer 文件读写工具。

```text
输入
  ProjectDocument
  Definition Repositories
  Asset Repositories
  Constraint/Migration Rules
  Target Profile
        ↓
解析与规范化
        ↓
版本解析与锁定
        ↓
符号表与引用链接
        ↓
类型、单位、结构、行为、能力、应用校验
        ↓
迁移与影响处理
        ↓
ResolvedProjectModel
        ↓
Runtime IR / Asset Closure / Publish Manifest
        ↓
RuntimeSnapshot + RuntimePackage
```

### 9.2 编译阶段

#### P0 输入接纳

- 识别 Schema 版本；
- 校验编码和基本完整性；
- 选择兼容读取器；
- 记录输入摘要。

#### P1 结构解析

- JSON Schema 结构校验；
- 构建 DTO；
- 保留字段位置和来源信息；
- 不执行语义猜测。

#### P2 规范化

- 旧格式迁移到当前内存模型；
- 规范化 ID、版本、时间和十进制；
- 形成规范字段路径；
- 保存迁移证据。

#### P3 版本解析

- 解析 DefinitionSelector 和 VersionRange；
- 检查来源、签名和兼容规则；
- 锁定具体版本；
- 形成 resolutionLock。

#### P4 符号表构建

- 注册定义、元素、对象、关系、应用角色和资产身份；
- 检查重复和身份冲突；
- 建立跨定义和跨工程索引。

#### P5 引用链接

- 解析 DefinitionRef、ElementRef、ObjectRef 和 ObjectMemberRef；
- 检查类别、作用域和版本；
- 未解析引用形成 Blocker。

#### P6 类型和值校验

- 类型身份和方向；
- Optional、Nullable 和值存在性；
- 单位、量纲和数量种类；
- 精度、值域和转换；
- 默认、初始和替代值规则。

#### P7 结构校验

- 部件单父、无环、有限；
- 基数和类型约束；
- 关系端点、角色、方向和基数；
- 分离、替换和共享对象规则。

#### P8 行为校验

- 状态域完整性；
- 命令生命周期和完成条件；
- 幂等、并发和取消语义；
- 事件载荷、来源、因果和顺序；
- 组合对象行为映射。

#### P9 能力符合性

- 逐元素映射；
- 输入/输出方向兼容；
- 依赖能力；
- 委派、聚合、派生和适配路径；
- 定义符合性和实例符合性证据。

#### P10 工业应用校验

- 对象角色和绑定；
- 数据连接方向、权威和转换；
- Trigger、Condition、Rule、Action 和 Plan；
- 告警、趋势、历史和诊断；
- 幂等、循环、恢复和运行边界。

#### P11 约束与发布闭包

- 执行 D7 约束；
- 汇总 Blocker/Error/Warning/Info；
- 检查全部依赖和资产闭包；
- 对发布配置失败关闭。

#### P12 Lowering 与优化

- 生成运行入口索引；
- 生成 Adapter 转换计划；
- 生成数据连接图；
- 生成规则和 Action 执行计划；
- 生成监测计划；
- 删除仅设计期信息；
- 不改变语义结果。

#### P13 产物生成

- RuntimeSnapshot；
- RuntimePackageManifest；
- 资产闭包；
- 诊断与证据报告；
- 语义摘要和内容摘要。

### 9.3 编译器接口

目标接口：

```text
ModelCompiler::compile(CompileRequest) -> Result<CompileOutput>

CompileRequest
  projectRevision
  validationProfile
  targetProfile
  repositories
  compilerOptions

CompileOutput
  resolvedProject
  runtimeSnapshot
  packageManifest
  diagnostics
  evidence
  dependencyGraph
  digests
```

编译器对同一输入、同一规则版本和同一目标配置必须产生同一语义结果和摘要。

### 9.4 中间表示

编译器至少维护：

- `ParsedDocument`：保留语法位置；
- `NormalizedProject`：统一当前语义结构；
- `ResolvedSemanticGraph`：所有引用和版本已解析；
- `ValidatedProjectGraph`：带诊断和证据；
- `RuntimeIR`：面向执行的不可变图；
- `PackageBuildGraph`：面向交付的依赖闭包。

这些 IR 不要求与 JSON 或 C++ 公开领域类型一一同构。

### 9.5 确定性构建

确定性要求：

- 规范 UTF-8；
- 对象键规范排序；
- 语义无序集合按稳定身份排序后散列；
- 保留有业务意义的数组顺序；
- Decimal、Instant、Duration 使用规范文本；
- 构建时间不进入 semanticDigest；
- 随机 ID 不在编译阶段生成；
- 依赖和工具版本进入 buildDigest；
- 摘要算法至少使用 SHA-256。

区分：

- `semanticDigest`：语义内容摘要；
- `contentDigest`：完整序列化内容摘要；
- `buildDigest`：输入、工具链和目标配置摘要。

### 9.6 增量编译

增量编译基于稳定身份依赖图：

- 定义到元素；
- 对象到类型和部件；
- 关系到端点；
- 能力要求到实现；
- 应用绑定到对象成员；
- 规则和监测到输入；
- 投影到源语义。

缓存键必须包含源摘要、规则版本、目标配置和编译器版本。任何依赖变化都必须失效相关缓存。

增量结果用于 Designer 交互反馈；发布前必须执行权威完整编译，增量结果不能单独批准发布。

## 10. 校验、兼容与迁移实现

### 10.1 校验配置

统一支持：

- DraftInteractive；
- DraftFull；
- EffectiveBaseline；
- Publish；
- RuntimePackageBuild；
- RuntimeAdmission；
- RuntimeContinuousCheck。

不同配置共享诊断结构，但覆盖范围和阻断规则不同。

### 10.2 约束表达执行器

约束表达执行器必须：

- 受类型；
- 无副作用；
- 可静态分析；
- 只读取显式上下文；
- 返回 Satisfied、Violated、Unknown；
- 保存输入和规则证据；
- 不允许直接调用网络、文件、数据库或外部设备。

脚本扩展必须运行在受限、版本化沙箱中，并通过受控函数注册表访问数据。

### 10.3 兼容评估

兼容评估输入：

- source DefinitionRef；
- target DefinitionRef；
- 使用方向；
- 使用上下文；
- 依赖闭包；
- 规则版本。

输出：

- Compatible；
- Conditionally Compatible；
- Incompatible；
- Unresolved；
- 逐元素证据；
- 必需迁移；
- 受影响引用。

### 10.4 迁移执行器

迁移执行器采用计划驱动：

```text
analyze
→ build plan
→ dry run
→ require decisions
→ validate target
→ atomic commit
→ record result
```

支持的规范操作：

- PreserveIdentity；
- MapDefinitionVersion；
- MapElementIdentity；
- RewriteReference；
- ConvertValue；
- AddDefault；
- RemoveOptional；
- SplitElement；
- MergeElements；
- ReplaceObject；
- RebuildProjection；
- RequireManualDecision。

迁移不得按相似名称自动确认歧义映射。

## 11. Designer、Runtime 与服务接入

### 11.1 Designer

Designer 通过标准 C++ Facade 使用模型系统：

```text
ProjectSession
DefinitionCatalog
EditCommandService
ValidationService
MigrationService
CompilePreviewService
```

Qt 层只完成：

- QVariant/QML 与领域值转换；
- ViewModel 构建；
- 命令触发；
- 诊断显示；
- 工作区 sidecar。

QML 不直接序列化 ProjectDocument，不直接修改领域聚合。

### 11.2 Runtime

Runtime 只接收：

- RuntimePackage；
- RuntimeSnapshot；
- 部署环境配置；
- 受控运行参数和凭据引用。

Runtime 接纳流程：

```text
verify package
→ verify digest/signature
→ check target profile
→ resolve runtime extensions
→ admission validation
→ load inactive
→ activate
```

Runtime 不加载 Designer 草稿，不执行 VersionRange 解析，不静默迁移工程。

### 11.3 Adapter

Adapter 提供：

- 外部类型到 TypeRef 的映射；
- 地址到 ObjectMemberRef 的工程映射；
- 外部 Method 到 Command 的映射；
- 外部状态/事件到正式状态域和事件的映射；
- 时间、质量和来源转换；
- 写入、确认和失败语义。

Adapter 不能创建模型内核新语义。

### 11.4 资产与发布服务

资产服务按 ArtifactRef 和摘要提供不可变内容。发布服务调用完整编译器，不自行实现第二套解析、校验和依赖闭包逻辑。

## 12. 现有实现收敛路线

### 12.1 EngineeringModels.h

目标处置：

- 保留为过渡 DTO；
- 新功能不得继续增加自由字符串语义字段；
- 按 D9 模块拆分为强类型领域对象；
- 通过 `LegacyEngineeringModelAdapter` 转换到目标 ProjectDocument；
- 完成兼容迁移后废弃聚合头。

### 12.2 hy_project_document.h

目标处置：

- 明确标记为旧项目模型 DTO；
- 禁止新增 tags/pages/bindings 之外的模型语义；
- 提供到目标 ProjectDocument 的单向兼容读取；
- Designer 和 Runtime 不再直接依赖该类型；
- 替换完成后删除。

### 12.3 ProjectValidator

当前 Qt `ProjectValidator` 只作为 UI 兼容层：

- 核心校验迁移到 `huayan::model::validation`；
- Qt 结构只把 DiagnosticSet 投影为界面列表；
- `allowedTagDataTypes()`、`allowedActionTypes()` 等硬编码列表由类型库和定义库替代；
- 权威接口由 bool 迁移为 `Result<ValidationReport>`。

### 12.4 HyRuntimeModelSnapshot

目标处置：

- 不继续扩展页面/Tag 中心结构；
- 由 RuntimeSnapshot Schema 和 RuntimeIR 替代；
- 旧绑定服务通过兼容适配器读取；
- Runtime 完成切换后删除。

### 12.5 HyProjectModelEngine

目标处置：

- 作为兼容 Facade 临时保留；
- 内部委托 ProjectDocumentReader、ValidationService 和 ModelCompiler；
- `validateProject` 返回结构化结果；
- `buildRuntimeSnapshot` 只能基于完整编译结果；
- 最终拆分为清晰服务，不再承担所有职责。

### 12.6 Kit Schema

目标处置：

1. 冻结旧语义字段，不再扩展；
2. 新 Kit 使用版本化引用；
3. 兼容读取器把旧 objectTypes/methods/stateMachines 转成候选迁移输入；
4. 经人工确认形成 ModelDefinition/Command/StateDomain；
5. 新格式写出不再包含旧字段；
6. 经过一个明确兼容窗口后移除读取支持。

## 13. 实施阶段

### 阶段 I：基础值对象

- ID、Version、Ref；
- TypeRef、Value、ValueFact；
- Diagnostic、Result、Evidence；
- 规范序列化和摘要。

验收：标准 C++20、无 Qt、单元测试覆盖解析和不变量。

### 阶段 II：Schema 模块化

- 建立 common 和 type-system；
- 建立对象、能力、应用、约束和迁移 Schema；
- 强化当前 ProjectDocument 根；
- 建立旧格式兼容读取测试。

验收：不存在第二根契约，旧工程可读，新工程可验证。

### 阶段 III：领域模型

- 建立不可变定义聚合；
- 建立强类型工程聚合；
- 建立运行和资产聚合；
- 建立序列化适配器。

验收：核心模块无字符串袋和 Qt 类型。

### 阶段 IV：解析、校验与迁移

- Schema 接纳；
- 版本解析和符号表；
- 引用、类型、结构、行为、能力和应用校验；
- 约束执行和迁移引擎。

验收：D1～D7 每条不变量均有测试映射。

### 阶段 V：编译与发布

- ResolvedProjectModel；
- RuntimeIR；
- RuntimeSnapshot；
- RuntimePackageManifest；
- 确定性摘要和完整编译。

验收：同输入可重复产出相同摘要，未解析依赖失败关闭。

### 阶段 VI：Designer 与 Runtime 接线

- Designer 领域会话和命令；
- Qt ViewModel 适配；
- Runtime 接纳和激活；
- Adapter 映射。

验收：UI 和 Runtime 不再直接依赖旧 DTO。

### 阶段 VII：旧实现退场

- 停止写出旧格式；
- 清除重复模型；
- 移除 Kit 旧语义字段；
- 删除 Qt 核心校验路径；
- 增加防回归门禁。

验收：仓库中只保留一套目标领域模型和受控兼容适配器。

## 14. 验收矩阵

| 设计域 | 机器契约 | C++ 类型 | 编译阶段 | 权威测试 |
|---|---|---|---|---|
| 身份与版本 | common | foundation | P0～P5 | ID/版本/引用解析 |
| 类型与值 | type-system | types | P6 | 精度、单位、Optional/Nullable |
| 对象结构 | object-definition | object | P7 | 单父、无环、基数、关系 |
| 行为 | object-definition | object/runtime | P8 | 状态、命令、事件 |
| 能力 | capability-definition | capability | P9 | 方向兼容、符合性证据 |
| 工业应用 | application-definition | application | P10 | 连接、规则、Action、监测 |
| 约束与迁移 | constraint/migration | validation/migration | P11 | 三值、失败关闭、原子迁移 |
| 工程 | project-document | engineering | P0～P11 | 旧格式迁移、引用闭包 |
| Runtime | runtime-snapshot | runtime | P12～P13 | 确定性、接纳、历史边界 |
| 资产与发布 | asset/package manifest | asset/runtime | P11～P13 | 闭包、摘要、签名 |

## 15. D9 核心不变量

1. ProjectDocument 保持唯一工程根契约；
2. 模型语义 Schema 不依赖 ProjectDocument；
3. 资产契约不定义模型内核；
4. 核心领域不依赖 Qt；
5. 身份类型不可互相隐式转换；
6. 新身份采用规范 UUID，名称不是身份；
7. 已生效定义不可原地改写；
8. 有效工程和包只保存具体版本；
9. VersionRange 不进入 RuntimePackage；
10. 引用必须结构化且类别可校验；
11. 路径和下标不是正式引用；
12. Decimal 不经过 double；
13. Enum 保存成员 ID，不保存显示名称作为事实；
14. Struct 字段按 ElementId 关联；
15. Null、Absent、Unknown、Invalid 分离；
16. 质量不嵌入值载荷；
17. 默认、初始、当前和替代值分离；
18. 对象定义、实例和运行事实分离；
19. 部件保持单父无环；
20. 关系实例拥有独立身份；
21. 状态域不退化为枚举属性；
22. 命令请求、执行和结果分离；
23. Method 只能通过映射进入 Command；
24. 事件发生与投递分离；
25. 能力不建立第二套对象接口；
26. 能力符合性保存逐元素证据；
27. 组合对象不自动继承部件能力；
28. 应用只消费对象正式语义；
29. 数据连接不等于结构关系或页面连线；
30. Action 不替代 Command；
31. Condition 和约束均为无副作用三值求值，但事实所有权不同；
32. 监测定义不复制原始运行事实；
33. 告警确认不等于条件清除；
34. 约束结果不能只有 bool；
35. 发布校验对 Unknown/Unresolved 失败关闭；
36. 兼容结论具有方向和上下文；
37. 迁移必须计划驱动并保存结果；
38. 歧义身份映射必须人工确认；
39. 有效基线迁移原子切换；
40. 回退不抹除运行事实；
41. Designer ViewModel 不拥有工程事实；
42. QML 不直接写 ProjectDocument；
43. RuntimeSnapshot 是不可变派生产物；
44. Runtime State 不回写工程真相；
45. RuntimePackage 锁定全部依赖；
46. Kit 只聚合版本化引用；
47. 旧 Kit 语义字段不得新增生产语义；
48. 编译器阶段职责明确，不允许加载器静默补语义；
49. 结构解析与语义校验分离；
50. 完整编译是发布权威；
51. 增量编译缓存必须按依赖失效；
52. 相同输入和规则版本产生相同 semanticDigest；
53. 构建时间不影响 semanticDigest；
54. 运行事实历史不可变；
55. 当前视图必须可由历史和快照重建；
56. 序列化 DTO 与领域类型可以不同，但映射必须受测；
57. Repository 不负责猜测版本和静默迁移；
58. Adapter 不反向定义对象语义；
59. 旧模型只能通过兼容适配器进入目标模型；
60. 任何实现不得用技术便利削减 D1～D8 已冻结语义。

## 16. 约束与限制

- 本文不直接改变现有 Schema 和代码；
- 实施必须分阶段保持已有工程可读；
- 兼容窗口、具体版本号和发布节奏由实施计划确定；
- 确定性控制和功能安全仍由 PLC、DCS、SIS 或专用控制器承担；
- Runtime 的高可用、进程调度和数据库选型不属于模型语义内核。

## 17. 相关文档与追踪

- [Huayan 模型体系设计](Huayan模型体系设计.md)
- [Huayan 模型核心语义详细设计](Huayan模型核心语义详细设计.md)
- [Huayan 类型系统、单位与值语义详细设计](Huayan类型系统单位与值语义详细设计.md)
- [Huayan 对象结构、关系与组合详细设计](Huayan对象结构关系与组合详细设计.md)
- [Huayan 状态、命令与事件行为模型详细设计](Huayan状态命令与事件行为模型详细设计.md)
- [Huayan 能力体系详细设计](Huayan能力体系详细设计.md)
- [Huayan 工业应用模型详细设计](Huayan工业应用模型详细设计.md)
- [Huayan 约束、校验、版本与迁移详细设计](Huayan约束校验版本与迁移详细设计.md)
- [Huayan 模型技术域投影详细设计](Huayan模型技术域投影详细设计.md)
- [Huayan 模型体系 D1-D9 完整性审查报告](../13-过程产物/Huayan模型体系D1-D9完整性审查报告.md)
- GitHub Issue #1195

## 18. 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-31 | 冻结 D9 机器契约、C++20 领域模型、编译器和现有实现收敛设计 | 架构负责人 | 项目负责人批准 |

## 约束与限制

本文不得改变《Huayan 产品定义》、正式需求和《Huayan 模型体系设计》0.13 的上位边界；字段、代码、进程、部署和当前实现状态以对应机器事实及测试证据为准。

## 相关文档与追踪

- 当前模型规范：`docs/zh-CN/04-系统架构/Huayan模型体系设计.md`
- 模型基线决策：`docs/zh-CN/04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md`
- 文档体系产品表达终验：GitHub Issue #1209
- 模型事实源纠正：GitHub Issue #1210

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-03 | 纳入统一文档结构与模型事实源终验追踪 | 文档责任人 | 项目负责人 |
