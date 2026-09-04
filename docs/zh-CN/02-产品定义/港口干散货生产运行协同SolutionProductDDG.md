---
doc_id: HY-PROD-SOL-PORT-001
title: 港口干散货生产运行协同 Solution Product DDG
locale: zh-CN
document_type: solution-product-ddg
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: target
document_revision: "0.1"
product_baseline: V1.1.0.0
owner: product-owner
reviewers:
  - architecture-owner
  - ux-owner
  - qa-owner
  - release-owner
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-09-04
review_due: 2027-03-04
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#2543"
  - "#2442"
  - "#2538"
  - "#2539"
  - "#2540"
  - "#2485"
generated_from: null
---

# 港口干散货生产运行协同 Solution Product DDG

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-PROD-SOL-PORT-001 | 0.1 | 评审中 | V1.1.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | — | 2026-09-04 |
<!-- DOC-CONTROL:END -->

## 目的

形成 `DryBulkPortOperationsTemplate` 的完整产品详细设计，覆盖卸船 / 翻车、堆场、动态流程、装船装车、多货种质量、设备检修、环保能源、生产运行中心与多码头协同，使其可作为 Huayan 第三商业样板（A3）进入架构映射与样板实施。

本文是 `#2543`《港口干散货生产运行协同产品详细设计》的正式落库载体，Authority 上溯 `#2442`（港口专业研究）、`#2538`、`#2539`、`#2540` 与 `#2413` / `#2457`–`#2532`。

**Huayan 默认 augmentation-first，不替代成熟 TOS / ECS 与设备安全控制。**

## 适用范围

- 覆盖 A3 样板的目标用户与岗位、12 类场景与流程拓扑、Designer 配置、Runtime 工作流、版本边界、专业系统边界、Asset manifest、专业事实权威、端到端验收剧本与非目标。
- 适用基线：V1.1（`V1.1.0.0`）MVP，并声明 V1.2 / V1.3 演进方向。
- 不覆盖：TOS 计划核心、ECS 设备控制、专业堆场 / 路径优化算法、库存账管理。

## 目标读者

- 产品与行业方案人员：据此理解 A3 样板的交付形态与边界。
- 架构与开发负责人：据此做架构映射与实施规划。
- 质量与发布负责人：据此执行 A3 端到端验收。

## 1. 目标用户、岗位、班制与生产运行中心责任

| 角色 | 岗位 / 席位 | 主要责任 |
|---|---|---|
| 中控调度员 | 生产调度席位 | 全流程生产运行组织与作业指令协同 |
| 作业线负责人 | 作业线责任岗位 | 作业线运行、流程切换与扰动处置 |
| 堆场 / 数字堆场值班 | 堆场责任岗位 | 垛位与堆取协同、防混料约束 |
| 质量 / 计量负责人 | 质量责任岗位 | 货种质量、批次与计量结果协同 |
| 设备检修负责人 | 检修责任岗位 | 检修窗口与生产计划冲突协调 |
| 值班领导 | 值班责任岗位 | 重大事件责任与升级 |

**班制**：港口采用班次制作业，交接与责任切换复用 `DutyAndHandoverKit`。

**生产运行中心责任**：负责**生产运行协同、调度事实与处置闭环**，不承担 TOS 计划、ECS 控制与设备安全控制责任。

## 2. 12 类场景与流程拓扑

| # | 场景 | 主要对象与拓扑 | 关键运行事实 |
|---|---|---|---|
| 1 | 船舶 / 火车到港计划与卸船 / 翻车组织 | 船 / 车 → 泊位 → 作业线 | 到港计划、作业组织 |
| 2 | 卸船机 / 翻车机作业 | 卸船机 / 翻车机 → 作业 | 作业进度、停机 |
| 3 | 堆场堆取计划与数字堆场 | 堆场 → 垛位 → 货种 | 垛位占用、堆取任务 |
| 4 | 皮带输送路径与流程切换 | 皮带线 → 转接塔 → 流程 | 流程状态、切换 |
| 5 | 堆取料机 / 装船机 / 装车楼协同 | 堆取料机 / 装船机 / 装车楼 | 协同作业与冲突 |
| 6 | 装船 / 装车作业 | 船 / 车 → 仓 → 计量 | 装载量与计量结果 |
| 7 | 多货种、防混料与质量 / 批次约束 | 货种 → 批次 → 垛位 | 质量结果、约束 |
| 8 | 设备健康、检修窗口与生产计划冲突 | 设备 → 检修窗口 → 作业线 | 诊断结果、冲突 |
| 9 | 环保抑尘 / 能耗 / 安全协同 | 抑尘 / 能耗设施 | 环保与能耗结果 |
| 10 | 港区生产运行中心与 TOS/ECS/设备控制协同 | 港区运行域 | 综合调度与协同 |
| 11 | 生产扰动与 Operational Case | 受影响作业线 | 扰动处置闭环 |
| 12 | 多作业线 / 多码头中心级运行协同 | 多码头运行域 | 中心级协同 |

