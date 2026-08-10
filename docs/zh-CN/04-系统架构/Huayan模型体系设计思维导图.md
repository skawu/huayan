---
doc_id: HY-ARCH-MAP-001
title: Huayan 模型体系设计思维导图
locale: zh-CN
document_type: architecture-overview-map
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: current-and-target
document_revision: "0.14"
product_baseline: all
owner: architecture-owner
reviewers: [product-owner, requirements-owner, software-design-owner, security-compliance-owner, qa-owner]
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-08-10
review_due: 2027-02-03
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-ARCH-MODEL-DESIGN-001
source_commit: null
supersedes: []
trace_links: ["#1203", "#1204", "#1205", "#1208"]
generated_from: null
---

# Huayan 模型体系设计思维导图

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-MAP-001 | 0.14 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — | 2026-08-10 |
<!-- DOC-CONTROL:END -->

## 目的

以可复制、可导入思维导图工具的 Markdown 层级结构，提供《Huayan 模型体系设计》0.13 已生效基线的总体结构、详细设计、事实边界和核心不变量摘要。

本文只提供结构化摘要，不形成独立模型语义。发生歧义时，以《Huayan 模型体系设计》正文为准。

0.13 已完成一致性复审。思维导图与统一正文同步生效，不再因非阻塞易读性或实现建议继续修改。

## Huayan 模型体系设计

### 第一部分：总体设计

#### 0. 目标读者与前置阅读

- 项目、产品、架构、模型、Designer、Runtime、安全与测试负责人
- 承担模型下位设计和实现的高级工程人员
- 前置阅读
  - Huayan 产品定义
  - 正式需求基线
  - Huayan 工程主流程
  - Designer 与 Runtime 产品职责
- 不是产品介绍、用户说明书或新成员入门材料

#### 1. 产品定位与模型目标

- 面向工业现场与工程交付
- 模型驱动工业应用平台
- 以组态方式构建工业应用的用户交互界面
- 提供设计器（Designer）与运行时（Runtime）两种形态
- Designer 与 Runtime 共享统一的模型、工程、发布与运行语义
- 覆盖工业应用从设计到运行的完整生命周期
- 工业对象作为应用主体
- 完整工程闭环
  - 场景与需求
  - 工业对象建模
  - 工程实例化
  - 数据接入与映射
  - 页面、行为与监测
  - 校验、预览与发布
  - 运行、诊断与维护
  - 模型、知识与资产复用
- 设计事实、知识定义事实、候选派生知识、已确认知识与运行事实分离
- 定义、实例、发布与运行投影分离
- 一套语义，多种受控表示
- 行业可扩展与语义可解释

#### 2. 产品闭环对模型的要求

- 工程创建
- 工业对象建模
- 数据接入
  - 来源
  - 三类时间
  - 质量
  - 类型与单位转换
  - 迟到、乱序、重复和缺口
- 页面与交互
- 行为配置
- 监测配置
- 行业语义与知识复用
- 校验与预览
- 发布与运行
- 升级与维护

#### 3. 模型体系总体结构

- 五个协作组成部分
  - 公共模型基础
  - 核心语义模型
    - 工业对象模型
    - 工业应用模型
  - 工程聚合模型
  - 资产与复用模型
  - 发布与运行投影模型
- 五个组成部分不是简单线性五层
- 本体与语义知识模型
  - 横切语义扩展
  - 不是第三个核心语义域
  - 不是对象和应用模型的上位元模型
  - 本体定义作为版本化语义资产
  - 工程锁定本体版本作为语义上下文
  - 知识投影不复制高频运行历史

#### 4. 模型间总体关系

- 定义 → 工程实例 → 发布基线 → RuntimeSnapshot → RuntimePackage → 运行事实
- 外部数据 → 对象事实 → Rule → Action → Command
- 对象语义 → 页面与 Component
- 对象事实与应用结果 → 告警、趋势、历史和诊断
- 模型、能力和本体 → Component / Kit / Template / AssetPackage → 工程
- Concept → 显式映射 → 对象类型 / 能力 / 资产等概念型元素
- Semantic Relation → 显式映射 → Relation Definition / Relation Role 等关系型元素
- 外部标准与协议 → 显式映射 → Huayan 模型语义

#### 5. 事实所有权

