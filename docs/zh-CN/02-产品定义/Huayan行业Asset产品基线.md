---
doc_id: HY-PROD-ASSET-002
title: Huayan 行业 Asset 产品基线
locale: zh-CN
document_type: industry-asset-product-baseline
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
source_doc_id: HY-PROD-ASSET-001
source_commit: null
supersedes: []
trace_links:
  - "#2539"
  - "#2437"
  - "#2486"
  - "#2538"
  - "#2541"
  - "#2542"
  - "#2543"
generated_from: null
---

# Huayan 行业 Asset 产品基线

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-PROD-ASSET-002 | 0.1 | 评审中 | V1.1.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | — | 2026-09-04 |
<!-- DOC-CONTROL:END -->

## 目的

把 `#2538` 识别出的行业差异与跨行业复用点，正式转化为**可版本化的 Asset Backlog**，供 Designer / Runtime 与行业样板实施直接使用。

本文是 `#2539`《Huayan 跨行业与行业 Asset 产品化 Backlog》的正式落库载体，并承接 `#2437` 八大行业资产族与 `#2486` V1.1 最小行业资产集。

本文**不新增任何 Core 语义**，**不创建或修改产品版本实体**。

## 适用范围

- 覆盖 14 个跨行业参考资产候选（Kit）。
- 覆盖公共 UI / 组件资产、公共 Case 模板、3 套商业行业模板、5 套 Track-B 模板。
- 覆盖每个资产的强制定义项、依赖图、版本与兼容规则、Designer 安装配置流、Runtime 行为、行业扩展点、验收夹具与晋升级别。
- 覆盖 V1.1 / V1.2 / V1.3 交付批次与三商业样板、Track-B 模板的装配关系。
- 不覆盖：资产的具体实现代码、资产仓库的物理布局、任何 Kit / Template / AssetPackage 既有模型语义的修改。

## 目标读者

- 产品负责人与行业资产作者：据此冻结与维护资产清单。
- 架构与开发负责人：据此理解资产依赖、装配要求与版本兼容规则。
- 体验设计负责人：据此使用公共 UI / 组件资产，避免行业页面各自发明。
- 质量与发布负责人：据此验收资产复用与样板可复制交付。

## 1. 与 V1.1 最小资产集的关系

[V1.1 行业资产与可复制交付基线](V1.1行业资产与可复制交付基线.md)（`HY-PROD-ASSET-001`）冻结了 V1.1 首批 **6 个通用 Kit**（6/6）。本文在其之上扩展到 **14 个跨行业参考资产候选**，两者的关系为：

| 关系 | 说明 |
|---|---|
| 包含 | `HY-PROD-ASSET-001` 的 6 个 Kit 是本文 14 个候选的**子集**，并且是 V1.1 必须交付的部分 |
| 扩展 | 本文新增 8 个候选，服务于 Track B 与 Expansion 场景，不在 V1.1 强制交付范围 |
| 不覆盖 | 本文不修改 `HY-PROD-ASSET-001` 已冻结的语义；两者冲突时，V1.1 范围内以 `HY-PROD-ASSET-001` 为准 |
| 不晋升 | 跨行业参考资产候选**仍不等于 Core**；晋升需满足第 6 节晋升规则 |

## 2. 跨行业参考资产候选（14 Kit）

