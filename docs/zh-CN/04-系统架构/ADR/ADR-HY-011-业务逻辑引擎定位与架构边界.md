---
doc_id: ADR-HY-011
title: 业务逻辑引擎定位与架构边界
locale: zh-CN
document_type: architecture-decision-record
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: architecture-owner
reviewers:
  - product-owner
  - requirements-owner
  - software-design-owner
  - ux-owner
  - security-compliance-owner
  - qa-owner
approver: project-owner
approved_on: 2026-08-03
effective_on: 2026-08-03
last_reviewed: 2026-08-03
review_due: null
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#1214"
  - "#1209"
  - "#1210"
  - "#1148"
generated_from: null
---

# ADR-HY-011：业务逻辑引擎定位与架构边界

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| ADR-HY-011 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

裁决业务逻辑引擎在 Huayan 中的产品与架构地位、Designer 与 Runtime 的职责、与现有平台能力及外部控制系统的边界，防止该能力退化为页面脚本、协议地址流程或新的孤立低代码平台。

## 适用范围

适用于 Huayan 产品定义、系统架构、软件设计、体验设计、Runtime 实现和安全合规。本文不定义 ProjectDocument 具体字段、服务拓扑、部署单元或性能数值。

## 目标读者

产品、架构、需求、软件设计、体验设计、安全合规、测试和项目管理角色。

## 背景

Huayan 已围绕工程构建、页面、数据、Binding、Action、告警、趋势、历史和 Runtime 建立基础能力。实际工业应用还需要承载多设备顺序启停、系统模式、条件判断、状态等待、超时重试、人工确认、告警视频联动、故障处置以及完整执行轨迹。

若此类逻辑继续分散在 QML、按钮事件、项目脚本、协议适配器或项目私有后台代码中，将造成业务语义不可复用、运行过程不可解释、变更不可验证和现场问题不可追踪。

## 决策

Huayan 建设“业务逻辑引擎”作为面向工业应用系统级业务的核心目标能力，提供业务逻辑设计、校验、仿真、发布、受控执行、运行监视、故障诊断和审计。

“业务逻辑引擎”是产品与架构能力名称，不预先表示独立微服务、独立进程、单一代码模块或固定部署单元。

## 与模型体系的关系

业务逻辑引擎遵循已经生效的《Huayan 模型体系设计》和 ADR-HY-009，不在本 ADR 中重新定义工业对象、对象属性、状态、命令、事件、能力定义或能力符合性。

业务逻辑默认以工程中的工业对象、对象行为、状态、事件、能力要求和已批准平台能力表达业务语义；Tag、协议地址和原始变量只用于 Binding、适配配置和受控高级诊断，不得成为跨项目业务逻辑和模板复用的主要依据。

本文所称“业务逻辑定义”不是新的模型类型，而是工业应用模型中 Trigger、Condition、Rule、Action、Action Plan 及必要对象角色、工程绑定和监测引用的聚合称谓。可复用结构属于 Industrial Application Definition 或版本化模板/资产；工程对象分配、绑定和工程特定配置属于 Industrial Application Instance。

## 产品语义

业务逻辑引擎描述：

- 业务由什么事件或用户操作触发；
- 在什么条件下允许执行；
- 涉及哪些工程对象和平台能力；
- 各步骤按照什么顺序或并行关系执行；
- 执行过程中等待什么状态、事件或外部结果；
- 超时、失败和异常时如何处置；
- 哪些步骤需要人工确认；
- 执行结果如何呈现、诊断和审计。

## 责任边界

### Designer

Designer 在现有业务逻辑工作区中负责：

- 创建和编辑业务逻辑定义；
- 选择业务逻辑模板；
- 选择和绑定参与业务的工程对象；
- 配置触发、条件、步骤、等待、超时、重试、人工确认和失败策略；
- 执行静态校验和离线仿真；
- 定位设计问题并准备发布。

Designer 不直接执行现场业务，不直接连接现场协议，也不把 QML 控件事件作为生产业务规则。

### Runtime 前端

Runtime 前端负责：

