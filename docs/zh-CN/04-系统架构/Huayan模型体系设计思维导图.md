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
document_revision: "0.11"
product_baseline: all
owner: architecture-owner
reviewers: [product-owner, requirements-owner, software-design-owner, security-compliance-owner, qa-owner]
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-08-01
review_due: 2027-02-01
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-ARCH-MODEL-DESIGN-001
source_commit: null
supersedes: []
trace_links: ["#1203"]
generated_from: null
---

# Huayan 模型体系设计思维导图

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-MAP-001 | 0.11 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — | 2026-08-01 |
<!-- DOC-CONTROL:END -->

## 目的

以可复制、可导入思维导图工具的 Markdown 层级结构，提供《Huayan 模型体系设计》0.11 评审稿的总体结构、详细设计、事实边界和核心不变量摘要。

本文只提供结构化摘要，不形成独立模型语义。发生歧义时，以《Huayan 模型体系设计》正文为准。

# Huayan 模型体系设计

## 第一部分：总体设计

### 1. 产品定位与模型目标

- 模型驱动工业应用平台
- 本地优先
- 工业对象作为应用主体
- SCADA/HMI 是可承载形态，不是上位定义
- 完整工程闭环
  - 场景与需求
  - 工业对象建模
  - 工程实例化
  - 数据接入与映射
  - 页面、行为与监测
  - 校验、预览与发布
  - 运行、诊断与维护
  - 模型与资产复用
- 设计事实与运行事实分离
- 定义与实例分离
- 一套语义，多种受控表示

### 2. 产品闭环对模型的要求

- 工程创建
  - 空白工程
  - 内置模板
  - 用户模板
  - 示例工程复制
  - 外部导入
  - 既有工程复制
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
- 校验与预览
- 发布与运行
- 升级与维护

### 3. 模型体系总体结构

- 公共模型基础
  - 身份
  - 类型与单位
  - 值事实
  - 引用
  - 表达式
  - 约束与校验
  - 版本、兼容和迁移
- 核心语义模型
  - 工业对象模型
  - 工业应用模型
- 工程聚合模型
- 资产与复用模型
- 发布与运行投影模型
- 五个组成部分不是简单线性五层
  - 公共基础约束全部模型
  - 资产向工程提供版本化内容
  - 核心定义约束工程实例
  - 工程经校验形成发布与运行投影

### 4. 模型间总体关系

- 定义 → 工程实例 → 发布基线 → 运行事实
- 外部数据 → 对象事实 → 应用规则 → Action → Command
- 对象语义 → 页面和组件
- 对象事实与应用结果 → 告警、趋势、历史和诊断
- 定义与能力 → 组件和资产 → Kit/Template → 工程
- 外部标准与协议 → 显式映射 → Huayan 模型语义

### 5. 事实所有权

- 对象成员定义 → 对象类型定义
- 能力语义 → 能力定义
- 对象实例和配置 → 工程模型
- 应用角色、连接、页面、行为和监测 → 应用定义或应用实例
- 工程身份与修订 → 工程模型
- 资产封装 → 资产与复用模型
- 发布锁定 → 发布基线
- 当前值、状态、事件、执行、告警和诊断 → 运行事实
- 历史值与轨迹 → 运行历史
- 工作区状态 → 用户工作区
- 授权和审计 → 安全与审计事实域，模型保存要求或引用

### 6. 总体设计原则

- 工业对象优先
- 定义、实例、发布和运行分离
- 组合优先，继承受限
- 稳定身份
- 显式引用和具体版本
- 状态、Command、Event 分离
- Data Connection、Relation 和页面连线分离
- Action 不替代 Command
- Event 发生与投递分离
- 告警定义与告警实例分离
- 离线与在线同一工程语义
- 授权、能力、可用性和现场许可分离
- 迟到和历史修正可追踪
- 规模和性能由版本质量基线管理

### 7. 模型生命周期

- Definition
  - Draft
  - Effective
  - Deprecated
  - Retired
- Engineering Project
  - Draft
  - Validated
  - Release Candidate
  - Released
  - Superseded / Archived