| # | Kit | 覆盖范围 | 依赖主轴位置 | V1.1 冻结 |
|---|---|---|---|---|
| 1 | `OperationsCenterKit` | 运行中心通用能力基座（运行工作台组合，不重新拥有下层事实） | 顶层 | 是 |
| 2 | `DutyAndHandoverKit` | 岗位席位、当班绑定、责任接替、班次快照与交接包 | 中层 | 是 |
| 3 | `DispatchOperationsKit` | 调度指令定义与实例、生命周期、执行映射与反馈 | 中层 | 是 |
| 4 | `OperationalCaseKit` | Case 核心、生命周期、ResponsePlan、关系、验证与模板 | 中上层 | 是 |
| 5 | `OperationsLogLedgerKit` | 自动日志投影、人工记录与签认、班次台账与溯源 | 中层 | 是 |
| 6 | `ProfessionalFactCollaborationKit` | G-D3 `SourceReference` / `ExternalResult` / authority / freshness 展示与外部请求 / 结果关联的 V1.1 最小能力 | 底层 | 是 |
| 7 | `ContinuousChainKit` | 连续链式生产工艺与长距离输送链运行 | 中层 | 否 |
| 8 | `FluidNetworkKit` | 管网 / 厂站网与流体网络运行 | 中层 | 否 |
| 9 | `MobileOperationsKit` | 移动资源、动态区域与时空任务调度 | 中层 | 否 |
| 10 | `UtilitiesOperationsKit` | 多能流公辅供给与需求协同 | 中层 | 否 |
| 11 | `DiscreteOperationsCoordinationKit` | 离散工位 / 产线 / 线边物流协同 | 中层 | 否 |
| 12 | `MultiSiteOperationsKit` | 多站点 / 多码头 / 多基地中心级运行 | 上层 | 否 |
| 13 | `PlanExecutionBridgeKit` | 计划系统与现场执行之间的桥接与实绩回传 | 中层 | 否 |
| 14 | `DynamicOperatingContextKit` | G-D1 动态运行上下文：运行域 / 区域 / 路径 / 资源成员关系的动态变化 | 底层 | 否 |

**命名一致性**：`#2485` Gate F 中出现的 `ProfessionalSystemCollaborationKit` 与第 6 项指同一资产，按 `#2486` Asset Freeze 统一采用 `ProfessionalFactCollaborationKit`。

**第 6 项范围边界**：V1.1 只提供引用专业事实、请求与结果所需的最小能力；多 Runtime 中心级协同留待 V1.3。

**第 14 项说明**：`DynamicOperatingContextKit` 承载 G-D1 动态运行上下文能力。V1.1 中 G-D1 已作为全 Feature 的强制约束落地（见 `HY-PROD-DESIGN-001`），本 Kit 将其沉淀为可复用资产，不改变 G-D1 语义。


### 2.1 各资产强制定义（10 项完整实例化）

按 #2539 要求的 10 项定义维度，对 14 个跨行业参考资产候选逐一实例化。凡需跨文档溯源的维度以权威交叉引用标注（Designer/Runtime 共享语义见 HY-PROD-DESIGN-001；验收见 HY-VV-ACC-001）。