- 展示业务操作入口；
- 提交受控业务请求；
- 展示当前步骤、等待条件、阻止原因、失败原因和最终结果；
- 提供获授权的确认、终止、重试和转人工入口。

Runtime 前端不保存或解释生产业务规则，不直接调用协议客户端。

### Runtime 后台

业务逻辑引擎的运行责任属于 Runtime Engine 领域边界。Runtime 后台负责：

- 从已接纳 RuntimePackage 的 RuntimeSnapshot 中装载业务逻辑运行投影；
- 创建和管理业务逻辑运行实例；
- 校验身份、权限、版本和运行条件；
- 推进步骤、分支、并行、等待、延时、超时和有限重试；
- 调用 Action、Binding、Event、Monitor、Adapter 和外部服务；
- 处理终止、失败、受控补偿和恢复；
- 形成执行轨迹、诊断和审计关联。

第一阶段不增加独立 LogicService 或新的部署单元。未来若出现独立伸缩、隔离、故障域、数据所有权或部署价值，必须另行经过 ADR。

## 与现有平台能力的关系

| 能力 | 在业务逻辑引擎中的职责 |
|---|---|
| ProjectDocument | 承载 Industrial Application Instance 及其中业务逻辑聚合的工程投影和引用关系；不建立独立业务逻辑工程根，具体字段由机器契约决定。 |
| 模型体系 | 提供工业对象、对象行为、状态、事件、能力要求和能力符合性等已批准语义。 |
| Binding | 连接工程对象属性与底层运行数据，传播类型、时间和质量。 |
| Event | 提供触发、状态变化和外部事件输入。 |
| Rule | 提供条件判断和局部决策，不单独拥有完整业务执行过程。 |
| Action | 发起和协调业务影响；Invoke Command Action 形成 Command Request 并跟踪 Command Execution/Result，Controlled Property Write 使用独立写入生命周期。 |
| Runtime Engine | 拥有业务逻辑运行实例、生命周期、状态推进和因果顺序。 |
| Monitor | 提供告警、健康、运行状态和诊断投影。 |
| Adapter | 负责协议会话、地址映射、外部质量和命令适配。 |
| History/Audit | 保存长期运行记录与责任证据。 |

业务逻辑引擎组合这些能力形成完整业务闭环，不建立第二套平行的动作、告警、协议、历史或审计体系。

## Action、Command 与 Adapter 边界

业务逻辑节点首先提交 Action Request。Invoke Command 类型 Action 必须形成对象 Command Request，并跟踪 Command Execution 和 Command Result 后，按 Action 自身完成条件形成 Action Result；受控属性写入必须使用 Requested、Rejected、Accepted、Applied、Failed、OutcomeUnknown 等独立写入语义。

Adapter 只负责把已经解析的 Command 或受控写入映射到外部控制系统，保留时间、质量、来源和错误；不得把通用 Action 直接解释为设备命令。Action Accepted、Command Accepted、外部接收、写入 Applied、Command Succeeded 和 Action Succeeded 是不同事实。

## 发布与运行投影边界

生产 Runtime 只消费已接纳 RuntimePackage。业务逻辑运行计划是从 Industrial Application Instance 经 Release Baseline 派生到 RuntimeSnapshot，并封装进 RuntimePackage 的只读投影；不得形成独立业务逻辑发布包或旁路工程事实源。ProjectDocument 和工程修订只作为发布来源与追踪依据，不是生产 Runtime 的直接可变装载输入。

## 外部控制与安全边界

Huayan 负责系统级业务组织，包括多设备协同、系统模式、业务条件、人工参与、联动、运行解释和审计。

PLC、DCS、SIS 和设备控制器继续负责：

- 硬实时和确定性控制；
- 急停、安全联锁与独立保护；
- 闭环和运动控制；
- 设备内部时序与保护；
- 最终动作许可；
- 功能安全责任。

Huayan 可以发起业务请求，但外部控制器必须保留最终许可和执行约束。UI 确认、Huayan 权限和业务条件均不得被解释为替代外部安全联锁。

