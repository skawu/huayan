---
doc_id: HY-PROD-SOL-WATER-001
title: 水务厂站网联合运行与调度 Solution Product DDG
locale: zh-CN
document_type: solution-product-ddg
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: target
document_revision: "0.2"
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
  - "#2542"
  - "#2441"
  - "#2538"
  - "#2539"
  - "#2540"
  - "#2485"
generated_from: null
---

# 水务厂站网联合运行与调度 Solution Product DDG

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-PROD-SOL-WATER-001 | 0.2 | 评审中 | V1.1.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | — | 2026-09-04 |
<!-- DOC-CONTROL:END -->

## 目的

形成 `WaterNetworkOperationsTemplate` 的完整产品详细设计，覆盖供水、排水、防洪排涝、污水厂站网、水网调度、水质 Case 和多站点中心，使其可作为 Huayan 第二商业样板（A2）进入架构映射与样板实施。

本文是 `#2542`《水务厂站网联合运行与调度产品详细设计》的正式落库载体，Authority 上溯 `#2441`（水务专业研究）、`#2538`、`#2539`、`#2540` 与 `#2413` / `#2457`–`#2532`。

## 适用范围

- 覆盖 A2 样板的目标用户与岗位、10 类场景与对象拓扑、Designer 配置、Runtime 工作流、版本边界、专业系统边界、Asset manifest、专业事实权威、端到端验收剧本与非目标。
- 适用基线：V1.1（`V1.1.0.0`）MVP，并声明 V1.2 / V1.3 演进方向。
- 不覆盖：水力算法、PLC 联锁与泵站保护、法定监管系统替代。

## 目标读者

- 产品与行业方案人员：据此理解 A2 样板的交付形态与边界。
- 架构与开发负责人：据此做架构映射与实施规划。
- 质量与发布负责人：据此执行 A2 端到端验收。

## 1. 目标用户、岗位、值班与运行中心责任

| 角色 | 岗位 / 席位 | 主要责任 |
|---|---|---|
| 中心调度员 | 水网调度席位 | 厂站网联合运行组织与调度指令 |
| 水厂值班 | 水厂运行席位 | 水厂工艺与机组运行协同 |
| 泵站 / 加压站值守 | 站点责任岗位 | 站点运行方式与异常上报 |
| 管网 / DMA 负责人 | 管网责任岗位 | 管网与分区运行、漏损与压力异常协同 |
| 水质负责人 | 质量责任岗位 | 水质异常与供水事件处置 |
| 值班领导 | 值班责任岗位 | 重大事件责任与升级 |

**值班形态**：多站点无人 / 少人值守 + 中心集中运行；站点职责不变，中心只承担运行协同。

**运行中心责任**：负责厂站网联合运行的**运行组织、调度事实与处置闭环**，不承担水力计算、泵站保护与现场闭环控制。

## 2. 10 类场景与对象 / 拓扑

| # | 场景 | 主要对象与拓扑 | 关键运行事实 |
|---|---|---|---|
| 1 | 城镇供水水厂—泵站—管网—分区运行 | 水厂 → 泵站 → 管网 → DMA 分区 | 压力、流量、运行方式 |
| 2 | 加压站 / 二供站群 | 站群 → 机组 | 机组状态、供给可用性 |
| 3 | 城市排水泵站与管网联动 | 泵站 → 管网 → 排放口 | 液位、启停、排放 |
| 4 | 防洪排涝联排联调 | 闸 → 泵 → 河道 → 片区 | 水位、联调指令、灾情协同 |
| 5 | 污水提升泵站—污水厂协同 | 泵站 → 管网 → 污水厂 | 提升量、工艺负荷 |
| 6 | 厂站网一体化运行 | 厂 / 站 / 网一体化运行域 | 一体化运行方式与扰动 |
| 7 | 跨区域调水 / 水网多水源、多闸泵联合调度 | 水源 → 干线 → 闸泵 → 受水区 | 水量分配、联合调度 |
| 8 | 水库 / 闸坝运行协同 | 水库 → 闸坝 → 下游 | 库水位、下泄与方式 |
| 9 | 水质异常 / 供水事件 | 受影响分区与用户侧 | 水质结果、事件处置 |
| 10 | 多站点无人 / 少人值守与中心运行 | 中心 → 站点群 | 站点状态、中心调度 |

**拓扑表达**：管网与厂站网拓扑由 Core 的 Industrial Object / Relationship / Topology 表达（G-D1：成员关系可动态变化）；行业对象名称与层级由 `WaterNetworkOperationsTemplate` 定义。

## 3. Designer 配置

