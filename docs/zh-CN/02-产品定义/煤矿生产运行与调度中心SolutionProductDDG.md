---
doc_id: HY-PROD-SOL-COAL-001
title: 煤矿生产运行与调度中心 Solution Product DDG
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
  - "#2541"
  - "#2440"
  - "#2538"
  - "#2539"
  - "#2540"
  - "#2485"
generated_from: null
---

# 煤矿生产运行与调度中心 Solution Product DDG

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-PROD-SOL-COAL-001 | 0.1 | 评审中 | V1.1.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | — | 2026-09-04 |
<!-- DOC-CONTROL:END -->

## 目的

形成 `CoalMineOperationsTemplate` 的完整产品详细设计，使其可作为 Huayan 第一商业样板（A1）进入架构映射与实施规划。

本文是 `#2541`《煤矿生产运行与调度中心产品详细设计》的正式落库载体，Authority 上溯 `#2440`（煤矿专业研究）、`#2538`（技术映射）、`#2539`（Asset 产品化）、`#2540`（Adapter 契约）与 `#2413` / `#2457`–`#2532`（Product Features）。

**Huayan 不替代矿山安全 / 控制专业系统的最终控制或专业判断。**

## 适用范围

- 覆盖 A1 样板的目标用户与岗位、12 类场景与对象拓扑、Designer 配置、Runtime 工作流、版本边界、专业系统边界、Asset manifest、专业事实权威、端到端验收剧本与非目标。
- 适用基线：V1.1（`V1.1.0.0`）MVP，并声明 V1.2 / V1.3 演进方向。
- 不覆盖：安全监控与灾害防治专业系统、PLC / 专控与保护逻辑、瓦斯与水害专业判断、通风解算。

## 目标读者

- 产品与行业方案人员：据此理解 A1 样板的交付形态与边界。
- 架构与开发负责人：据此做架构映射与实施规划。
- 质量与发布负责人：据此执行 A1 端到端验收。

## 1. 目标用户、岗位、班制与运行中心责任

| 角色 | 岗位 / 席位 | 主要责任 |
|---|---|---|
| 矿调度员 | 生产调度席位 | 全矿生产运行组织与调度指令 |
| 机电调度 / 主运值班 | 主运输席位 | 主运输系统运行方式与扰动处置 |
| 通风 / 排水值班 | 专业值守席位 | 通风与排水方式协同（不替代专业判断） |
| 区队 / 班组负责人 | 作业责任岗位 | 指令执行反馈与现场确认 |
| 机电检修负责人 | 检修责任岗位 | 检修窗口、检修任务与停机复盘 |
| 值班矿领导 | 值班责任岗位 | 重大事件责任与升级 |

**班制**：煤矿采用班次制运行（如三八制 / 四六制，具体由 Asset 定义）。交接与责任切换复用 `DutyAndHandoverKit`，班次快照与交接包自动聚合未结事项。

**运行中心责任**：生产运行中心负责**运行组织、调度事实与处置闭环**，不承担任何硬实时控制与安全保护责任。

## 2. 12 类场景与对象 / 拓扑

| # | 场景 | 主要对象与拓扑 | 关键运行事实 |
|---|---|---|---|
| 1 | 综采工作面生产运行与协同 | 工作面 → 采煤机 / 支架 / 刮板机 → 工序 | 生产状态、停机、扰动 |
| 2 | 综掘 / 掘进作业协同 | 掘进面 → 掘进机 / 支护 → 运输 | 作业进度、停机 |
| 3 | 主运输系统运行 | 胶带机 → 转载点 → 煤仓 | 运行方式、流量、停机 |
| 4 | 辅助运输与人员 / 物料协同 | 车辆 → 路线 → 区域 | 运输任务、时空占用 |
| 5 | 矿井排水 | 泵房 → 水仓 → 管网 | 水位、运行方式、能耗 |
| 6 | 通风与局部通风运行 | 通风系统 → 风门 → 工作面 | 通风方式、风量结果 |
| 7 | 供电系统运行协同 | 变电所 → 回路 → 负荷 | 供电方式、倒闸、负荷 |
| 8 | 压风 / 供水等公辅 | 压风 / 供水管网 | 供给方式与可用性 |
| 9 | 选煤 / 地面生产衔接 | 原煤仓 → 洗选 → 产品仓 | 衔接节奏、质量结果 |
| 10 | 设备健康、检修与停机复盘 | 设备 → 部位 → 检修窗口 | 健康诊断、检修任务 |
| 11 | 生产调度与综合运行中心 | 全矿运行域 | 综合调度与责任闭环 |
| 12 | 应急 / 异常协同 | 受影响运行域 | 应急协同与恢复验证 |