- Runtime
  - Published
  - Deployed
  - Admitted
  - Activated
  - Deactivated
  - Rolled Back / Replaced

### 8. 模型体系边界

- 工业控制边界
  - 不替代 PLC/DCS/SIS
  - 不承担确定性联锁和功能安全
  - 外部控制系统保留最终拒绝权
- 用户界面边界
- 运行高可用与冗余边界
  - 不在模型中规定主备和集群策略
  - 运行实例和接管关系需有稳定身份
- 智能辅助边界
  - 只形成建议或候选变更
- 规模与质量边界
  - HY-QUA-003 管理版本最大工程规模
- 授权与审计边界
  - 主体、角色、权限
  - 二次确认
  - 双人复核
  - 外部审批
  - 控制权移交
  - 审计关联

### 9. 产品级验证场景

- 泵站或流体输送
- 机床或生产单元
- 纯逻辑工业服务
- 三类场景使用同一基础语义

## 第二部分：详细设计

### 10. 公共语义基础

- Model Definition
- Object Type Definition / Object Instance
- Industrial Application Definition / Instance
- 稳定身份
- 名称和路径不是身份
- 版本范围与具体版本
- 解析失败不得回退最新版

### 11. 类型、单位和值语义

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
- 名义类型和语义标量
- 禁止无类型逃逸
- Optional 与 Nullable 分离
- Present / Absent
- Absent Reason
- Null 不是缺失
- Unknown / Invalid 不是普通值
- 量纲、数量种类和单位
- 值事实
  - 存在性
  - 载荷
  - 源时间
  - 接收时间
  - 处理时间
  - 质量
  - 来源
- Good / Uncertain / Bad / Unknown Quality
- Default / Initial / Configuration / Current / Substituted 分离

### 12. 表达式与约束语义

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
  - 由有界监测或历史聚合形成输入
  - 明确窗口、时间、质量和迟到策略
- 三值逻辑
  - True
  - False
  - Unknown
- 求值基础设施失败独立报告
- 具体机器文法服从机器契约详细设计

### 13. 工业对象模型

- Object Type Definition
- Object Instance
- Property
  - Parameter
  - Configuration
  - Measurement
  - Computed
- Part
  - 强拥有
  - 有限、单父、无环
- Relation
  - 不拥有端点
  - 独立身份
- State Domain
  - 多正交状态域
  - 定义初始状态不等于现场当前状态
- Command
  - Definition
  - Request
  - Authorization
  - Acceptance / Rejection
  - Execution
  - Result
  - Authoritative Completion
  - Idempotency
  - Retry
  - Concurrency
  - OutcomeUnknown
  - Recovery / Reconciliation
  - 二次确认、双人复核和控制权移交
- Event
  - Definition
  - Occurrence
  - Delivery
  - Subscription
  - 三类时间
  - 迟到、乱序、重复和回放
- Capability
  - Definition
  - Requirement
  - Implementation
  - Conformance
  - Runtime Availability
  - Runtime Readiness
- Object Constraint

### 14. 工业应用模型

- Industrial Application Definition / Instance
- Application Object Role
- Data Connection
  - Source / Target
  - Type / Unit
  - Time / Quality
  - Direction
  - Read / Write / Echo / Reconciliation
  - Late Data Policy
- Presentation Orchestration
  - Page
  - Component Instance
  - Navigation
  - Presentation Binding
  - Interaction
  - Authorization Requirement
- Behavior Orchestration
  - Trigger
  - Condition
  - Rule
  - Action
  - Action Plan
  - Bounded Retry / Wait / Loop
  - Sensitive Step Approval
- Monitoring Definition
  - Alarm
  - Trend
  - History
  - Diagnostic
  - Alarm Flood Control
  - First-Out
  - Late Data Re-evaluation

### 15. 工程模型

- Project Identity
- Project Revision
- Object Instance
- Industrial Application Instance
- Page / Navigation
- Data Source / Data Connection
- Behavior / Monitoring Configuration
- Asset Reference
- Validation Summary
- Draft / Effective
- Offline / Online Same Semantics
- Import / Export / Migration