| 配置项 | 内容 |
|---|---|
| 项目创建 | 基于 `WaterNetworkOperationsTemplate` 创建样板工程 |
| 模型 | 水厂、泵站、加压站、管网、DMA 分区、闸坝、水源、受水区、机组与设备部位 |
| 页面 | Role-aware Operations Workspace + `CurrentDutyBar` / `DispatchQueue` / `CaseQueue` / `HandoverWorkspace` / `OperationsLogTimeline` / `ShiftLedgerView` / Professional Result Context Panel |
| 规则 | 运行模式规则、站点异常触发规则、交接强制项、水质事件升级时限、检修窗口冲突规则 |
| Case | `UtilityAnomalyCase`、`QualityDeviationCase`、`EnvironmentalAnomalyCase`、`MajorOperationalEventCase`、`HealthRiskCase` |
| Adapter | PLC/DCS、水力 / 水动力 / 网络模型、QMS/LIMS、GIS |
| 校验 | 发布前完成依赖解析；Dispatch 映射不得越 G-D2 边界；SourceReference 权威不得缺失；行业 Asset 不得改变 Core 语义 |

## 4. Runtime 工作流

| 工作流 | 行为 |
|---|---|
| 岗位工作台 | 按岗位 / 席位呈现当班责任、站点状态与未结事项 |
| 厂站网总览 | 一体化运行域状态与扰动呈现（只引用下层事实，不拥有） |
| 站群调度 | 调度指令定义 → 签发 → 接受 / 拒绝 → 执行 → 反馈 → 确认；过期指令不可执行 |
| 专业模型结果 | 水力 / 水质 / 水文结果作为外部权威事实进入，保留七要素与新鲜度 |
| Case | 水质异常与供水事件进入 `QualityDeviationCase`；缓解 ≠ 关闭，验证留痕 |
| 交接 / 日志 | 班次快照与交接包自动聚合；人工记录可修订不可无痕覆盖 |
| 恢复工作流 | 恢复验证记录验证者、依据、时间与残余风险 |

## 5. 版本边界

| 版本 | 边界 |
|---|---|
| V1.1（MVP） | 厂站网运行组织、调度事实与通用运行处置；多站点中心运行协同的数据与责任组织 |
| V1.2 | 站群受控执行协同；执行许可与控制请求正式进入产品语义 |
| V1.3 | 区域多站点 / 专业协同演进；跨区域调水与水网多水源联合调度的中心级能力 |

**约束**：V1.2 / V1.3 的 Feature 与版本实体由 Owner 另行创建，本文只声明演进方向（见 `HY-PROD-INDMAP-001` 第 7.3 节）。

## 6. 专业系统边界

| 专业系统 | 职责（外部） | Huayan 侧契约 |
|---|---|---|
| SCADA / PLC / RTU | 现场数据采集、泵站控制与保护 | 只引用运行状态、方式与执行结果 |
| 水力 / 水动力 / 调度模型 | 水力与水量计算、调度方案生成 | 只引用结果与建议，不复制算法 |
| GIS / DMA / 漏损 | 空间拓扑、分区与漏损分析 | 只消费空间与分区事实 |
| QMS / LIMS | 水质检验与判定 | 结果进入 `QualityDeviationCase` |
| 水文 / 气象 | 洪水、降雨与气象预报 | 结果作为外部权威事实引用 |
| PHM / EAM | 设备健康与检修管理 | 诊断结果进入 `HealthRiskCase` |

**硬边界**（`#2441`）：Huayan **不替代水力计算、泵站保护、现场闭环控制与专业水质模型**。

## 7. Asset manifest 与页面组合

| 资产 | 版本要求 |
|---|---|
| `OperationsCenterKit` | 必需 |
| `DutyAndHandoverKit` | 必需 |
| `DispatchOperationsKit` | 必需 |
| `OperationalCaseKit` | 必需 |
| `OperationsLogLedgerKit` | 必需 |
| `ProfessionalFactCollaborationKit` | 必需（V1.1 最小能力） |
| `FluidNetworkKit` | 推荐（管网 / 厂站网运行） |
| `DynamicOperatingContextKit` | 推荐（动态分区与运行域） |
| `WaterNetworkOperationsTemplate` | 行业模板，含水务岗位、厂站网上下文、Dispatch 定义与 Case 模板 |

**页面组合**：Role-aware Operations Workspace 为基座，装配当班、调度、处置、交接、日志、台账与专业结果上下文视图；行业页面组合差异由 Asset 定义。

## 8. 专业事实 Authority

