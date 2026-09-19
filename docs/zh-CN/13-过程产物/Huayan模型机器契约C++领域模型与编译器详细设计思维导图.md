---
doc_id: HY-ARCH-MAP-MODEL-IMPLEMENTATION-001
title: Huayan 模型机器契约、C++ 领域模型与编译器详细设计思维导图
locale: zh-CN
document_type: model-machine-contract-domain-compiler-map
source_role: canonical
normative_level: informative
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
last_reviewed: 2026-07-31
review_due: 2027-01-31
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-ARCH-MODEL-IMPLEMENTATION-001
source_commit: null
supersedes: []
trace_links: ["#1195", "#1192", "#1189", "#1185", "#1182", "#1180", "#1176", "#1173", "#1171"]
generated_from: null
---

# Huayan 模型机器契约、C++ 领域模型与编译器详细设计思维导图

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-MAP-MODEL-IMPLEMENTATION-001 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-07-31 | 2026-07-31 |
<!-- DOC-CONTROL:END -->

## 目的

以可导入思维导图工具的 Markdown 层级结构，总览 D9 机器契约、标准 C++20 领域模型、模型编译器、迁移与实施收敛方案。规范性结论以正文为准。

## 思维导图

```markdown
# Huayan 模型机器契约、C++ 领域模型与编译器详细设计

- 设计基线与总体原则
  - 完整继承 D1～D8
    - 定义、实例、运行事实分离
    - 类型、单位、值事实
    - 组合、关系与身份
    - 状态、命令、事件
    - 能力与符合性
    - 工业应用与监测
    - 约束、版本、迁移
    - 五类事实与受控投影
  - 核心边界
    - 核心标准 C++20
    - Qt/QML 仅 UI 适配
    - ProjectDocument 唯一工程根
    - Kit/协议/UI 不定义模型内核
    - 统一语义，多种受控表示
    - 不做 JSON/C++/Runtime/DB 一一映射
  - 当前差距
    - ProjectDocument Schema 弱类型
    - 核心数组缺少元素契约
    - EngineeringModels 字符串袋
    - HyProjectDocument 重复工程模型
    - Qt ProjectValidator 侵入核心
    - HyRuntimeModelSnapshot 页面/Tag 中心
    - Kit Schema 混入对象和 Method 语义

- 机器契约体系
  - Schema 目录
    - schemas/project-document.schema.json
      - 唯一工程根契约
    - schemas/model/common.schema.json
    - schemas/model/type-system.schema.json
    - schemas/model/object-definition.schema.json
    - schemas/model/capability-definition.schema.json
    - schemas/model/application-definition.schema.json
    - schemas/model/constraint-definition.schema.json
    - schemas/model/migration-plan.schema.json
    - schemas/runtime/runtime-snapshot.schema.json
    - schemas/runtime/runtime-package-manifest.schema.json
    - schemas/assets/component.schema.json
    - schemas/assets/kit.schema.json
    - schemas/assets/template.schema.json
    - schemas/assets/asset-package-manifest.schema.json
  - 依赖方向
    - common
    - type-system
    - object/capability/application/constraint/migration
    - project-document
    - runtime-snapshot
    - runtime-package
    - assets 只引用语义和工程骨架
  - 公共身份
    - DefinitionId
    - ElementId
    - ObjectInstanceId
    - RelationInstanceId
    - ExecutionId
    - ArtifactId
    - ProjectId / RevisionId
    - 新身份规范 UUID，小写文本，优先 UUIDv7
    - 名称、路径、下标不是身份
  - 版本
    - SemVer 2.0
    - ExactVersion
    - VersionRange
    - 有效工程与包锁定具体版本
    - 禁止最新版和字符串比较
  - 引用
    - DefinitionRef
    - ElementRef
    - ObjectRef
    - ObjectMemberRef
    - ArtifactRef
    - 编辑态 Selector 不进入发布
  - 类型和值
    - TypeRef 判别联合
    - Boolean / Integer / Decimal / Real
    - String / ByteString
    - Instant / Duration
    - Enum 保存 ElementId
    - Struct 字段按 ElementId
    - Reference 结构化
    - Collection 显式类型与顺序
  - 值事实
    - Present / Absent / Unknown / Invalid
    - Null 独立
    - Good / Uncertain / Bad / Unknown
    - sourceTime / receiveTime / processTime
    - source / causation / correlation
    - substitution
  - 诊断和证据
    - 稳定诊断代码
    - Blocker / Error / Warning / Info
    - 编译阶段
    - 目标身份与路径
    - 证据、相关目标、影响和建议
    - 文本只是本地化投影

- 模型与工程契约
  - DefinitionHeader
    - definitionId
    - version
    - kind
    - lifecycle
    - supersedes
    - semanticDigest
  - ElementHeader
    - elementId
    - name
    - kind
    - optional/deprecated
    - semanticDigest
  - ObjectTypeDefinition
    - 属性
    - 状态域
    - 命令
    - 事件
    - 部件声明
    - 关系声明
    - 约束引用
    - 能力实现
  - PropertyDefinition
    - TypeRef
    - 读/写/读写
    - 配置/运行/派生
    - Optional / Nullable
    - 单位/量纲/数量种类
    - 默认/初始
    - 时间/质量/来源
  - StateDomainDefinition
    - 状态和转换
    - 初始化/同步/恢复/修正
    - 守卫和触发
    - 显式事件投影
  - CommandDefinition
    - 输入/输出/结果
    - 接受前置条件
    - 权威完成条件
    - 拒绝/失败/取消/未知
    - 幂等/并发/截止时间
  - EventDefinition
    - 载荷
    - 时间/质量/来源
    - 因果/关联/序列
    - 去重/顺序/修正
  - Part / Relation
    - 部件单父拥有
    - 基数和候选类型
    - 二元关系内核
    - 端点角色和方向
  - CapabilityDefinition
    - 属性/状态/命令/事件能力元素
    - 必需/可选
    - 依赖能力
    - 逐元素实现映射
    - 符合性证据
  - IndustrialApplicationDefinition
    - 对象角色与能力要求
    - 数据连接
    - 页面和组件角色
    - Trigger/Condition/Rule
    - Action/ActionPlan
    - 告警/趋势/历史/诊断
  - ConstraintDefinition
    - 适用性
    - 受类型无副作用表达
    - Satisfied/Violated/Unknown
    - 诊断模板
  - MigrationPlan
    - 源/目标基线
    - 身份映射
    - 引用重写
    - 类型和值转换
    - 拆分/合并/替换
    - 人工决策
    - 前后校验与回退
  - ProjectDocument
    - metadata/schemaVersion/revision
    - resolutionLock
    - objectGraph
    - applicationModel
    - presentationModel
    - adapterMappings
    - assetReferences
    - deploymentProfileRef
    - validationState/migrationState
    - releaseSelection/extensions
    - 不保存 Runtime 当前事实
  - Schema 演进
    - 保持根路径
    - 显式 schemaVersion
    - 旧格式兼容读取
    - 当前格式写出
    - Dry Run 和迁移证据

- C++20 领域模型
  - 命名空间模块
    - foundation
    - types
    - object
    - capability
    - application
    - constraint
    - engineering
    - runtime
    - asset
    - compiler
    - validation
    - migration
    - serialization
  - 强类型值对象
    - 各类 ID 不可隐式转换
    - SemanticVersion / VersionRange
    - DefinitionRef / ElementRef
    - ObjectRef / ObjectMemberRef
    - ArtifactRef
  - TypeRef 与 Value
    - std::variant 或等价判别联合
    - Decimal 专用精确类型
    - std::chrono 时间
    - 无自由字符串 Any
  - 不可变定义
    - 值对象或 shared_ptr<const T>
    - Builder/修订命令产生新版本
    - 禁止原地修改生效定义
  - 聚合根
    - ObjectTypeDefinition
    - CapabilityDefinition
    - IndustrialApplicationDefinition
    - ConstraintDefinition
    - MigrationPlan
    - ProjectDocument
    - RuntimeSnapshot
    - RuntimePackageManifest
    - Component/Kit/Template/AssetPackage
  - 序列化隔离
    - 领域模型不含 JSON/QVariant/QObject/ORM/协议类型
    - 独立 Reader/Writer/Adapter
    - DTO 与领域结构可不同
  - Result 与诊断
    - Result<T>
    - success / DiagnosticSet
    - bool 只作便捷投影
  - Repository
    - IDefinitionRepository
    - IProjectRepository
    - IAssetRepository
    - IPackageRepository
    - IMigrationRepository
    - IRuntimeFactStore
    - 不猜版本、不静默迁移

- 模型编译器
  - 输入
    - ProjectDocument
    - Definition/Asset Repositories
    - Constraint/Migration Rules
    - Target Profile
  - P0 输入接纳
    - Schema 版本
    - 编码与摘要
    - 兼容读取器
  - P1 结构解析
    - Schema 校验
    - DTO 和位置来源
  - P2 规范化
    - 旧格式迁移
    - ID/版本/时间/Decimal 规范化
  - P3 版本解析
    - Selector/Range
    - 具体版本锁定
    - resolutionLock
  - P4 符号表
    - 定义/元素/对象/关系/角色/资产
  - P5 引用链接
    - 类别/作用域/版本
    - 未解析为 Blocker
  - P6 类型和值
    - Optional/Nullable
    - 单位/量纲/数量种类
    - 精度/值域/转换
  - P7 结构
    - 单父/无环/基数/关系
  - P8 行为
    - 状态/命令/事件/组合行为
  - P9 能力
    - 元素映射/方向兼容/依赖/证据
  - P10 应用
    - 角色/连接/规则/Action/监测
  - P11 约束与发布闭包
    - D7 约束
    - 依赖和资产闭包
    - 失败关闭
  - P12 Lowering
    - 入口索引
    - Adapter 转换
    - 数据连接图
    - 规则/Action/监测计划
  - P13 产物
    - RuntimeSnapshot
    - RuntimePackageManifest
    - 诊断和证据
    - 摘要
  - IR
    - ParsedDocument
    - NormalizedProject
    - ResolvedSemanticGraph
    - ValidatedProjectGraph
    - RuntimeIR
    - PackageBuildGraph
  - 确定性
    - 规范 UTF-8 和排序
    - Decimal/时间规范文本
    - semanticDigest/contentDigest/buildDigest
    - SHA-256
  - 增量编译
    - 稳定身份依赖图
    - 缓存按摘要/规则/目标/编译器版本
    - 发布前完整编译权威

- Runtime、资产与系统接入
  - ResolvedProjectModel
    - 全版本和引用已解析
    - 类型/结构/能力/应用已校验
    - 编译器内部权威 IR
  - RuntimeSnapshot
    - 源工程修订和发布基线
    - 定义闭包和对象图
    - 成员入口和能力绑定
    - Adapter/数据连接/规则/Action/监测计划
    - 不包含当前运行事实
  - RuntimePackageManifest
    - ArtifactId/版本/摘要
    - 依赖和资产闭包
    - 目标平台
    - 编译器/Schema/规则版本
    - 签名和可重复构建信息
  - Runtime State
    - ValueFact
    - StateFact/Transition
    - Command Request/Execution/Result
    - Event Occurrence/Delivery
    - Rule/Action/Plan
    - Alarm/Trend/Diagnostic
    - 当前视图可重建，历史不可变
  - Component
    - 设计/运行入口
    - 表现参数
    - 成员或能力绑定要求
    - 不定义对象语义
  - Kit
    - 聚合 Model/Capability/Component 等版本化引用
    - 旧 objectTypes/methods/stateMachines 进入兼容区
  - Template
    - Kit + 工程骨架 + 参数 + 创建规则
  - AssetPackage
    - 清单/摘要/依赖/签名/许可/平台
  - Designer
    - ProjectSession
    - DefinitionCatalog
    - EditCommandService
    - Validation/Migration/CompilePreview
    - QML 不写 ProjectDocument
  - Runtime 接纳
    - verify package
    - digest/signature
    - target profile
    - extensions
    - admission
    - inactive load
    - activate
  - Adapter
    - 外部类型、地址、Method、状态、事件映射
    - 时间/质量/来源转换
    - 不创建模型内核语义

- 现有实现收敛、实施与不变量
  - EngineeringModels.h
    - 过渡 DTO
    - 禁止新增字符串语义
    - Legacy Adapter
    - 最终废弃
  - HyProjectDocument
    - 旧 DTO
    - 单向兼容读取
    - Designer/Runtime 去依赖
  - ProjectValidator
    - 核心迁移到标准 C++
    - Qt 只显示 DiagnosticSet
    - bool 接口退场
  - HyRuntimeModelSnapshot
    - RuntimeSnapshot/RuntimeIR 替换
  - HyProjectModelEngine
    - 兼容 Facade
    - 委托 Reader/Validation/Compiler
    - 最终职责拆分
  - Kit 旧字段
    - 冻结
    - 迁移为候选
    - 人工确认
    - 新格式不写出
    - 兼容窗口后移除
  - 七个实施阶段
    - 基础值对象
    - Schema 模块化
    - 领域模型
    - 解析/校验/迁移
    - 编译/发布
    - Designer/Runtime 接线
    - 旧实现退场
  - 六十条核心不变量
    - 唯一根契约
    - 语义与技术域边界
    - 强身份/版本/引用
    - 精确值与值事实
    - 对象/行为/能力/应用完整表达
    - 三值校验和失败关闭
    - 显式迁移和历史不重写
    - UI/Runtime/资产不越权
    - 确定性与完整编译权威
    - 旧实现只经兼容适配器进入目标模型
```

## 约束与限制

本文不独立新增规范性正文未定义的语义，不提供具体工程实例，不替代 D9 正文中的字段、接口、阶段和不变量说明。

## 相关文档与追踪

- [Huayan 模型机器契约、C++ 领域模型与编译器详细设计](../04-系统架构/Huayan模型机器契约C++领域模型与编译器详细设计.md)
- [Huayan 模型体系 D1-D9 完整性审查报告](Huayan模型体系D1-D9完整性审查报告.md)
- GitHub Issue #1195

## 适用范围

适用于快速定位对应规范的结构、概念和关系；具体语义、约束和例外以对应规范正文为准。

## 目标读者

已经阅读对应规范正文，需要快速定位结构与关系的产品、架构、软件设计、开发和测试人员。

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-31 | 建立 D9 最终机器契约、C++ 领域模型和编译器设计总览 | 架构负责人 | 项目负责人批准 |