### 16. 资产与复用模型

- Built-in / User / Enterprise / Industry Asset
- Component
- Kit
- Template
- Sample Project
- AssetPackage
- Asset 不解释模型语义
- Template 实例化创建新身份
- Template 升级不静默修改用户工程

### 17. 发布与运行投影

- Release Baseline
- Release Candidate
- Runtime Projection
- Runtime Instance
- Runtime Facts
  - Current Value
  - Current State
  - Event Occurrence
  - Command Execution
  - Action Execution
  - Capability Availability
  - Member Readiness
  - Alarm / Diagnostic
  - Control Authority
- Runtime History
- Activation / Deactivation / Rollback

### 18. 约束、校验与诊断

- 校验覆盖
  - 结构和身份
  - 版本和引用
  - 类型和单位
  - 表达式
  - 对象结构和行为
  - 能力
  - 应用
  - 授权和审计要求
  - 资产
  - 发布和运行接纳
- 问题代码
  - TYPE
  - OBJ
  - CAP
  - APP
  - ENG
  - ASSET
  - PUB
  - RT
  - MIG
  - SEC
  - EXT
- 严重度
  - Blocker
  - Error
  - Warning
  - Info
- 校验模式
  - Draft Editing
  - Interactive Validation
  - Full Validation
  - Effective Baseline
  - Publish
  - RuntimePackage Build
  - Runtime Admission
  - Runtime Continuous Check

### 19. 版本、兼容与迁移

- 独立版本对象
- 方向相关兼容
- Compatible
- Conditionally Compatible
- Incompatible
- Unresolved
- 显式迁移
- 身份连续性
- 对象替换创建新身份

### 20. 跨模型引用与一致性

- 正式引用终点
- 反向引用影响
- 派生、缓存和索引
- 同一成员跨数据、页面、规则、监测和运行保持一致

### 21. 典型产品流程

- 空白工程创建应用
- 模板创建工程
- 自定义对象模型
- 自定义组件
- 数据接入到对象语义
- 页面操作到 Command
- 迟到数据与历史修正
- 模型升级

### 22. 外部标准和协议映射

- 映射原则
- OPC UA
- AAS
- IEC 61499
- Modbus
- MQTT
- CAN
- Traditional Tag
- ISA-18.2
  - 告警生命周期语义对应
  - 不构成合规或认证声明
- 外部 Method → Huayan Command

### 23. 术语表

- Model Definition
- Object Type Definition
- Object Instance
- Industrial Application Definition / Instance
- Property
- State Domain
- Command
- Event
- Part
- Relation
- Capability
- Availability
- Readiness
- Data Connection
- Action / Action Plan
- Monitoring Definition
- Project Revision
- Release Baseline
- Runtime Projection
- OutcomeUnknown
- Authorization Requirement

### 24. 核心不变量

- 唯一事实源
- 稳定身份
- 具体版本锁定
- 类型和值语义
- 表达式纯函数和三值逻辑
- 对象、状态、Command 和 Event 边界
- 能力符合、可用性和就绪性
- 应用连接、表现、行为和监测
- 工程、资产、发布和运行边界
- 授权、审计和现场控制权
- 版本、迁移和外部映射
- 不变量关联问题域

### 25. 文档关系与权威性

- 统一正文取代旧总体设计
- 统一正文取代旧落地总览
- 专题详细设计只细化，不改变
- 思维导图只摘要
- 质量属性需求管理规模预算
- 安全需求和威胁模型管理授权与审计上位要求
- 机器契约详细设计管理表达式机器文法和技术表示

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.11 | 2026-08-01 | 与《Huayan 模型体系设计》0.11 同步，覆盖总体设计、详细设计、授权审计、表达式边界、质量规模和 ISA-18.2 映射 | 架构负责人 | 评审中 |
| 1.3 | 2026-07-31 | 旧总体设计六分支摘要 | 架构负责人 | 项目负责人 |