**拓扑表达**：对象与拓扑由 Core 的 Industrial Object / Relationship / Topology 表达（G-D1：成员关系可动态变化）；行业对象名称与层级由 `CoalMineOperationsTemplate` 定义。

## 3. Designer 配置

| 配置项 | 内容 |
|---|---|
| 项目创建 | 基于 `CoalMineOperationsTemplate` 创建样板工程 |
| 模型 | 工作面、掘进面、主运输、辅助运输、排水、通风、供电、公辅、选煤衔接、设备与部位 |
| 页面 | Role-aware Operations Workspace + `CurrentDutyBar` / `DispatchQueue` / `CaseQueue` / `HandoverWorkspace` / `OperationsLogTimeline` / `ShiftLedgerView` |
| 规则 | 运行模式规则、扰动触发规则、交接强制项、升级时限、检修窗口冲突规则 |
| Case | `DowntimeCase`、`ProductionDisruptionCase`、`HealthRiskCase`、`UtilityAnomalyCase`、`MajorOperationalEventCase` |
| Adapter | PLC/DCS 专控 Gateway、PHM/EAM、GIS/定位/动态区域 |
| 校验 | 发布前完成依赖解析、Dispatch 映射不得越 G-D2 边界、SourceReference 权威不得缺失、行业 Asset 不得改变 Core 语义 |

## 4. Runtime 工作流

| 工作流 | 行为 |
|---|---|
| 岗位工作台 | 按岗位 / 席位呈现当班责任、未结事项与运行域状态 |
| 调度 | 指令定义 → 签发 → 接受 / 拒绝 → 执行 → 反馈 → 确认闭环；过期指令不得继续执行 |
| 交接 | 班次快照自动生成 + 交接包自动聚合未结事项；拒绝与延迟交接可追溯 |
| 日志 | 运行事实自动投影为运行日志；人工记录可修订不可无痕覆盖 |
| Case | 创建 → 分诊认领 → 响应计划与任务资源关联 → 缓解 → 验证 → 关闭复盘；缓解 ≠ 关闭 |
| 主运 / 辅助系统 | 运行方式与扰动作为运行事实进入调度与 Case 链 |
| 检修 | 检修窗口与生产计划冲突进入调度协调，检修任务作为正式任务事实 |
| 应急 | 应急协同指令与恢复验证；**不进入安全监控与灾害处置的专业判断** |

## 5. 版本边界

| 版本 | 边界 |
|---|---|
| V1.1（MVP） | 运行组织、调度事实与通用运行处置：岗位 / 席位 / 交接 / 调度 / 日志台账 / Operational Case |
| V1.2 | 运行模式与受控执行协同；执行许可与控制请求正式进入产品语义 |
| V1.3 | 多区域 / 多专业系统协同；多工作面与多区域中心级运行 |

**约束**：V1.2 / V1.3 的 Feature 与版本实体由 Owner 另行创建，本文只声明演进方向（见 `HY-PROD-INDMAP-001` 第 7.3 节）。

## 6. 专业系统边界

| 专业系统 | 职责（外部） | Huayan 侧契约 |
|---|---|---|
| PLC / 专控 | 硬实时控制、联锁与保护 | 只引用运行状态、方式与执行结果 |
| 安全监控 / 灾害防治 | 瓦斯、水害、通风安全的专业判断与处置 | 只引用结果，不得替代 |
| PHM/EAM | 设备健康诊断与检修管理 | 诊断结果进入 `HealthRiskCase` |
| GIS / 定位 | 位置解算、路径规划 | 只消费位置与区域事实 |
| FMS / 计划系统 | 车辆调度与生产计划优化 | 只做任务映射与实绩回传 |

**硬边界**：安全硬实时**不得进入上层运行应用**；Huayan 不签发最终控制许可。

## 7. Asset manifest 与页面组合

| 资产 | 版本要求 |
|---|---|
| `OperationsCenterKit` | 必需 |
| `DutyAndHandoverKit` | 必需 |
| `DispatchOperationsKit` | 必需 |
| `OperationalCaseKit` | 必需 |
| `OperationsLogLedgerKit` | 必需 |
| `ProfessionalFactCollaborationKit` | 必需（V1.1 最小能力） |
| `DynamicOperatingContextKit` | 推荐（动态作业面与区域成员关系） |
| `CoalMineOperationsTemplate` | 行业模板，含煤矿岗位、上下文、Dispatch 字典与 Case 模板 |

**页面组合**：Role-aware Operations Workspace 为基座，按岗位装配当班、调度、处置、交接、日志与台账视图；行业页面组合差异由 Asset 定义。

## 8. 专业事实 Authority