- 对象成员定义 → Object Type Definition
- 能力语义 → Capability Definition
- 对象实例和配置 → Engineering Project
- 可复用应用结构 → Industrial Application Definition
- 对象分配、成员绑定和工程特定配置 → Industrial Application Instance
- 本体概念和语义关系 → Ontology Definition
- 本体与模型映射 → Semantic Mapping Definition
- 未确认推断结论 → Candidate Derived Knowledge
- 经批准推断结论 → Confirmed Knowledge
- 工程身份与修订 → Engineering Project
- 资产封装 → Asset and Reuse Model
- 发布锁定 → Release Baseline
- 当前值、State、Event、Execution、Alarm、Diagnostic → Runtime Facts
- 历史值与轨迹 → Runtime History
- 工作区状态 → Workspace Sidecar
- 授权和审计 → Security and Audit Facts，模型保存要求或引用

#### 6. 总体设计原则

- 工业对象优先
- 定义、实例、发布和运行分离
- 组合优先，继承受限
- 稳定身份和具体版本
- State、Command、Event 分离
- Data Connection、Relation 和页面连线分离
- Action 不替代 Command
- Event 发生与投递分离
- Alarm Definition 与 Alarm Instance 分离
- 离线与在线同一工程语义
- 授权、能力、可用性和现场许可分离
- 迟到和历史修正可追踪
- 规模和性能由版本质量基线管理
- 本体不建立第二套对象语义
- 本体开放世界推断不替代工程失败关闭校验
- 推断结果经确认后才能成为工程事实

#### 7. 生命周期

- Definition
  - Draft
  - Effective
  - Deprecated
  - Retired
- Engineering Project
  - Draft
  - Validated
  - Effective
  - Superseded / Archived
- Runtime
  - Effective Engineering Baseline
  - Release Candidate
  - Release Baseline
  - RuntimePackage Build
  - Deployed
  - Loaded
  - Admitted
  - Activated
  - Deactivated
  - Rolled Back / Replaced
- Knowledge Definition
  - Draft
  - Effective
  - Deprecated
  - Retired
- Derived Knowledge
  - Candidate
  - Confirmed
  - Invalidated

#### 8. 模型体系边界

- 工业控制边界
- 用户界面边界
- 高可用与冗余边界
- 智能辅助边界
- 规模与质量边界
- 授权与审计边界
- 本体和知识图谱边界
  - OWL/RDF/图数据库不是工程事实源
  - 高频运行事实不复制为知识事实源

#### 9. 产品级验证场景

- 泵站或流体输送
- 机床或生产单元
- 纯逻辑工业服务
- 三类场景使用同一基础语义
- 行业分类和语义映射不改变对象模型

### 第二部分：详细设计

#### 10. 公共语义基础

- Model Definition
- Definition / Instance / Projection
- Model Element
- 稳定身份
- 名称和路径不是身份
- 版本范围与具体版本
- 来源与证据

#### 11. 类型、单位和值语义

- 基础类型
  - Boolean
  - Integer
  - Decimal
  - Real
  - String
  - Binary
  - Instant
  - LocalDate
  - LocalTime
  - LocalDateTime
  - Duration
  - Reference
- 复合类型
  - Enum
  - Struct
  - Variant
  - Sequence
  - Set
  - Map
- 名义类型与语义标量
- 禁止无类型逃逸
- Enum 成员身份与外部码分离
- Variant 稳定判别
- Reference 目标类别和版本
- Optional 与 Nullable 分离
- Present / Absent
- Absent Reason
- Null 不是缺失
- Unknown / Invalid 不是普通值
- 精确与近似数值
- 范围、精度、容差和舍入
- 量纲、数量种类和单位
- 数量运算
- 时间类型与时区歧义
- 值事实
  - 存在性
  - 载荷
  - 源时间
  - 接收时间
  - 处理时间
  - 质量
  - 来源
- 质量传播、过期和替代
- Default / Initial / Configuration / Current / Substituted 分离

#### 12. 表达式与约束语义

- 类型化
- 确定性
- 可终止
- 无副作用
- 明确不可变快照
- 纯函数白名单
- 跨对象引用
  - 显式声明输入
  - 稳定引用
  - 同一快照
  - 禁止任意图遍历
- 历史值查询
  - 普通 Condition 不直接查询历史
  - 由有界监测或聚合形成输入
- True / False / Unknown
- NotApplicable
- 基础设施失败独立报告
- 具体机器文法服从机器契约详细设计

#### 13. 工业对象模型

- Object Type Definition
- Object Instance
- Property
  - Parameter
  - Configuration
  - Measurement
  - Computed
  - Write Lifecycle
- Part
  - 强拥有
  - 有限、单父、无环
  - 稳定部件身份