| # | Kit | ① purpose | ② objects/relations/rules/pages/workflows | ③ required Core Features | ④ dependencies | ⑤ Designer install/config | ⑥ Runtime behavior | ⑦ version/compatibility | ⑧ industry extension | ⑨ acceptance fixtures | ⑩ promotion |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | `OperationsCenterKit` | 运行中心通用能力基座（运行工作台组合，不重新拥有下层事实） | 运行工作台、席位、运行域聚合视图、Role-aware Operations Workspace | DutyAndHandover/Dispatch/Case/Log 全 Feature（#2457–#2474） | 无（顶层基座） | 基于模板创建样板工程，装配当班/调度/处置/交接/日志视图 | 组合各 Kit 的运行时事实呈现；不拥有下层事实 | V1.1.0.0；兼容 V1.2/V1.3 Runtime | 行业页面组合、Case 模板、模式集合由行业 Template 扩展 | A1/A2/A3 端到端验收剧本步骤 8（装配判据）通过资产装配完成 | candidate → validated（V1.1 三商业样板验证后） |
| 2 | `DutyAndHandoverKit` | 岗位席位、当班绑定、责任接替、班次快照与交接包 | Seat/CurrentDutyBar/ResponsibilityScope/ShiftLedger/Handover | 运行岗位与席位(#2457)、当班绑定(#2458)、责任接替(#2459)、班次快照(#2460)、交接包(#2461)、确认拒绝(#2462)、班次台账(#2469) | ProfessionalFactCollaborationKit（下层） | 岗位/席位定义、当班绑定、交接包配置 | 班次快照自动生成、交接包聚合未结事项、拒绝/延迟可追溯 | V1.1.0.0 | 行业班制/责任范围/模式集合字段 | A1 步骤1 当班绑定与交接聚合验收 | validated（V1.1 强制交付） |
| 3 | `DispatchOperationsKit` | 调度指令定义与实例、生命周期、执行映射与反馈 | DispatchDefinition/DispatchQueue/Detail/Timeline/ExecutionBinding | 调度指令模板(#2463)、接受拒绝撤销过期(#2464)、到任务映射(#2465)、执行反馈(#2466) | ProfessionalFactCollaborationKit、DutyAndHandoverKit | 调度指令字典、Dispatch 映射（不越 G-D2） | 指令签发→接受→执行→反馈→确认闭环；过期不执行 | V1.1.0.0；V1.2 受控执行扩展 | 行业 Dispatch 字典、专业执行映射 | A1 步骤3 调度闭环验收 | validated（V1.1 强制交付） |
| 4 | `OperationalCaseKit` | Case 核心、生命周期、ResponsePlan、关系、验证与模板 | CaseQueue/Workspace/Timeline/ResponsePlan | Case 创建(#2470)、分诊认领升级(#2471)、响应计划(#2472)、缓解验证关闭(#2473)、模板扩展(#2474) | DutyAndHandoverKit、ProfessionalFactCollaborationKit | Case 模板配置、升级时限、责任路由 | 创建→分诊→响应→缓解→验证→关闭复盘；缓解≠关闭 | V1.1.0.0 | 行业 Case 模板、风险分级、责任路由 | A1 步骤2/5 Case 分诊与验证验收 | validated（V1.1 强制交付） |
| 5 | `OperationsLogLedgerKit` | 自动日志投影、人工记录与签认、班次台账与溯源 | OperationsLogTimeline/ShiftLedgerView/ManualEntry | 自动日志投影(#2467)、人工记录签认(#2468)、班次台账溯源(#2469) | ProfessionalFactCollaborationKit | 日志/台账视图配置 | 事实自动投影；人工补充不可无痕覆盖；台账可溯源 | V1.1.0.0 | 行业日志字段、签认规则 | A1 步骤6/7 日志与台账验收 | validated（V1.1 强制交付） |
| 6 | `ProfessionalFactCollaborationKit` | G-D3 SourceReference/ExternalResult/authority/freshness 展示与外部请求/结果关联的 V1.1 最小能力 | SourceAuthorityBadge/FreshnessQualityIndicator/ProfessionalResultContextPanel | 日志投影(#2467)、Case 引用(#2470–#2473) | 无（底层） | 专业结果上下文面板配置；权威不得缺失 | 七要素保留、失败 fail-closed、结果不入 Huayan 事实链 | V1.1.0.0 | 行业权威来源、质量阈值 | A1 步骤5 七要素验收 | validated（V1.1 最小能力） |
| 7 | `ContinuousChainKit` | 连续链式生产工艺与长距离输送链运行 | 连续链工序/缓冲仓/输送路径拓扑 | 受控执行（V1.2 #2495–#2508）、调度(#2463–#2466) | DynamicOperatingContextKit、ProfessionalFactCollaborationKit | 连续链模型、缓冲仓、输送路径配置 | 工序级运行事实、流程切换、受控执行关联 | V1.2.0.0（候选，非 V1.1 强制） | 行业工序、物料、质量字段 | 砂石骨料长链快速复制验证 | candidate（Track B/Expansion） |
| 8 | `FluidNetworkKit` | 管网/厂站网与流体网络运行 | 管网/厂站/分区/DMA 拓扑 | 调度(#2463–#2466)、Case(#2470–#2473) | DynamicOperatingContextKit、ProfessionalFactCollaborationKit | 厂站网模型、分区、漏损配置 | 厂站网状态引用、联合调度事实 | V1.1+（Water 推荐） | 行业管网、水质、水文字段 | 水务厂站网一体化验证 | candidate（Water 推荐） |
| 9 | `MobileOperationsKit` | 移动资源、动态区域与时空任务调度 | 移动资源/动态区域/路径/时空任务 | 运行模式(V1.2 #2490–#2494)、调度(#2463–#2466) | DynamicOperatingContextKit | 移动资源绑定、动态区域、路径配置 | 动态成员关系（G-D1）、时空任务调度 | V1.2.0.0（候选） | 行业移动资源、区域字段 | 非煤矿山移动资源验证 | candidate（Track B） |
| 10 | `UtilitiesOperationsKit` | 多能流公辅供给与需求协同 | 多能流网络/供给需求耦合 | 调度(#2463–#2466)、Case(#2470–#2473) | DynamicOperatingContextKit | 能流网络、供给需求配置 | 多能流状态引用、供给需求协同 | V1.2.0.0（候选） | 行业能流、EMS 字段 | 工业综合公辅验证 | candidate（Track B） |
| 11 | `DiscreteOperationsCoordinationKit` | 离散工位/产线/线边物流协同 | 工位/产线/批次/序列/线边物流 | 调度(#2463–#2466)、Case(#2470–#2473) | DynamicOperatingContextKit | 工位/产线/批次配置 | 序列与物流协同事实 | V1.2.0.0（候选） | 行业工序、批次、序列字段 | 离散制造验证 | candidate（Track B） |
| 12 | `MultiSiteOperationsKit` | 多站点/多码头/多基地中心级运行 | 运行域/站点/区域聚合 | 多站点 Feature(V1.3 #2510–#2532) | DynamicOperatingContextKit、PlanExecutionBridgeKit | 多站点中心配置 | 中心与本地责任、跨站协同、本地自治 | V1.3.0.0（候选） | 行业多基地字段 | 多码头/多站点中心验证 | candidate（V1.3） |
| 13 | `PlanExecutionBridgeKit` | 计划系统与现场执行之间的桥接与实绩回传 | 计划项/执行实绩/偏差 | 计划分解(V1.3 #2528–#2532) | DynamicOperatingContextKit、DispatchOperationsKit | 计划源、实绩回传配置 | 计划→调度分解、实绩回传、偏差呈现 | V1.3.0.0（候选） | 行业计划系统字段 | TOS 计划↔现场执行桥接验证 | candidate（V1.3） |
| 14 | `DynamicOperatingContextKit` | G-D1 动态运行上下文：运行域/区域/路径/资源成员关系的动态变化 | 运行域/区域/路径/资源成员关系 | 运行模式(V1.2 #2490–#2494)、多站点(V1.3 #2510–#2513) | ProfessionalFactCollaborationKit（底层） | 动态上下文模型配置 | 成员关系动态变化，不反向依赖其他 Kit | V1.1 起作为全 Feature 强制约束；V1.2 沉淀为资产 | 行业上下文字段 | 动态作业面/区域成员关系验证 | validated（被全部 Kit 引用） |

**护栏一致性**：上表 14 个资产均不重新定义 Core 语义（护栏见 §6.3）；vendor-specific 映射不进入 Asset（归 Adapter/Plugin，见 HY-PROD-ADAPTER-001 §7）；跨行业 Reference Asset 仍不等于 Core。

## 3. 依赖主轴与依赖图

### 3.1 V1.1 依赖主轴（`HY-PROD-ASSET-001` 已冻结）

```text
ProfessionalFactCollaborationKit
→ DutyAndHandoverKit / DispatchOperationsKit / OperationsLogLedgerKit
→ OperationalCaseKit
→ OperationsCenterKit
→ industry Template / sample ApplicationPackage
```

含义：

- `ProfessionalFactCollaborationKit` 只提供 G-D3 最小能力；
- `DutyAndHandoverKit` 拥有岗位 / 席位 / Duty / 交接资产；
- `DispatchOperationsKit` 拥有 Dispatch Definition / 工作台 / UI 资产；
- `OperationsLogLedgerKit` 拥有 Projection 规则和日志 / 台账 UI；
- `OperationalCaseKit` 复用 Duty、Task/Resource/Dispatch、ProfessionalFact 引用；
- `OperationsCenterKit` 是运行工作台组合，**不重新拥有下层事实**。

### 3.2 扩展依赖（本文新增 8 项）

```text
DynamicOperatingContextKit （底层，被全部 Kit 引用）
ProfessionalFactCollaborationKit （底层）
→ ContinuousChainKit / FluidNetworkKit / MobileOperationsKit
 / UtilitiesOperationsKit / DiscreteOperationsCoordinationKit （中层，各自独立）
→ PlanExecutionBridgeKit （依赖上述中层的运行事实）
→ MultiSiteOperationsKit （上层，聚合多运行域）
→ OperationsCenterKit （顶层组合）
```

**依赖规则**：

1. 中层 Kit 之间**不横向依赖**，共享能力只能下沉到底层 Kit；
2. `OperationsCenterKit` 是组合层，不拥有下层事实；
3. 行业 Template 只依赖 Kit，不依赖其他 Template；
4. `DynamicOperatingContextKit` 被全部 Kit 引用，自身不反向依赖任何 Kit。

## 4. 公共资产

### 4.1 公共 UI / 组件资产

| 资产 | 说明 |
|---|---|
| Role-aware Operations Workspace | 按岗位 / 席位组织的运行工作区 |
| `CurrentDutyBar` / `SeatStatus` / `ResponsibilityScope` | 当班与责任范围呈现 |
| `DispatchQueue` / `DispatchDetail` / `DispatchTimeline` | 调度队列、详情与时间线 |
| `CaseQueue` / `CaseWorkspace` / `CaseTimeline` | 处置队列、工作区与时间线 |
| `HandoverWorkspace` / OperationsLog / ShiftLedger | 交接、运行日志与班次台账 |
| `OperatingModePanel` / `ModeTransitionTimeline` | 运行模式与模式切换时间线 |
| `ExecutionPermitPanel` / `ControlRequestTimeline` | 执行许可与控制请求时间线 |
| `SourceAuthorityBadge` / `FreshnessQualityIndicator` | 专业事实权威与新鲜度 / 质量指示 |
| Domain / Site BusinessAvailability View | 域 / 站点业务可用性视图 |
| DynamicAreaRoute / Resource Board | 动态区域、路径与资源看板 |
| Plan-vs-Actual / Deviation View | 计划与实绩偏差视图 |
| Professional Result Context Panel | 专业结果上下文面板 |

**identity 规则**：`SeatStatus` 与 `ResponsibilityScopeView` 是**展示层 alias**，归入 `CurrentDutyBar` / `DutyResponsibilityPanel` 组合，**不得替换** canonical identity。canonical identity 以 `HY-PROD-ASSET-001` 第 2.3 节 Pages/components 为准。

### 4.2 公共 Case 模板（10 类）

`HealthRiskCase`、`DowntimeCase`、`ProductionDisruptionCase`、`QualityDeviationCase`、`UtilityShortageCase`、`EnvironmentalAnomalyCase`、`LogisticsDelayCase`、`MajorOperationalEventCase`、`MaintenanceImpactCase`、`ReconciliationConflictCase`。

其中 `HealthRiskCase`、`DowntimeCase`、`ProductionDisruptionCase`、`QualityDeviationCase`、`UtilityAnomalyCase`、`MajorOperationalEventCase` 为 `#2474` 首批 Case 模板成员，同时服务于商业样板与通用验证。

**Case 模板边界**：模板只扩行业字段与流程，**不改 Core 基础语义**；风险分级、责任路由、升级时限由 Case Template 定义，不把行业法规硬编码进 Core。

## 5. 行业 Template

### 5.1 商业行业模板（3 套）

三套模板共同依赖 `OperationsCenterKit` + `DutyAndHandoverKit` + `DispatchOperationsKit` + `OperationalCaseKit` + `OperationsLogLedgerKit` + `ProfessionalFactCollaborationKit`。

| Template | 对应样板 | 行业资产 | 依赖的扩展 Kit | 显式边界 |
|---|---|---|---|---|
| `CoalMineOperationsTemplate` | A1 煤矿生产运行与调度 | 煤矿运行岗位、运行上下文、Dispatch 字典、Case 模板、交接与台账布局、安全 / 诊断 SourceReference 映射示例 | `DynamicOperatingContextKit` | **no safety monitoring/protection algorithm copied into template** |
| `WaterNetworkOperationsTemplate` | A2 水务厂站网运行 | 水务运行岗位、厂站网上下文、水务 Dispatch 定义、水质 Case 模板、结果映射、交接与日志布局 | `FluidNetworkKit`、`DynamicOperatingContextKit` | **hydraulic/water-quality calculations external** |
| `DryBulkPortOperationsTemplate` | A3 港口干散货生产运行 | 中控 / 作业线岗位、泊位 / 堆场 / 输送路径上下文、港口 Dispatch 定义、Case 模板、TOS/ECS SourceReference 映射 | `ContinuousChainKit`、`DynamicOperatingContextKit` | **TOS/ECS planning/control remains external** |

### 5.2 Track-B 模板（5 套）

| Template | 对应场景簇 | 依赖的扩展 Kit | 验证目的 |
|---|---|---|---|
| `NonCoalMineOperationsTemplate` | 非煤矿山 | `MobileOperationsKit`、`DynamicOperatingContextKit` | 移动资源与动态区域（异质原型） |
| `AggregateContinuousProductionTemplate` | 砂石骨料 | `ContinuousChainKit` | 连续生产资产快速复制 |
| `IntegratedUtilitiesOperationsTemplate` | 工业综合公辅 | `UtilitiesOperationsKit` | 多能流与供给需求协同 |
| `DiscreteOperationsCoordinationTemplate` | 离散制造 | `DiscreteOperationsCoordinationKit` | 离散序列与线边物流协同 |
| `OperationalCaseValidationTemplateSet` | Case 横向 | `OperationalCaseKit` | Case 跨行业横向产品验证 |

**Track-B 模板定位**：提供与 Track A **结构不同**的问题原型，防止用三个同质集控样板冒充跨行业验证。

## 6. 资产强制定义项与晋升规则

### 6.1 每项资产必须定义（10 项）

| # | 定义项 | 说明 |
|---|---|---|
| 1 | purpose | 资产目的与不做什么 |
| 2 | included objects / relations / rules / pages / workflows | 资产包含的内容 |
| 3 | required Core Features | 依赖的 Core Feature（含版本） |
| 4 | dependencies | 依赖的其他资产与版本范围 |
| 5 | Designer install / config flow | Designer 安装与配置流 |
| 6 | Runtime behavior | Runtime 行为，含失败与降级 |
| 7 | version / compatibility | 版本与兼容 Huayan 产品范围 |
| 8 | industry extension points | 行业扩展点 |
| 9 | acceptance fixtures | 验收夹具 |
| 10 | promotion level | `candidate` / `validated` / `stable` / `reference` |

### 6.2 晋升链（`HY-PROD-ASSET-001` 已冻结，本文沿用）

```text
Project Instance
→ Asset Candidate
→ Validated Industry Asset
→ Stable Industry Asset
→ Cross-industry Reference Asset Candidate
→ Product Owner Gate
→ Reference Asset
```

**晋升证据**：复用证据须包含在一个以上项目 / 场景中的复用；Core 晋升相互独立，需跨原型语义证据。

**跨行业参考资产晋升附加条件**：同一 Reference Asset 至少**跨 2 类问题原型**复用才允许晋升。

### 6.3 护栏

1. **Asset 不得重新定义 Core 语义**：扩展限于行业字段、流程、术语、页面组合、ResponsePlan 与验证清单。
2. **不把供应商协议放进 Asset**：协议与供应商字段属于 Adapter / Plugin。
3. **不把项目实例直接升 Stable Asset**：须按第 6.2 节完整链条晋升。
4. **跨行业 Reference Asset 仍不等于 Core**。
5. **Designer 与 Runtime 消费同一 Asset identity / version / dependency**：不得出现两套资产视图。
6. **样板工程必须能明确列出所依赖的 AssetPackage 版本**：禁止源码复制与项目脚本替代。

## 7. 交付批次

| 批次 | 交付内容 | 依据 |
|---|---|---|
| V1.1.0.0 | 6 个通用 Kit（14 项中的第 1–6 项）+ 公共 UI 资产 + 首批 Case 模板 + 3 套商业行业模板 | `#2486` V1.1 最小资产集 |
| V1.2.0.0 | 运行模式与受控执行相关资产扩展（含 `DynamicOperatingContextKit` 沉淀） | `#2413`（FR = 4） |
| V1.3.0.0 | 多站点集中运行与专业系统协同相关资产（含 `MultiSiteOperationsKit`、`PlanExecutionBridgeKit`） | `#2413`（FR = 5） |
| 按需 | 其余扩展 Kit 与 Track-B 模板 | `#2539` / `#2533` 装配矩阵 |

**约束**：本表是**交付批次**，不是版本实体定义；V1.2 / V1.3 的 Feature 与版本实体由 Owner 另行创建（见 `HY-PROD-INDMAP-001` 第 7.3 节）。

## 8. Asset identity / compatibility 规则

每个 AssetPackage 必须暴露：

- stable asset identity（稳定资产标识）；
- asset type（资产类型）；
- version（版本）；
- compatible Huayan product range（兼容 Huayan 产品范围）；
- dependency list / ranges（依赖清单与范围）；
- provided definitions / pages / rules / adapters（提供的定义 / 页面 / 规则 / 适配器）；
- deprecated / replaced-by metadata（废弃与替代元数据）。

**解析职责**：Designer 在发布前完成依赖解析；Runtime 只消费已解析 / 已发布的包图，**不在运行时动态发明依赖**。

**兼容性**：Asset 版本变更须保持 Designer 与 Runtime 的同源消费；Core 升级不得静默改变 Asset 已依赖的交互语义。

## 约束与限制

- 本文不新增 Core 语义，不修改 `HY-PROD-ASSET-001` 已冻结的 V1.1 最小资产集。
- 本文不创建或修改产品版本、功能需求或 Feature 实体。
- 本文不定义资产的实现代码与物理仓库布局。
- 14 项候选中的后 8 项不在 V1.1 强制交付范围，不构成 V1.1 交付承诺。
- 跨行业 Reference Asset 晋升不改变 Core 边界。
- 本文不恢复或引入 SCADA/HMI 定位。

## 相关文档与追踪

- `#2539`：Huayan 跨行业与行业 Asset 产品化 Backlog（本文主 Authority）。
- `#2437`：Panorama v3 八大行业资产族产品化定义。
- `#2486`：V1.1 最小行业资产集与可复制交付清单。
- `#2538`：目标行业逐场景技术特征→产品映射。
- `#2541` / `#2542` / `#2543`：煤 / 水 / 港 Solution Product DDG 的 Asset manifest 需求。
- [V1.1 行业资产与可复制交付基线](V1.1行业资产与可复制交付基线.md)（`HY-PROD-ASSET-001`）。
- [目标行业场景与 Huayan 产品能力映射](目标行业场景与Huayan产品能力映射.md)（`HY-PROD-INDMAP-001`）。
- [Huayan Professional Adapter/Plugin 产品约束](HuayanProfessionalAdapterPlugin产品约束.md)（`HY-PROD-ADAPTER-001`）。
- 架构侧资产契约：`docs/zh-CN/04-系统架构/ADR/ADR-HY-012-Kit契约与内置资产唯一表示.md`。

## 修订记录

| 版本 | 日期 | 修订内容 | 修订人 |
|---|---|---|---|
| 0.1 | 2026-09-04 | 首次落库：与 `HY-PROD-ASSET-001` 的关系、14 个跨行业参考资产候选、V1.1 依赖主轴与扩展依赖图、公共 UI/组件资产与 10 类公共 Case 模板、3 套商业模板与 5 套 Track-B 模板装配关系、资产强制定义 10 项、晋升链与护栏、V1.1/V1.2/V1.3 交付批次、Asset identity/compatibility 规则。Authority 溯源 `#2539`、`#2437`、`#2486`、`#2538`、`#2541`–`#2543`。 | 产品负责人 |