| 专业事实 | 权威来源 | 七要素 |
|---|---|---|
| 水力 / 水量调度方案 | 水力 / 水动力 / 调度模型 | `source` / `authority` / `version` / `time` / `quality` / `context` / `evidence` |
| 水质检验与判定 | QMS / LIMS、法定监测 | 同上 |
| 水文 / 气象预报 | 水文气象专业系统 | 同上 |
| 设备健康诊断 | PHM / EAM | 同上 |
| 站点运行状态与方式 | PLC / DCS / RTU | 同上 |

**规则**：所有专业事实作为 `ExternalAuthoritativeFactReference` 引用，保留七要素，**不改写为 Huayan 自有事实**；过期结果不得作为有效执行依据。

## 9. A2 端到端验收剧本

| 步骤 | 场景 | 验收点 |
|---|---|---|
| 1 | 岗位与交接 | 中心调度席位当班绑定；交接包自动聚合未结事项 |
| 2 | 站点异常 | 加压站异常生成 `UtilityAnomalyCase`，责任路由与升级生效 |
| 3 | 联合调度 | 多闸泵联合调度指令完成签发 → 接受 → 执行 → 反馈 → 确认；过期指令不可执行 |
| 4 | 专业模型结果 | 水力结果保留七要素与新鲜度，可跳回源事实 |
| 5 | 水质事件 | 水质异常进入 `QualityDeviationCase`，缓解 ≠ 关闭，验证留痕 |
| 6 | 多站点运行 | 中心对站点群的运行协同不拥有站点事实，只引用 |
| 7 | 日志与台账 | 运行事实自动投影，人工补充不可无痕覆盖，台账可溯源 |
| 8 | 装配判据 | 全流程**通过资产装配完成**，未克隆通用 Kit 代码，未为水务新增 Core 专用字段 |

**失败判据**：若 A2 需要改 Core 专门字段才能完成，或专业事实必须被复制进 Huayan 才能工作，按 `#2485` 判定为**产品设计或实现失败**，而非"行业特殊情况"。

## 10. Non-scope

**非目标**（`#2441` 同源护栏）：

- 不做水力算法与水量计算；
- 不做 PLC 联锁、泵站保护与现场闭环控制；
- 不替代专业水质模型与法定水质判定；
- 不替代法定监管系统与应急指挥专业系统；
- 不承担防洪与水库安全的专业调度判定责任；
- 不建立"水务版"平行产品版本（`#2413` 护栏）。

## 约束与限制

- 本文不修改 V1.0 及更早的已冻结 Authority。
- 本文不创建或修改产品版本、功能需求或 Feature 实体。
- 本文不定义专业算法、协议实现与供应商字段。
- 本文不承诺交付时间、行业优先级或商业结果。
- Huayan 仍是**模型驱动工业应用平台**，不因本样板降格为 SCADA/HMI。

## 相关文档与追踪

- `#2542`：水务厂站网联合运行与调度产品详细设计（本文主 Authority）。
- `#2441`：Track A-2 水务水利全场景高级工程师级深度分析。
- `#2538` / `#2539` / `#2540`：技术映射、Asset 产品化、Adapter 契约。
- `#2485`：V1.1 产品验收矩阵与行业样板资产基线（A2 验收映射）。
- [目标行业场景与 Huayan 产品能力映射](目标行业场景与Huayan产品能力映射.md)（`HY-PROD-INDMAP-001`）第 3.2 节。
- [Huayan 行业 Asset 产品基线](Huayan行业Asset产品基线.md)（`HY-PROD-ASSET-002`）。
- [Huayan Professional Adapter/Plugin 产品约束](HuayanProfessionalAdapterPlugin产品约束.md)（`HY-PROD-ADAPTER-001`）。
- [V1.1 产品验收与行业样板基线](../10-测试验收/V1.1产品验收与行业样板基线.md)（`HY-VV-ACC-001`）。

## 修订记录

| 版本 | 日期 | 修订内容 | 修订人 |
|---|---|---|---|
| 0.1 | 2026-09-04 | 首次落库：目标用户与值班形态、10 类场景与对象拓扑、Designer 配置、Runtime 七类工作流、V1.1/V1.2/V1.3 版本边界、六类专业系统边界、Asset manifest 与页面组合、专业事实权威表、A2 端到端验收剧本 8 步、Non-scope。Authority 溯源 `#2542`、`#2441`、`#2538`、`#2539`、`#2540`、`#2485`。 | 产品负责人 |
| 0.2 | 2026-09-04 | `#2652` C6 修正：Non-scope 权威引用笔误更正（`#2442` 为港口研究，本节水务护栏应引 `#2441`）。 | 产品负责人 |