- Relation
  - 不拥有端点
  - 独立身份
  - 复杂多方关系建模为对象
- Copy / Replace / Reconnect
- State Domain
  - 多正交状态域
  - 当前状态事实
  - State Transition Fact
  - Initial Definition 不等于 Current State
- Command
  - Definition
  - Request
  - Authorization
  - Acceptance / Rejection
  - Execution
  - Result
  - Authoritative Completion
  - Idempotency
  - Retry / Recovery
  - Concurrency / Cancellation
  - OutcomeUnknown
- Event
  - Definition
  - Occurrence
  - Delivery
  - Subscription
  - 三类时间
  - 迟到、乱序、重复和回放
- Capability
  - Definition
  - Element
  - Requirement
  - Direct / Delegated / Aggregated / Derived / Adapted Implementation
  - Direction Compatibility
  - Conformance Evidence
  - Runtime Availability
  - Runtime Readiness
- Object Constraint

#### 14. 工业应用模型

- Industrial Application Definition / Instance
- Application Object Role
- Engineering Binding
  - Candidate
  - Resolved
  - Invalid
  - Unresolved
- Data Connection
  - Endpoint Category
  - Direction
    - Read
    - Write
    - Bidirectional
  - Value Formation
    - Direct
    - Transformed
    - Derived
    - Arbitrated
  - Authority Model
  - Transform Chain
  - Time / Quality / Provenance
  - Write Lifecycle
  - Feedback Loop Boundary
- Presentation Orchestration
  - Page
  - Component Instance
  - Presentation Binding
  - Interaction
  - Workspace Sidecar
  - Optimistic / Predicted / Authoritative Separation
- Behavior Orchestration
  - Trigger
  - Condition
  - Rule
  - Rule Evaluation
  - Action Type
  - Action Lifecycle
  - Action / Command Boundary
  - Action Plan
  - Compensation
  - Deduplication and Recovery
- Monitoring
  - Alarm Definition
  - Alarm Instance
  - Alarm Lifecycle
  - Flood Control
  - First-Out
  - Trend
  - History
  - Diagnostic
  - Fact / Notification Separation

#### 15. 工程模型

- Project Identity
- Project Revision
- Object Instance
- Industrial Application Instance
- Application Binding
- Page / Navigation
- Data Source / Data Connection
- Behavior / Monitoring Configuration
- Ontology and Semantic Mapping Reference
- Asset Reference
- Validation Summary
- Draft / Validated / Effective / Superseded / Archived
- Discovery Produces Candidate Only
- Workspace Sidecar
- Offline / Online Same Semantics
- Conflict Merge by Stable Identity
- Import / Export / Migration

#### 16. 资产与复用模型

- Model / Capability / Application / Ontology Asset
- Component
- Kit
- Template
- Sample Project
- AssetPackage
- Source / License / Trust / Compatibility
- Asset Dependency Closure
- Asset 不解释模型语义
- Template 实例化创建新身份
- Template 升级不静默修改用户工程

#### 17. 发布与运行投影

- Engineering Baseline
- Release Candidate
- Release Baseline
- RuntimeSnapshot
- RuntimePackage
- Deployment
- Load
- Admission
- Activation
- Runtime Instance
- Runtime Facts
- Runtime History
- Current Projection / Immutable History
- Version and Recovery
- Rollback

#### 18. 约束、校验与诊断

- Constraint Definition
- Validation Configuration
- Validation Run
- Evaluation Result
- Validation Issue
- Validation Summary
- TYPE / OBJ / CAP / APP / ENG / ASSET / ONT / PUB / RT / MIG / SEC / EXT
- Blocker / Error / Warning / Info
- Draft / Interactive / Full / Effective / Publish / RuntimePackage Build / Admission / Continuous
- Incremental Equals Full Semantics
- Unresolved / Violated / Unknown / Internal Failure
- Controlled Exception and Non-Waivable Boundary

#### 19. 版本、兼容与迁移

- Independent Versioned Artifacts
- Deterministic Version Resolution
- Directional Compatibility
- Compatible / Conditionally Compatible / Incompatible / Unresolved
- Change Set
- Impact Analysis
- Migration Plan
- Migration Execution
- Migration Result
- Definition / Engineering / Runtime / History / Asset / Ontology Migration
- Rollback and Forward Repair
- Identity Continuity
- Deprecation and Retirement

#### 20. 跨模型引用与一致性

- 正式引用终点
- 反向引用影响
- 派生、缓存和索引
- 同一成员跨数据、页面、规则、监测和运行保持一致
- 同一 Concept 跨资产、外部映射和工程语义上下文保持一致