**流程拓扑**：`FlowPath` 是港口的核心拓扑表达，其成员关系可动态变化（G-D1）；流程切换作为正式运行事实进入调度与 Case 链。

## 3. Designer 配置

| 配置项 | 内容 |
|---|---|
| 项目创建 | 基于 `DryBulkPortOperationsTemplate` 创建样板工程 |
| 模型 | 泊位、船舶 / 车辆、卸船机 / 翻车机、堆场与垛位、皮带线与转接塔、堆取料机 / 装船机 / 装车楼、货种与批次、设备与部位 |
| 页面 | Role-aware Operations Workspace + `CurrentDutyBar` / `DispatchQueue` / `CaseQueue` / `HandoverWorkspace` / `OperationsLogTimeline` / `ShiftLedgerView` / DynamicAreaRoute-Resource Board / Plan-vs-Actual View |
| 规则 | 运行模式规则、流程切换规则、防混料约束、交接强制项、升级时限、检修窗口冲突规则 |
| Case | `ProductionDisruptionCase`、`DowntimeCase`、`QualityDeviationCase`、`HealthRiskCase`、`EnvironmentalAnomalyCase`、`LogisticsDelayCase` |
| Adapter | TOS/ECS、PLC/DCS、QMS/LIMS、Digital stockyard / 计量 |
| 校验 | 发布前完成依赖解析；Dispatch 映射不得越 G-D2 边界；SourceReference 权威不得缺失；行业 Asset 不得改变 Core 语义 |

## 4. Runtime 工作流

| 工作流 | 行为 |
|---|---|
| 生产总览 | 港区与作业线运行域状态呈现（只引用下层事实，不拥有） |
| 动态流程 | 流程路径与成员关系动态变化，切换作为正式运行事实 |
| 堆场上下文 | 垛位与货种上下文支持动态成员关系（G-D1） |
| Dispatch | 作业指令定义 → 签发 → 接受 / 拒绝 → 执行 → 反馈 → 确认；过期指令不可执行 |
| Case | 生产扰动与停机进入 Case 链；缓解 ≠ 关闭，验证留痕 |
| 质量 | 质量与批次结果作为外部权威事实进入 `QualityDeviationCase` |
| 检修 | 检修窗口与生产计划冲突进入调度协调 |
| 计划实绩 | TOS 计划与现场实绩的偏差进入 Plan-vs-Actual 视图，实绩回传保留来源 |

## 5. 版本边界

| 版本 | 边界 |
|---|---|
| V1.1（MVP） | 运行协同 MVP：岗位 / 席位 / 交接 / 调度 / 日志台账 / Operational Case 在多作业线场景落地 |
| V1.2 | 动态流程与受控执行协同；流程切换与执行许可正式进入产品语义 |
| V1.3 | TOS 协同与多码头演进；多码头中心级运行协同 |

**约束**：V1.2 / V1.3 的 Feature 实体已正式创建（见 `#2413`/`#2533` 与 `HY-PROD-INDMAP-001` §7.4），本文据实追踪其编号与承接技术特征，不再标注 `pending-entity`；不新增或改写任何 Feature 实体，Core Gap = 0。

### 5.1 V1.2 / V1.3 Feature 追踪（据 #2533 装配矩阵）

> A3 港口 样板依赖的 V1.2/V1.3 Feature 实体已由 `#2413`/`#2533` 正式创建，本文据实追踪（研究 #2442）。