## 第一阶段能力边界

第一阶段目标是形成最小可信业务闭环，支持：

- 手动触发和对象事件触发；
- 条件判断；
- Action 调用；
- 状态或事件等待；
- 顺序、条件分支和基本并行；
- 延时、超时、有限重试和取消；
- 人工确认；
- 成功和失败结束；
- 静态校验、Mock 仿真；
- 运行实例、执行轨迹和可解释失败；
- 发布版本关联。

第一阶段不包含：

- 完整行为树编辑器；
- 任意 JavaScript 或 Python 生产脚本；
- 内置通用代码编辑器；
- 分布式工作流集群；
- 通用在线热修改；
- PLC、控制器或功能安全程序编辑；
- 独立业务逻辑微服务；
- 复杂跨节点事务。

## 体验约束

- 业务逻辑引擎进入现有业务逻辑工作区，不新增第八个一级工作区。
- 不重新打开 G1～G7 已冻结的基础导航和产品流程。
- 普通用户看到业务含义、当前步骤和处置入口，不要求理解状态机、行为树、规则引擎或任务调度器等内部技术分类。
- Runtime 默认展示业务执行摘要和原因解释，不向普通操作人员暴露完整技术画布。

## AI 边界

AI 可以辅助生成业务逻辑草稿、解释执行轨迹、分析失败原因和推荐处置方案，但不得直接发布生产逻辑、修改运行实例、执行设备动作或绕过人工责任和权限边界。

## IEC 61499 边界

IEC 61499 不作为业务逻辑引擎的默认工程模型和执行机制。现有代码、旧路线和未来 4diac FORTE 采用条件由 ADR-HY-010 独立裁决，不得反向改变本 ADR 的系统级业务责任和模型驱动主线。

## 后果

- 产品、需求、架构、软件设计和体验文档以“业务逻辑引擎”为统一名称。
- 业务逻辑聚合进入 Industrial Application Definition / Instance 与统一工程事实链；其 Runtime 表示只作为 RuntimeSnapshot/RuntimePackage 投影，本 ADR 不决定字段、Schema 组织或持久化结构。
- Runtime Engine 承担领域责任，但本 ADR 不批准新的服务、进程、数据库、IPC 或线程模型。
- 既有 Rule、Event、Action、Binding、Monitor、Adapter 和 History/Audit 能力必须复用或受控扩展，不建立平行体系。
- 目标能力不得在缺少实现、测试和发布证据时表述为当前已交付。

## 约束与限制

本文不定义模型体系基础语义、ProjectDocument 具体字段、业务节点机器枚举、类和接口、持久化数据库、消息系统、线程调度、部署拓扑或版本性能数值。这些内容分别由已批准模型体系、机器契约、软件详细设计和版本基线承担。

## 相关文档与追踪

- [Huayan 模型体系设计](../Huayan模型体系设计.md)
- [ADR-HY-009：模型体系总体设计基线](ADR-HY-009-模型体系总体设计基线.md)
- [产品能力地图](../../02-产品定义/产品能力地图.md)
- [产品边界与非目标](../../02-产品定义/产品边界与非目标.md)
- [业务架构总览](../../02-产品定义/业务架构总览.md)
- [模型驱动核心架构](../模型驱动核心架构.md)
- [Designer 架构](../Designer架构.md)
- [Runtime 架构](../Runtime架构.md)
- [ProjectDocument 持久化契约](ADR-HY-008-ProjectDocument持久化契约.md)
- [IEC 61499 控制扩展边界与 4diac FORTE 采用策略](ADR-HY-010-IEC61499控制扩展边界与4diacFORTE采用策略.md)
- GitHub Issue #1148

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-08-03 | 明确业务逻辑在工业应用模型中的归属及 Action/Command/RuntimePackage 边界 | 架构负责人 | 项目负责人 |
| 1.0 | 2026-07-30 | 根据已确认业务逻辑引擎讨论稿建立产品与架构边界，并对齐模型体系 V1.1 | 架构负责人 | 项目负责人（已通过） |