| 专业事实 | 权威来源 | 七要素 |
|---|---|---|
| 设备健康诊断 | PHM/EAM | `source` / `authority` / `version` / `time` / `quality` / `context` / `evidence` |
| 安全与诊断结果 | 安全监控 / 灾害防治专业系统 | 同上 |
| 位置与区域 | GIS / 定位 | 同上 |
| 运输任务与执行 | FMS | 同上 |
| 运行状态与方式 | PLC / DCS | 同上 |

**规则**：所有专业事实作为 `ExternalAuthoritativeFactReference` 引用，保留七要素，**不改写为 Huayan 自有事实**，Huayan 不成为第二权威。

## 9. A1 端到端验收剧本

| 步骤 | 场景 | 验收点 |
|---|---|---|
| 1 | 岗位与交接 | 调度席位当班绑定、责任范围可动态引用作业面；交接包自动聚合未结事项 |
| 2 | 主运输停机 | 停机扰动生成 `DowntimeCase`，分诊认领与责任路由生效 |
| 3 | 调度闭环 | 主运运行方式调整指令完成签发 → 接受 → 执行 → 反馈 → 确认；过期指令不可执行 |
| 4 | 设备健康 | PHM 诊断结果触发 `HealthRiskCase`，检修窗口与生产计划冲突被识别并协调 |
| 5 | 专业事实 | 诊断 / 安全结果保留七要素并可跳回源事实 |
| 6 | 日志与台账 | 运行事实自动投影为日志，人工补充不可无痕覆盖，台账可溯源 |
| 7 | 班次边界 | 班次快照不可变，交接拒绝与延迟可追溯 |
| 8 | 装配判据 | 全流程**通过资产装配完成**，未克隆通用 Kit 代码，未为煤矿新增 Core 专用字段 |

**失败判据**：若 A1 需要改 Core 专门字段才能完成，或专业事实必须被复制进 Huayan 才能工作，按 `#2485` 判定为**产品设计或实现失败**，而非"行业特殊情况"。

## 10. Non-scope 与安全责任

**非目标**：

- 不替代 PLC / 专控 / 联锁 / 保护；
- 不替代安全监控、瓦斯与水害防治、通风解算专业系统；
- 不承担任何硬实时最终安全控制；
- 不承担矿山安全规程的合规判定与法定责任；
- 不做生产设备控制算法与工艺优化。

**安全责任**：安全硬实时、保护、瓦斯 / 水害等专业安全职责**不得转移给 Huayan**（`#2440` 证据基线：新《煤矿安全规程》自 2026-02-01 施行；自动化固定场所集中监控后可不配专人值守但必须巡检）。

## 约束与限制

- 本文不修改 V1.0 及更早的已冻结 Authority。
- 本文不创建或修改产品版本、功能需求或 Feature 实体。
- 本文不定义专业算法、协议实现与供应商字段。
- 本文不承诺交付时间、行业优先级或商业结果。
- Huayan 仍是**模型驱动工业应用平台**，不因本样板降格为 SCADA/HMI。
- 不建立"煤矿版"平行产品版本（`#2413` 护栏）。

## 相关文档与追踪

- `#2541`：煤矿生产运行与调度中心产品详细设计（本文主 Authority）。
- `#2440`：Track A-1 煤矿全场景高级工程师级深度分析。
- `#2538` / `#2539` / `#2540`：技术映射、Asset 产品化、Adapter 契约。
- `#2485`：V1.1 产品验收矩阵与行业样板资产基线（A1 验收映射）。
- [目标行业场景与 Huayan 产品能力映射](目标行业场景与Huayan产品能力映射.md)（`HY-PROD-INDMAP-001`）第 3.1 节。
- [Huayan 行业 Asset 产品基线](Huayan行业Asset产品基线.md)（`HY-PROD-ASSET-002`）。
- [Huayan Professional Adapter/Plugin 产品约束](HuayanProfessionalAdapterPlugin产品约束.md)（`HY-PROD-ADAPTER-001`）。
- [V1.1 产品验收与行业样板基线](../10-测试验收/V1.1产品验收与行业样板基线.md)（`HY-VV-ACC-001`）。

## 修订记录

| 版本 | 日期 | 修订内容 | 修订人 |
|---|---|---|---|
| 0.1 | 2026-09-04 | 首次落库：目标用户与岗位班制、12 类场景与对象拓扑、Designer 配置、Runtime 八类工作流、V1.1/V1.2/V1.3 版本边界、五类专业系统边界、Asset manifest 与页面组合、专业事实权威表、A1 端到端验收剧本 8 步、Non-scope 与安全责任。Authority 溯源 `#2541`、`#2440`、`#2538`、`#2539`、`#2540`、`#2485`。 | 产品负责人 |