**V1.2.0.0（运行模式与受控执行协同，19 个，#2490–#2508；A3 港口 依赖其全量）**

| # | Issue | Feature |
|---|---|---|
| 2490 | `#2490` | [FEATURE][P1][V1.2.1.0] 运行模式定义与适用范围 |
| 2491 | `#2491` | [FEATURE][P1][V1.2.1.0] 运行模式层级、组合与作用域一致性 |
| 2492 | `#2492` | [FEATURE][P1][V1.2.1.0] 模式进入退出资格与条件评估 |
| 2493 | `#2493` | [FEATURE][P1][V1.2.1.0] 运行模式切换请求与生命周期 |
| 2494 | `#2494` | [FEATURE][P1][V1.2.1.0] 当前模式事实、切换历史与模式版本 |
| 2495 | `#2495` | [FEATURE][P1][V1.2.2.0] 现场执行绑定定义 |
| 2496 | `#2496` | [FEATURE][P1][V1.2.2.0] 现场执行上下文快照 |
| 2497 | `#2497` | [FEATURE][P1][V1.2.2.0] 业务任务到对象能力与受控执行关联 |
| 2498 | `#2498` | [FEATURE][P1][V1.2.2.0] 现场执行进度、实际结果与差异追踪 |
| 2499 | `#2499` | [FEATURE][P1][V1.2.3.0] 受控执行许可契约定义 |
| 2500 | `#2500` | [FEATURE][P1][V1.2.3.0] 上层运行控制请求实例 |
| 2501 | `#2501` | [FEATURE][P1][V1.2.3.0] 现场许可、拒绝与权威来源 |
| 2502 | `#2502` | [FEATURE][P1][V1.2.3.0] 执行受理、执行状态与结果关联 |
| 2503 | `#2503` | [FEATURE][P1][V1.2.3.0] 超时取消、结果未知与非幂等重试保护 |
| 2504 | `#2504` | [FEATURE][P1][V1.2.4.0] 模式约束与运行协调上下文 |
| 2505 | `#2505` | [FEATURE][P1][V1.2.4.0] 资源冲突与模式约束事实关联 |
| 2506 | `#2506` | [FEATURE][P1][V1.2.4.0] 降级运行模式与受控切换 |
| 2507 | `#2507` | [FEATURE][P1][V1.2.4.0] 人工接管与受控介入 |
| 2508 | `#2508` | [FEATURE][P1][V1.2.4.0] 恢复条件、恢复验证与模式时间线 |

**V1.3.0.0（多站点集中运行与专业系统协同，23 个，#2510–#2532；A3 港口 依赖其全量）**

| # | Issue | Feature |
|---|---|---|
| 2510 | `#2510` | [FEATURE][P1][V1.3.1.0] 运行域、站点与区域定义 |
| 2511 | `#2511` | [FEATURE][P1][V1.3.1.0] Runtime与站点成员关系及业务归属 |
| 2512 | `#2512` | [FEATURE][P1][V1.3.1.0] 中心与本地运行责任及角色边界 |
| 2513 | `#2513` | [FEATURE][P1][V1.3.1.0] 运行域状态、站点可用性与中心业务视图 |
| 2514 | `#2514` | [FEATURE][P1][V1.3.2.0] 跨站点协同任务定义与目标分解 |
| 2515 | `#2515` | [FEATURE][P1][V1.3.2.0] 中心协同指令下发与站点接受拒绝 |
| 2516 | `#2516` | [FEATURE][P1][V1.3.2.0] 跨站优先级、约束与协调关系 |
| 2517 | `#2517` | [FEATURE][P1][V1.3.2.0] 多站反馈聚合、部分完成与中心时间线 |
| 2518 | `#2518` | [FEATURE][P1][V1.3.3.0] 中心连接状态与本地自治策略 |
| 2519 | `#2519` | [FEATURE][P1][V1.3.3.0] 中心命令有效性、冻结与过期 |
| 2520 | `#2520` | [FEATURE][P1][V1.3.3.0] 本地运行事实缓冲与同步队列 |
| 2521 | `#2521` | [FEATURE][P1][V1.3.3.0] 重连同步、差异检测与事实对账 |
| 2522 | `#2522` | [FEATURE][P1][V1.3.3.0] 冲突处置、恢复确认与恢复时间线 |
| 2523 | `#2523` | [FEATURE][P1][V1.3.4.0] Professional Context Envelope 与 Capability 描述 |
| 2524 | `#2524` | [FEATURE][P1][V1.3.4.0] Professional Task Request 与接受拒绝契约 |
| 2525 | `#2525` | [FEATURE][P1][V1.3.4.0] Professional Result、Recommendation 与 Diagnosis 契约 |
| 2526 | `#2526` | [FEATURE][P1][V1.3.4.0] 专业协同关联、来源版本与质量语义 |
| 2527 | `#2527` | [FEATURE][P1][V1.3.4.0] Adapter/Plugin Binding 与 vendor-neutral Mapping |
| 2528 | `#2528` | [FEATURE][P1][V1.3.5.0] 外部生产计划引用与版本事实 |
| 2529 | `#2529` | [FEATURE][P1][V1.3.5.0] 计划项到调度与业务任务的受控分解 |
| 2530 | `#2530` | [FEATURE][P1][V1.3.5.0] 计划变更、取消与现场执行影响对账 |
| 2531 | `#2531` | [FEATURE][P1][V1.3.5.0] 实际完成、偏差与原因归因 |
| 2532 | `#2532` | [FEATURE][P1][V1.3.5.0] 上游实绩回传、闭环状态与时间线 |