#### 21. 本体与语义知识模型

- 横切定位
- Ontology Definition
- Concept Definition
  - Stable Identity
  - Preferred Label
  - Multilingual Label
  - Synonym
  - Definition
  - Broader / Narrower
  - Equivalent / Approximate / Disjoint
- Semantic Relation Definition
- Ontology ↔ Huayan Model Mapping
- External Standard ↔ Ontology Mapping
- Inference Rule
- Candidate Inference Result / Confirmed Knowledge
- Open World vs Engineering Fail-Closed
- Engineering Semantic Context
- Runtime Knowledge Projection
- OWL / RDF / SKOS as External Representation

#### 22. 典型产品流程

- 空白工程创建应用
- Template 创建工程
- 自定义对象模型
- 自定义 Component
- 数据接入到对象语义
- 页面操作到 Command
- 迟到数据与历史修正
- 行业语义映射
- 模型、本体和资产升级

#### 23. 外部标准和协议映射

- Mapping Principle
- OPC UA
- AAS
- IEC 61499
- Modbus
- MQTT
- CAN
- Traditional Tag
- ISA-18.2
- OWL / RDF / SKOS
- External Method → Huayan Command

#### 24. 术语表

- Model Definition / Model Element
- Object Type / Object Instance
- Industrial Application Definition / Instance
- Property / State Domain / Command / Event
- Part / Relation
- Capability / Conformance / Availability / Readiness
- Data Connection
- Action / Action Plan
- Monitoring Definition
- Project Revision
- Release Baseline
- RuntimeSnapshot / RuntimePackage / Runtime Projection
- OutcomeUnknown
- Authorization Requirement
- Ontology Definition / Concept / Semantic Relation / Semantic Mapping / Inference Result

#### 25. 核心不变量

- 唯一事实源
- 稳定身份和具体版本
- 类型、值、时间、质量和来源
- 表达式纯函数、三值和有界历史
- 对象、State、Command 和 Event 边界
- 能力映射、方向、证据、可用性和就绪性
- 应用连接、表现、行为和监测
- 工程候选、Sidecar、冲突和离在线一致
- 资产依赖和 Template 身份
- 发布、RuntimeSnapshot、RuntimePackage 和运行历史
- 校验运行与增量等价
- 授权、审计和现场控制权
- 版本、迁移和历史不重写
- 本体、映射、推断和开放世界边界
- 外部标准映射

#### 26. 文档关系与权威性

- 统一正文取代旧总体设计
- 统一正文取代旧落地总览
- 专题设计只细化，不改变
- 思维导图只摘要
- 质量属性需求管理规模预算
- 安全需求和威胁模型管理授权与审计上位要求
- 机器契约详细设计管理表达式机器文法和技术表示
- 本体产品语义由统一正文直接规定

## 适用范围

适用于快速定位对应规范的结构、概念和关系；具体语义、约束和例外以对应规范正文为准。

## 目标读者

已经阅读对应规范正文，需要快速定位结构与关系的产品、架构、软件设计、开发和测试人员。

## 约束与限制

本文是信息性摘要，不得替代对应规范正文，不得从图示或层级自行推导正文未定义的产品语义。

## 相关文档与追踪

- 当前模型规范：`docs/zh-CN/04-系统架构/Huayan模型体系设计.md`
- 模型基线决策：`docs/zh-CN/04-系统架构/ADR/ADR-HY-009-模型体系总体设计基线.md`
- 文档体系产品表达终验：GitHub Issue #1209
- 模型事实源纠正：GitHub Issue #1210

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.14 | 2026-08-10 | 统一产品定位与 Designer/Runtime 形态表述，承接 Owner 冻结三段文字 | 架构负责人 | 评审中 |
| 0.13 | 2026-08-03 | 与统一正文 0.13 同步，反映目标读者、生命周期、绑定状态、交互调用链、知识事实层次、连接分类和本体映射的一致性收口 | 架构负责人 | 项目负责人 |
| 0.12 | 2026-08-03 | 完成内部全量复审与外部系统性复审，冻结为项目负责人终稿审核候选 | 架构负责人 | 待项目负责人审核 |
| 0.11 | 2026-08-01 | 覆盖授权审计、表达式边界、质量规模和 ISA-18.2 映射 | 架构负责人 | 内部复审发现详细语义压缩过度 |
| 1.3 | 2026-07-31 | 旧总体设计摘要 | 架构负责人 | 项目负责人 |