**装配结论**：V1.2 运行模式/受控执行（#2490–#2508）与 V1.3 多站点/专业系统协同（#2510–#2532）共同服务于 A3 港口 样板的 V1.2/V1.3 演进；与 V1.1 18 Feature（#2457–#2474）合计 60。Core Gap = 0，行业差异归入 Asset/Adapter。

## 6. 专业系统边界

| 专业系统 | 职责（外部） | Huayan 侧契约 |
|---|---|---|
| TOS | 生产计划与作业计划核心 | 只做计划到现场执行的桥接与实绩回传 |
| ECS / PLC | 设备控制、联锁与设备安全 | 只引用设备执行结果与状态 |
| 数字堆场 / 计量 | 垛位视图、计量与库存 | 只消费垛位与计量事实，不管理库存账 |
| QMS / LIMS | 质量检验与判定 | 结果进入 `QualityDeviationCase` |
| PHM / EAM | 设备健康与检修管理 | 诊断结果进入 `HealthRiskCase` |
| GIS / 定位 | 空间与位置 | 只消费位置与区域事实 |

**硬边界**（`#2442`）：Huayan **不替代 TOS 计划核心、ECS 设备控制、专业堆场 / 路径优化算法**，不管理库存账。

## 7. Asset manifest 与页面组合

| 资产 | 版本要求 |
|---|---|
| `OperationsCenterKit` | 必需 |
| `DutyAndHandoverKit` | 必需 |
| `DispatchOperationsKit` | 必需 |
| `OperationalCaseKit` | 必需 |
| `OperationsLogLedgerKit` | 必需 |
| `ProfessionalFactCollaborationKit` | 必需（V1.1 最小能力） |
| `ContinuousChainKit` | 推荐（皮带输送流程与连续链） |
| `PlanExecutionBridgeKit` | 推荐（TOS 计划 ↔ 现场执行桥接） |
| `DynamicOperatingContextKit` | 推荐（动态流程与堆场成员关系） |
| `DryBulkPortOperationsTemplate` | 行业模板，含港口岗位、FlowPath/Material/Equipment 上下文、Dispatch 定义与 Case 模板 |

**页面组合**：Role-aware Operations Workspace 为基座，装配当班、调度、处置、交接、日志、台账、动态区域资源看板与计划实绩偏差视图；行业页面组合差异由 Asset 定义。

## 8. 专业事实 Authority

| 专业事实 | 权威来源 | 七要素 |
|---|---|---|
| 作业计划与作业指令 | TOS | `source` / `authority` / `version` / `time` / `quality` / `context` / `evidence` |
| 设备执行结果 | ECS / PLC | 同上 |
| 质量检验与批次判定 | QMS / LIMS | 同上 |
| 垛位与计量结果 | 数字堆场 / 计量系统 | 同上 |
| 设备健康诊断 | PHM / EAM | 同上 |
| 环保与能耗结果 | 环保监测 / EMS | 同上 |

**规则**：所有专业事实作为 `ExternalAuthoritativeFactReference` 引用，保留七要素，**不改写为 Huayan 自有事实**；过期结果不得作为有效执行依据。

## 9. A3 端到端验收剧本

| 步骤 | 场景 | 验收点 |
|---|---|---|
| 1 | 岗位与交接 | 中控调度席位当班绑定；交接包自动聚合未结事项 |
| 2 | 流程切换 | 皮带输送流程切换作为正式运行事实进入调度与日志 |
| 3 | 生产扰动 | 扰动生成 `ProductionDisruptionCase`，责任路由与升级生效 |
| 4 | 作业协同 | 作业指令完成签发 → 接受 → 执行 → 反馈 → 确认；过期指令不可执行 |
| 5 | 质量与防混料 | 质量结果触发 `QualityDeviationCase`，防混料约束在堆取指令中被校验 |
| 6 | 计划实绩 | TOS 计划与现场实绩偏差可呈现，实绩回传保留来源 |
| 7 | 日志与台账 | 运行事实自动投影，人工补充不可无痕覆盖，台账可溯源 |
| 8 | 装配判据 | 全流程**通过资产装配完成**，未克隆通用 Kit 代码，未为港口新增 Core 专用字段 |

**失败判据**：若 A3 需要改 Core 专门字段才能完成，或专业事实必须被复制进 Huayan 才能工作，按 `#2485` 判定为**产品设计或实现失败**，而非"行业特殊情况"。

## 10. Non-scope

**非目标**（`#2442` 明确）：

- 不替代 TOS 计划核心；
- 不替代 ECS 设备控制与设备安全控制；
- 不做专业堆场 / 路径优化算法；
- 不管理库存账与垛位核心优化；
- 不承担法定口岸监管与检验检疫职责；
- 不建立"港口版"平行产品版本（`#2413` 护栏）。

**证据基线**：交通运输部推动干散货"翻、堆、取、装、卸"全流程自动化、数字堆场和生产作业一体化管控平台；2026 新标准继续覆盖港口散杂货集疏港电子计划等数字化业务（`#2442`）。

## 约束与限制

- 本文不修改 V1.0 及更早的已冻结 Authority。
- 本文不创建或修改产品版本、功能需求或 Feature 实体。
- 本文不定义专业算法、协议实现与供应商字段。
- 本文不承诺交付时间、行业优先级或商业结果。
- Huayan 仍是**模型驱动工业应用平台**，不因本样板降格为 SCADA/HMI。

## 相关文档与追踪

- `#2543`：港口干散货生产运行协同产品详细设计（本文主 Authority）。
- `#2442`：Track A-3 港口干散货全场景高级工程师级深度分析。
- `#2538` / `#2539` / `#2540`：技术映射、Asset 产品化、Adapter 契约。
- `#2485`：V1.1 产品验收矩阵与行业样板资产基线（A3 验收映射）。
- [目标行业场景与 Huayan 产品能力映射](目标行业场景与Huayan产品能力映射.md)（`HY-PROD-INDMAP-001`）第 3.3 节。
- [Huayan 行业 Asset 产品基线](Huayan行业Asset产品基线.md)（`HY-PROD-ASSET-002`）。
- [Huayan Professional Adapter/Plugin 产品约束](HuayanProfessionalAdapterPlugin产品约束.md)（`HY-PROD-ADAPTER-001`）。
- [V1.1 产品验收与行业样板基线](../10-测试验收/V1.1产品验收与行业样板基线.md)（`HY-VV-ACC-001`）。

## 修订记录

| 版本 | 日期 | 修订内容 | 修订人 |
|---|---|---|---|
| 0.1 | 2026-09-04 | 首次落库：目标用户与班制、12 类场景与 FlowPath 流程拓扑、Designer 配置、Runtime 八类工作流、V1.1/V1.2/V1.3 版本边界、六类专业系统边界、Asset manifest 与页面组合、专业事实权威表、A3 端到端验收剧本 8 步、Non-scope。Authority 溯源 `#2543`、`#2442`、`#2538`、`#2539`、`#2540`、`#2485`。 | 产品负责人 |
