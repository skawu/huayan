---
doc_id: HY-PROD-INDMAP-001
title: 目标行业场景与 Huayan 产品能力映射
locale: zh-CN
document_type: industry-product-mapping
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
  - "#2538"
  - "#2533"
  - "#2439"
  - "#2413"
  - "#2456"
  - "#2457"
  - "#2474"
generated_from: null
---

# 目标行业场景与 Huayan 产品能力映射

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-PROD-INDMAP-001 | 0.2 | 评审中 | V1.1.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 产品负责人 | 项目负责人 | — | 2026-09-04 |
<!-- DOC-CONTROL:END -->

## 目的

把目标行业已经完成的专业技术特点研究，**逐场景**完整落到 Huayan 的正式产品语义与能力，使每个目标场景都能回答三个问题：Designer 如何配置、Runtime 如何运行、如何验收。

本文是 `#2538`《目标行业逐场景技术特征→Huayan 产品资产与能力映射专项》的正式落库载体。它补齐"行业专业技术特点已经研究，但尚未逐场景落到 Huayan 产品对象 / 资产 / 接口 / 页面 / 规则"的结构性缺口，并向下游交付三类产品输入：Solution Product DDG、行业 Asset 设计、Adapter/Plugin 契约。

本文**不重新研究行业**，**不改变行业优先级**，**不创建或修改任何产品版本与功能需求实体**。

## 适用范围

- 覆盖 `#2538` 定义的 13 个目标行业场景簇，按 Track A（商业核心）、Track B（异质验证）、Expansion / Ecosystem（扩张与生态）三组组织。
- 覆盖每个场景的两类强制映射：**A. 行业技术事实（9 项）** 与 **B. Huayan 产品映射（17 项）**。
- 覆盖技术特征 → V1.1–V1.3 共 60 个 Feature 的追踪矩阵，以及 Gap 分类规则。
- 不覆盖：具体行业算法、供应商协议实现、客户专有拓扑与点位、任何 Core / FR 版本实体的创建或变更。

## 目标读者

- 产品负责人：据此维护场景映射与 Gap 分类，并据此判断是否回产品 Gate。
- 架构与开发负责人：据此理解场景需要的产品对象、能力边界与专业系统边界。
- 行业方案与交付人员：据此判断某场景在 Huayan 中的可装配形态与版本目标。
- 质量与发布负责人：据此构造验收夹具与端到端验收剧本。

## 1. 行业分组与场景清单

### 1.1 分组不是场景层级

`#2538` 的 Track A / Track B / Expansion 是**规划与交付批次分组**，不是行业覆盖轴的层级。

行业覆盖轴的正式层级只有三级，事实源为 [行业覆盖与场景产品化](行业覆盖与场景产品化.md)（`HY-PROD-IND-002`）：

```text
行业门类 → 行业细类 → 完整应用场景
```

因此：

1. Track 分组**不构成**第四级行业层级，也不构成场景抽象层级；
2. 场景抽象层级仍以 [场景架构总览](场景架构总览.md)（`HY-PROD-SCENE-001`）的"平台参考 / 行业模式 / 项目实例"为准；
3. Kit / Template / AssetPackage 属于资产轴，不成为场景层级。

### 1.2 13 个行业场景簇

| # | 行业场景簇 | 分组 | 场景研究 Authority | 映射深度要求 |
|---|---|---|---|---|
| 1 | 煤矿 | Track A | `#2440` | 逐场景 100% 映射（12 场景） |
| 2 | 水务 / 水利 | Track A | `#2441` | 逐场景 100% 映射（10 场景） |
| 3 | 港口干散货 | Track A | `#2442` | 逐场景 100% 映射（12 场景） |
| 4 | 非煤矿山 | Track B | `#2445` | 逐场景 100% 映射（地下 / 露天两大支） |
| 5 | 砂石骨料 | Track B | `#2447` | 逐场景 100% 映射（连续生产链） |
| 6 | 工业综合公辅 | Track B | `#2448` | 逐场景 100% 映射（多能流） |
| 7 | Operational Case 横向 | Track B | `#2449` | 逐场景 100% 映射（跨行业横向） |
| 8 | 离散制造 | Track B | `#2450` | 逐场景 100% 映射（工位 / 线边物流） |
| 9 | 油气 / 燃气 / 供热 | Expansion | `#2451` | Solution-entry 映射 |
| 10 | 集装箱 / 物流仓储 / 多式联运 | Expansion | `#2452` | Solution-entry 映射 |
| 11 | 水泥 / 玻璃 | Expansion | `#2453` | Solution-entry 映射 |
| 12 | 钢铁 / 有色 / 石化 / 造纸 | Expansion | `#2454` | Solution-entry 映射 |
| 13 | 环保 / 资源循环 | Expansion | `#2455` | Solution-entry 映射 |

**映射深度口径**：Track A 与 Track B 要求逐场景完成 A、B 两类全部条目；Expansion / Ecosystem 至少完成 Solution-entry 映射，即能判断该场景是否具备进入 Huayan 的产品切口、依赖哪些 Asset / Adapter、以及是否存在不可越界的专业权威。

## 2. 逐场景强制映射框架

每个场景必须同时完成下列 A、B 两类映射，缺项不视为完成。

### 2.1 A. 行业技术事实（9 项）

| # | 技术事实 | 说明 |
|---|---|---|
| A1 | 工艺 / 物流 / 能流 | 场景的主流程形态与物料、能量、信息流动路径 |
| A2 | 设备 / 系统 / 对象层级 | 场景的物理对象层级与归属关系 |
| A3 | 控制与保护边界 | 哪些控制与保护属于外部专业系统，Huayan 不得越界 |
| A4 | 现场状态 / 工况 / 模式 | 场景的运行模式、工况与状态集合 |
| A5 | 数据源、专业模型和事实权威 | 专业结果的来源系统与权威归属 |
| A6 | 调度 / 任务 / 人工责任 | 指令、任务与人工责任的组织方式 |
| A7 | 异常 / 降级 / 恢复 | 异常分类、降级策略与恢复验证 |
| A8 | 安全 / 法规 / 不可越界责任 | 强制不可转移给 Huayan 的安全与法规责任 |
| A9 | 现有专业系统与接口边界 | 现有系统的职责边界与集成接口形态 |

### 2.2 B. Huayan 产品映射（17 项）

| # | 产品映射项 | 归属 |
|---|---|---|
| B1 | Industrial Object / Relationship / Topology | Core |
| B2 | Capability / Command boundary | Core |
| B3 | State / Event | Core |
| B4 | OperatingContext | Core（受 G-D1 约束） |
| B5 | Rule | Core + Asset |
| B6 | Operating Mode | Core + Asset |
| B7 | Dispatch / Task / ExecutionBinding / Permit | Core（受 G-D2 约束） |
| B8 | Operational Case | Core + Case Template |
| B9 | Page / Workspace / Component | Core + Asset |
| B10 | Kit / Template / AssetPackage | Asset |
| B11 | Adapter / Plugin / Professional contract | Adapter / Plugin |
| B12 | SourceReference / authority / quality | Core（受 G-D3 约束） |
| B13 | Designer configuration | Designer |
| B14 | Runtime behavior | Runtime |
| B15 | Acceptance fixture | 验收 |
| B16 | 专业事实七要素保留 | Core 契约 |
| B17 | V1.1 / V1.2 / V1.3 Feature trace | 版本追踪 |

### 2.3 映射规则

1. **不因单行业需求扩 Core**；行业参数、术语、模式集合、Case 模板、页面组合优先进入 Asset。
2. **协议、专业算法、供应商字段优先进入 Adapter / Plugin**，不进入 Core 与 Asset。
3. **专业事实必须保留七要素**：`source` / `authority` / `version` / `time` / `quality` / `context` / `evidence`；Huayan 不成为外部专业事实的第二权威。
4. 每条映射必须能回答 Designer 如何配置、Runtime 如何运行、如何验收；三者缺一视为未映射。
5. 只有**跨 ≥3 种结构不同的问题原型重复出现且现有 Feature 无法自然承接**时，才允许提出 Core / FR Gap；Gap 提出后回产品负责人 Gate，**不在本文直接改版本**。

## 3. Track A 逐场景映射

Track A 三个行业簇的完整 Solution Product DDG 分别由下列文档承载：

- 煤矿：`[HY-PROD-SOL-COAL-001](煤矿生产运行与调度中心SolutionProductDDG.md)`
- 水务：`[HY-PROD-SOL-WATER-001](水务厂站网联合运行与调度SolutionProductDDG.md)`
- 港口：`[HY-PROD-SOL-PORT-001](港口干散货生产运行协同SolutionProductDDG.md)`

### 3.0 规范化映射口径（A1–A9 / B1–B17 完整可恢复）

为保证每个目标场景都能恢复 A1–A9 与 B1–B17 全部字段、又不重复正文，Track A 与 Track B（第 4 节）统一采用**规范化矩阵 + canonical cross-reference**：

1. **行业基线表**承载该行业全部场景共享的字段值：A 侧 A2 / A3 / A5–A9，B 侧 B2 / B12 / B13 / B14 / B16 / B17；每条基线值给出 Solution DDG 相应章节作为 canonical anchor；
2. **场景矩阵**逐场景物化随场景变化的字段：A 侧 A1 / A4，B 侧 B1 / B3–B11 / B15；
3. 任一场景的完整映射 = **场景矩阵行 + 所在行业基线表**；两者合并后 A1–A9、B1–B17 无缺项；
4. 基线表中的 DDG 章节引用是 canonical cross-reference，用于定位字段值的权威正文，**不替代字段值本身**；
5. 场景矩阵中不设"摘要列"：随场景变化的字段一律逐格物化。

### 3.1 煤矿（12 场景，`#2440`）

#### 煤矿行业基线 · A（A2 / A3 / A5–A9）

| 字段 | 行业基线值 | Canonical anchor |
|---|---|---|
| A2 设备 / 系统 / 对象层级 | 运行域（矿井 / 露天）→ 系统（采掘 / 运输 / 排水 / 通风 / 供电 / 公辅 / 选煤衔接）→ 设备 → 部位；对象名称与层级由 `CoalMineOperationsTemplate` 定义 | 煤矿 DDG §2 |
| A3 控制与保护边界 | 采掘 / 运输 / 排水 / 通风 / 供电 / 公辅专控与保护、瓦斯与水害专业判断全部外部；Huayan 不接管专控与保护 | 煤矿 DDG §6、§10 |
| A5 数据源 / 专业模型 / 事实权威 | 安全监控与专业灾害系统、PHM/EAM、GIS / 定位、QMS/LIMS、EMS 为外部权威 | 煤矿 DDG §8 |
| A6 调度 / 任务 / 人工责任 | 矿级生产调度与综合运行中心统一调度组织；岗位 / 席位当班责任；执行责任在基层岗位与班组 | 煤矿 DDG §1 |
| A7 异常 / 降级 / 恢复 | 停机 / 扰动 / 公辅与质量异常进入 Case 链；恢复走 Runtime 恢复工作流并留验证记录 | 煤矿 DDG §4、§9 |
| A8 安全 / 法规 / 不可越界责任 | 安全硬实时、保护、瓦斯 / 水害等专业安全职责不得转移给 Huayan | 煤矿 DDG §10、`#2440` |
| A9 现有专业系统与接口边界 | PLC/DCS 专控、安全监控、PHM/EAM、GIS / 定位、QMS/LIMS、EMS；Huayan 只引用状态 / 方式 / 结果 | 煤矿 DDG §6 |

#### 煤矿行业基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 行业基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：Huayan 只签发上层运行协同指令；专控命令与最终许可保持外部 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority / quality | 专业事实一律 `ExternalAuthoritativeFactReference`，携带七要素 | 煤矿 DDG §8、G-D3 |
| B13 Designer configuration | 基于 `CoalMineOperationsTemplate` 创建；模型 / 页面 / 规则 / Case / Adapter / 校验项按 DDG §3 执行 | 煤矿 DDG §3 |
| B14 Runtime behavior | 岗位工作台 / 调度 / 交接 / 日志 / Case / 主辅系统 / 检修 / 应急八类工作流按 DDG §4 执行 | 煤矿 DDG §4 |
| B16 专业事实七要素保留 | 全部专业事实保留七要素；过期结果不得作为有效执行依据 | G-D3、煤矿 DDG §8 |
| B17 V1.1–V1.3 Feature trace | V1.1：F01–F18（§7.2）；V1.2 / V1.3 装配口径见 §7.4 矩阵 A1 列 | 本文 §7.3 / §7.4 |

#### 煤矿场景矩阵 · A（A1 / A4 逐场景）

| # | 场景 | A1 工艺 / 物流 / 能流 | A4 现场状态 / 工况 / 模式 |
|---|---|---|---|
| 1 | 综采工作面生产运行与协同 | 割煤 → 装运 → 支护 → 运输的连续工序流 | 生产 / 停机 / 过构造工况；采煤工序模式 |
| 2 | 综掘 / 掘进作业协同 | 掘进 → 支护 → 装运循环作业流 | 掘进循环进度工况；掘支运作业模式 |
| 3 | 主运输系统运行 | 采区 → 大巷 → 井底煤仓的连续煤流 | 连续 / 分段运行方式；满仓 / 检修工况 |
| 4 | 辅助运输与人员 / 物料协同 | 人员 / 物料 / 设备井上下运输网络 | 运输任务时段；区域通行方式 |
| 5 | 矿井排水 | 水仓 → 泵房 → 排水管网的能流 | 水位工况；启停 / 轮换 / 检修方式 |
| 6 | 通风与局部通风运行 | 通风网络能流分配 | 通风方式（主 / 局部）；风量 / 瓦斯工况 |
| 7 | 供电系统运行协同 | 变电所 → 回路 → 负荷的电能流 | 运行 / 检修 / 倒闸方式；负荷工况 |
| 8 | 压风 / 供水等公辅 | 压风 / 供水管网供给能流 | 供给方式；压力 / 流量工况 |
| 9 | 选煤 / 地面生产衔接 | 井下来煤 → 洗选 → 产品储装 | 衔接节奏工况；洗选运行方式 |
| 10 | 设备健康、检修与停机复盘 | 设备 → 部位 → 检修窗口 | 健康工况；检修 / 备用方式 |
| 11 | 生产调度与综合运行中心 | 全矿物流 / 能流 / 信息流汇聚 | 全矿运行方式；班次 / 检修计划工况 |
| 12 | 应急 / 异常协同 | 受影响区域的物流 / 能流重构 | 应急工况；受限运行模式 |

#### 煤矿场景矩阵 · B（B1 / B3–B11 / B15 逐场景）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 综采工作面生产运行与协同 | 工作面 → 采煤机 / 支架 / 刮板机 → 工序 | 生产状态、停机、扰动事件 | 工作面运行上下文 | 工序扰动触发规则 | 采煤工序模式 | 生产调度指令 | `ProductionDisruptionCase` | 工作面运行视图 + `DispatchQueue` | `OperationsCenterKit`、`DispatchOperationsKit`、`OperationalCaseKit` | PLC/DCS、PHM/EAM | A1 剧本步骤 2–4（DDG §9） |
| 2 | 综掘 / 掘进作业协同 | 掘进面 → 掘进机 / 支护 → 运输 | 作业进度、停机事件 | 掘进面运行上下文 | 循环进度与停机触发规则 | 掘支运作业模式 | 作业协同指令 | `DowntimeCase` | 掘进运行视图 + `CaseQueue` | 同上 + `OperationsLogLedgerKit` | PLC/DCS、PHM/EAM | A1 剧本步骤 2–4 |
| 3 | 主运输系统运行 | 胶带机 → 转载点 → 煤仓 | 运行方式、流量、停机 | 主运链路上下文 | 煤流均衡与联锁停机联动规则 | 连续 / 分段运行方式 | 运行方式调整指令 | `DowntimeCase` | 主运流程视图 | `ContinuousChainKit` + 中心 Kit | PLC/DCS、PHM/EAM | A1 剧本步骤 3 |
| 4 | 辅助运输与人员 / 物料协同 | 车辆 → 路线 → 区域 | 运输任务、时空占用事件 | 移动资源时空上下文 | 区域冲突与时段限制规则 | 区域通行方式 | 运输任务指令 | `LogisticsDelayCase` | 动态区域资源看板 | `MobileOperationsKit`、`DynamicOperatingContextKit` | GIS / 定位、FMS | A1 剧本步骤 2 |
| 5 | 矿井排水 | 泵房 → 水仓 → 管网 | 水位、运行方式、能耗 | 泵房运行上下文 | 水位阈值与轮换规则 | 启停 / 轮换方式 | 启停与方式指令 | `UtilityAnomalyCase` | 泵房运行视图 | 中心 Kit + `UtilitiesOperationsKit` | PLC/DCS | A1 剧本步骤 3 |
| 6 | 通风与局部通风运行 | 通风系统 → 风门 → 工作面 | 通风方式、风量结果 | 通风网络上下文 | 风量达标与风门联动规则 | 主 / 局部通风方式 | 通风方式指令 | `EnvironmentalAnomalyCase` | 通风运行视图 | 中心 Kit | 安全专业系统 | A1 剧本步骤 3 |
| 7 | 供电系统运行协同 | 变电所 → 回路 → 负荷 | 供电方式、倒闸、负荷 | 供电网络上下文 | 倒闸操作票与负荷约束规则 | 运行 / 检修 / 倒闸方式 | 倒闸与方式指令 | `UtilityShortageCase` | 供电运行视图 | `UtilitiesOperationsKit` | PLC/DCS、EMS | A1 剧本步骤 3 |
| 8 | 压风 / 供水等公辅 | 压风 / 供水管网 | 供给方式与可用性 | 公辅管网上下文 | 供给压力 / 流量约束规则 | 供给方式 | 供给方式指令 | `UtilityShortageCase` | 公辅运行视图 | `UtilitiesOperationsKit` | PLC/DCS、EMS | A1 剧本步骤 3 |
| 9 | 选煤 / 地面生产衔接 | 原煤仓 → 洗选 → 产品仓 | 衔接节奏、质量结果 | 厂矿衔接上下文 | 仓容与质量约束规则 | 洗选运行方式 | 衔接调度指令 | `QualityDeviationCase` | 衔接与质量视图 | 中心 Kit + `ContinuousChainKit` | QMS/LIMS | A1 剧本步骤 5 |
| 10 | 设备健康、检修与停机复盘 | 设备 → 部位 → 检修窗口 | 健康诊断、检修任务 | 设备健康上下文 | 检修窗口冲突与升级规则 | 检修 / 备用方式 | 检修任务指令 | `HealthRiskCase`、`MaintenanceImpactCase` | 检修与复盘视图 | 中心 Kit + `OperationalCaseKit` | PHM/EAM | A1 剧本步骤 4 |
| 11 | 生产调度与综合运行中心 | 全矿运行域 | 综合调度与责任闭环事实 | 全矿运行上下文 | 升级时限与责任路由规则 | 全矿运行方式 | 综合调度指令 | `MajorOperationalEventCase` | Role-aware Operations Workspace | `OperationsCenterKit` + 全部 V1.1 Kit | 全部 Tier A 契约 | A1 剧本步骤 1–8 |
| 12 | 应急 / 异常协同 | 受影响运行域 | 应急协同与恢复验证事实 | 应急处置上下文 | 应急升级与恢复验证规则 | 受限运行模式 | 应急协同指令 | `MajorOperationalEventCase` | 应急协同视图 | 中心 Kit + `OperationalCaseKit` | 安全专业系统 | A1 剧本步骤 6–7 |

**煤矿硬边界**：安全硬实时、保护、瓦斯 / 水害等专业安全职责**不得转移给 Huayan**；Huayan 只承担上层运行组织、调度事实与处置闭环（见基线 A3 / A8）。

### 3.2 水务 / 水利（10 场景，`#2441`）

#### 水务行业基线 · A（A2 / A3 / A5–A9）

| 字段 | 行业基线值 | Canonical anchor |
|---|---|---|
| A2 设备 / 系统 / 对象层级 | 水网运行域 → 厂 / 站 / 网 / 分区 → 机组与设备部位；对象名称与层级由 `WaterNetworkOperationsTemplate` 定义 | 水务 DDG §2 |
| A3 控制与保护边界 | 泵站 / 闸坝控制与保护、现场闭环控制外部；防洪与水量调度专业判断外部 | 水务 DDG §6、§10 |
| A5 数据源 / 专业模型 / 事实权威 | 水力 / 水动力 / 调度模型、QMS/LIMS、水文气象、PHM/EAM、SCADA/PLC/RTU 为外部权威 | 水务 DDG §8 |
| A6 调度 / 任务 / 人工责任 | 水网调度席位统一调度组织；水厂 / 泵站 / 管网 / 水质岗位责任；多站点少人值守 + 中心集中运行 | 水务 DDG §1 |
| A7 异常 / 降级 / 恢复 | 站点异常 / 水质事件进入 Case 链；恢复验证记录验证者 / 依据 / 时间 / 残余风险 | 水务 DDG §4、§9 |
| A8 安全 / 法规 / 不可越界责任 | 防洪与水库安全专业调度判定、法定水质监管不得转移给 Huayan | 水务 DDG §10、`#2441` |
| A9 现有专业系统与接口边界 | SCADA/PLC/RTU、水力模型、GIS/DMA、QMS/LIMS、水文气象、PHM/EAM | 水务 DDG §6 |

#### 水务行业基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 行业基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：Huayan 只承载厂站网联合运行组织指令；泵站 / 闸坝控制命令与许可外部 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority / quality | 水力 / 水质 / 水文 / 设备事实一律 `ExternalAuthoritativeFactReference` + 七要素 | 水务 DDG §8、G-D3 |
| B13 Designer configuration | 基于 `WaterNetworkOperationsTemplate` 创建；配置项按 DDG §3 执行 | 水务 DDG §3 |
| B14 Runtime behavior | 岗位工作台 / 厂站网总览 / 站群调度 / 专业模型结果 / Case / 交接日志 / 恢复工作流按 DDG §4 | 水务 DDG §4 |
| B16 专业事实七要素保留 | 全部专业事实保留七要素；过期结果不得作为有效执行依据 | G-D3、水务 DDG §8 |
| B17 V1.1–V1.3 Feature trace | V1.1：F01–F18（§7.2）；V1.2 / V1.3 装配口径见 §7.4 矩阵 A2 列 | 本文 §7.3 / §7.4 |

#### 水务场景矩阵 · A（A1 / A4 逐场景）

| # | 场景 | A1 工艺 / 物流 / 能流 | A4 现场状态 / 工况 / 模式 |
|---|---|---|---|
| 1 | 城镇供水水厂—泵站—管网—分区运行 | 取水 → 净水 → 加压 → 管网 → DMA 分区供水流 | 供水方式（常压 / 高峰 / 低压）；水质水量工况 |
| 2 | 加压站 / 二供站群 | 站群加压供给流 | 机组运行方式；供给压力 / 流量工况 |
| 3 | 城市排水泵站与管网联动 | 管网收集 → 泵站提升 → 排放口 | 液位工况；启停 / 排放方式 |
| 4 | 防洪排涝联排联调 | 闸 → 泵 → 河道 → 片区的行泄流 | 汛期工况；联排联调方式 |
| 5 | 污水提升泵站—污水厂协同 | 收集 → 提升 → 厂内工艺处理流 | 工艺负荷工况；提升 / 处理方式 |
| 6 | 厂站网一体化运行 | 厂 / 站 / 网一体化水流与信息流 | 一体化运行方式；扰动工况 |
| 7 | 跨区域调水 / 水网多水源、多闸泵联合调度 | 水源 → 干线 → 闸泵 → 受水区输配流 | 水量分配工况；联合调度方式 |
| 8 | 水库 / 闸坝运行协同 | 库 → 闸坝 → 下泄通道 | 库水位工况；下泄方式 |
| 9 | 水质异常 / 供水事件 | 受影响分区与用户侧供水流 | 水质工况；事件处置方式 |
| 10 | 多站点无人 / 少人值守与中心运行 | 站点群 → 中心的运行信息流 | 中心集中运行方式；站点自治工况 |

#### 水务场景矩阵 · B（B1 / B3–B11 / B15 逐场景）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 城镇供水水厂—泵站—管网—分区运行 | 水厂 → 泵站 → 管网 → DMA 分区 | 压力 / 流量 / 运行方式事实 | 分区供水上下文 | 压力达标与调度联动规则 | 供水调度方式 | 供水调度指令 | `UtilityAnomalyCase` | 厂站网总览 + `DispatchQueue` | `OperationsCenterKit`、`FluidNetworkKit`、`DispatchOperationsKit` | PLC/DCS、HydraulicModel | A2 剧本步骤 3（DDG §9） |
| 2 | 加压站 / 二供站群 | 站群 → 机组 | 机组状态、供给可用性 | 站群运行上下文 | 供给保障与轮换规则 | 站群运行方式 | 站群方式指令 | `UtilityAnomalyCase` | 站群运行视图 | `FluidNetworkKit` + 中心 Kit | PLC/DCS | A2 剧本步骤 2 |
| 3 | 城市排水泵站与管网联动 | 泵站 → 管网 → 排放口 | 液位、启停、排放事实 | 排水分区上下文 | 液位阈值与联动启停规则 | 排放调度方式 | 排水调度指令 | `UtilityAnomalyCase` | 排水联动视图 | `FluidNetworkKit` | PLC/DCS、水文气象 | A2 剧本步骤 3 |
| 4 | 防洪排涝联排联调 | 闸 → 泵 → 河道 → 片区 | 水位、联调指令、灾情协同事实 | 片区防涝上下文 | 联调指令与升级规则 | 联排联调方式 | 联排联调指令 | `MajorOperationalEventCase` | 联调指挥视图 | 中心 Kit + `OperationalCaseKit` | 水文气象、HydraulicModel | A2 剧本步骤 3、5 |
| 5 | 污水提升泵站—污水厂协同 | 泵站 → 管网 → 污水厂 | 提升量、工艺负荷事实 | 厂网协同上下文 | 提升与工艺负荷匹配规则 | 协同调度方式 | 协同调度指令 | `EnvironmentalAnomalyCase` | 厂网协同视图 | `FluidNetworkKit` | PLC/DCS、QMS/LIMS | A2 剧本步骤 5 |
| 6 | 厂站网一体化运行 | 厂 / 站 / 网一体化运行域 | 一体化运行方式与扰动事实 | 一体化运行上下文 | 一体化调度与扰动规则 | 一体化运行方式 | 一体化调度指令 | `UtilityAnomalyCase` | 厂站网总览 | `OperationsCenterKit` + `FluidNetworkKit` + `DynamicOperatingContextKit` | PLC/DCS、HydraulicModel、GIS | A2 剧本步骤 6 |
| 7 | 跨区域调水 / 水网多水源、多闸泵联合调度 | 水源 → 干线 → 闸泵 → 受水区 | 水量分配、联合调度事实 | 水网调水上下文 | 水量分配与闸泵联调规则 | 联合调度方式 | 联合调度指令 | `UtilityShortageCase` | 水网调度视图 | `FluidNetworkKit` + `MultiSiteOperationsKit` | HydraulicModel、水文气象 | A2 剧本步骤 3 |
| 8 | 水库 / 闸坝运行协同 | 水库 → 闸坝 → 下游 | 库水位、下泄与方式事实 | 水库运行上下文 | 下泄约束与安全水位规则 | 水库运行方式 | 运行方式指令 | `MajorOperationalEventCase` | 水库运行视图 | 中心 Kit | 水文气象 | A2 剧本步骤 5 |
| 9 | 水质异常 / 供水事件 | 受影响分区与用户侧 | 水质结果、事件处置事实 | 水质事件上下文 | 水质事件分级与升级规则 | 事件处置方式 | 事件处置指令 | `QualityDeviationCase` | 水质事件视图 | 中心 Kit + `OperationalCaseKit` | QMS/LIMS、监管平台 | A2 剧本步骤 5 |
| 10 | 多站点无人 / 少人值守与中心运行 | 中心 → 站点群 | 站点状态、中心调度事实 | 多站点运行上下文 | 中心 / 站点责任与值守规则 | 中心集中运行方式 | 中心调度指令 | `UtilityAnomalyCase` | 站点群运行视图 | `MultiSiteOperationsKit` + 中心 Kit | PLC/DCS、PHM/EAM | A2 剧本步骤 6 |

**水务硬边界**：Huayan **不替代水力计算、泵站保护、现场闭环控制与专业水质模型**；水力 / 水质 / 水文专业结果一律作为外部权威事实引用（见基线 A3 / A8）。

### 3.3 港口干散货（12 场景，`#2442`）

#### 港口行业基线 · A（A2 / A3 / A5–A9）

| 字段 | 行业基线值 | Canonical anchor |
|---|---|---|
| A2 设备 / 系统 / 对象层级 | 港区运行域 → 码头 / 泊位 / 堆场 / 作业线 → 流程与设备 → 部位；`FlowPath` 为核心拓扑 | 港口 DDG §2 |
| A3 控制与保护边界 | TOS 计划核心、ECS 设备控制与设备安全、堆场 / 路径优化算法全部外部 | 港口 DDG §6、§10 |
| A5 数据源 / 专业模型 / 事实权威 | TOS、ECS/PLC、数字堆场 / 计量、QMS/LIMS、PHM/EAM、环保 / EMS 为外部权威 | 港口 DDG §8 |
| A6 调度 / 任务 / 人工责任 | 中控调度席位统一作业组织；作业线 / 堆场 / 质量 / 检修岗位责任；班制作业交接复用 `DutyAndHandoverKit` | 港口 DDG §1 |
| A7 异常 / 降级 / 恢复 | 扰动 / 停机 / 质量偏差进入 Case 链；流程切换作为正式运行事实进入调度与 Case 链 | 港口 DDG §4、§9 |
| A8 安全 / 法规 / 不可越界责任 | 设备安全控制、法定口岸监管与检验检疫不得转移给 Huayan | 港口 DDG §10、`#2442` |
| A9 现有专业系统与接口边界 | TOS、ECS/PLC、数字堆场 / 计量、QMS/LIMS、PHM/EAM、GIS / 定位 | 港口 DDG §6 |

#### 港口行业基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 行业基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：Huayan 只承载生产运行协同指令；TOS 计划命令与 ECS 控制命令外部 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority / quality | 计划 / 执行 / 质量 / 垛位 / 计量事实一律 `ExternalAuthoritativeFactReference` + 七要素 | 港口 DDG §8、G-D3 |
| B13 Designer configuration | 基于 `DryBulkPortOperationsTemplate` 创建；配置项按 DDG §3 执行 | 港口 DDG §3 |
| B14 Runtime behavior | 生产总览 / 动态流程 / 堆场上下文 / Dispatch / Case / 质量 / 检修 / 计划实绩八类工作流按 DDG §4 | 港口 DDG §4 |
| B16 专业事实七要素保留 | 全部专业事实保留七要素；过期结果不得作为有效执行依据 | G-D3、港口 DDG §8 |
| B17 V1.1–V1.3 Feature trace | V1.1：F01–F18（§7.2）；V1.2 / V1.3 装配口径见 §7.4 矩阵 A3 列 | 本文 §7.3 / §7.4 |

#### 港口场景矩阵 · A（A1 / A4 逐场景）

| # | 场景 | A1 工艺 / 物流 / 能流 | A4 现场状态 / 工况 / 模式 |
|---|---|---|---|
| 1 | 船舶 / 火车到港计划与卸船 / 翻车组织 | 到港 → 泊位 → 作业线的接卸组织流 | 到港计划工况；接卸作业方式 |
| 2 | 卸船机 / 翻车机作业 | 卸船 / 翻车 → 输送的物料流 | 作业进度工况；设备运行方式 |
| 3 | 堆场堆取计划与数字堆场 | 堆场垛位的堆取物流 | 垛位占用工况；堆取作业方式 |
| 4 | 皮带输送路径与流程切换 | 皮带线 → 转接塔的流程物流 | 流程状态工况；流程切换方式 |
| 5 | 堆取料机 / 装船机 / 装车楼协同 | 堆取 / 装船 / 装车的设备协同流 | 协同作业工况；设备运行方式 |
| 6 | 装船 / 装车作业 | 垛位 → 装船 / 装车 → 计量的发货流 | 装载工况；作业方式 |
| 7 | 多货种、防混料与质量 / 批次约束 | 货种 → 批次 → 垛位的质量约束流 | 质量工况；防混料约束方式 |
| 8 | 设备健康、检修窗口与生产计划冲突 | 设备 → 检修窗口 → 作业线 | 健康工况；检修 / 生产冲突方式 |
| 9 | 环保抑尘 / 能耗 / 安全协同 | 抑尘 / 能耗设施的保障流 | 环保 / 能耗工况；保障方式 |
| 10 | 港区生产运行中心与 TOS/ECS/设备控制协同 | 全港区物流与信息流汇聚 | 港区运行方式；班次作业工况 |
| 11 | 生产扰动与 Operational Case | 受影响作业线的重构流 | 扰动工况；处置方式 |
| 12 | 多作业线 / 多码头中心级运行协同 | 多码头物流与信息流协同 | 中心级运行方式；协同工况 |

#### 港口场景矩阵 · B（B1 / B3–B11 / B15 逐场景）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 船舶 / 火车到港计划与卸船 / 翻车组织 | 船 / 车 → 泊位 → 作业线 | 到港计划、作业组织事实 | 泊位作业上下文 | 接卸组织与衔接规则 | 接卸作业方式 | 作业组织指令 | `LogisticsDelayCase` | Plan-vs-Actual View + `DispatchQueue` | `OperationsCenterKit`、`PlanExecutionBridgeKit` | TOS/ECS | A3 剧本步骤 4、6（DDG §9） |
| 2 | 卸船机 / 翻车机作业 | 卸船机 / 翻车机 → 作业 | 作业进度、停机事实 | 设备作业上下文 | 作业进度与停机触发规则 | 设备运行方式 | 作业指令 | `DowntimeCase` | 作业线运行视图 | 中心 Kit + `ContinuousChainKit` | ECS/PLC | A3 剧本步骤 4 |
| 3 | 堆场堆取计划与数字堆场 | 堆场 → 垛位 → 货种 | 垛位占用、堆取任务事实 | 堆场垛位上下文（动态成员 G-D1） | 垛位与堆取计划约束规则 | 堆取作业方式 | 堆取指令 | `QualityDeviationCase` | DynamicAreaRoute / Resource Board | `DynamicOperatingContextKit` + 中心 Kit | DigitalStockyard | A3 剧本步骤 2 |
| 4 | 皮带输送路径与流程切换 | 皮带线 → 转接塔 → 流程 | 流程状态、切换事实 | FlowPath 上下文（动态成员 G-D1） | 流程切换与联锁联动规则 | 流程切换方式 | 流程切换指令 | `DowntimeCase` | 流程运行视图 | `ContinuousChainKit` | PLC/DCS | A3 剧本步骤 2 |
| 5 | 堆取料机 / 装船机 / 装车楼协同 | 堆取料机 / 装船机 / 装车楼 | 协同作业与冲突事实 | 设备协同上下文 | 设备协同与冲突消解规则 | 协同作业方式 | 协同作业指令 | `DowntimeCase` | 设备协同视图 | 中心 Kit + `ContinuousChainKit` | ECS/PLC | A3 剧本步骤 4 |
| 6 | 装船 / 装车作业 | 船 / 车 → 仓 → 计量 | 装载量与计量结果事实 | 发货作业上下文 | 装载与计量校验规则 | 作业方式 | 作业指令 | `QualityDeviationCase` | 装卸作业视图 | 中心 Kit | 计量、QMS/LIMS | A3 剧本步骤 5 |
| 7 | 多货种、防混料与质量 / 批次约束 | 货种 → 批次 → 垛位 | 质量结果、约束事实 | 批次质量上下文 | 防混料与批次隔离规则 | 防混料约束方式 | 防混料约束指令 | `QualityDeviationCase` | 质量批次视图 | 中心 Kit + `OperationalCaseKit` | QMS/LIMS | A3 剧本步骤 5 |
| 8 | 设备健康、检修窗口与生产计划冲突 | 设备 → 检修窗口 → 作业线 | 诊断结果、冲突事实 | 设备健康上下文 | 检修窗口冲突协调规则 | 检修 / 生产方式 | 检修任务指令 | `HealthRiskCase`、`MaintenanceImpactCase` | 检修协同视图 | 中心 Kit + `OperationalCaseKit` | PHM/EAM | A3 剧本步骤 3 |
| 9 | 环保抑尘 / 能耗 / 安全协同 | 抑尘 / 能耗设施 | 环保与能耗结果事实 | 环保能耗上下文 | 环保与能耗约束规则 | 保障方式 | 环保方式指令 | `EnvironmentalAnomalyCase` | 环保能耗视图 | `UtilitiesOperationsKit` | 环保监测、EMS | A3 剧本步骤 3 |
| 10 | 港区生产运行中心与 TOS/ECS/设备控制协同 | 港区运行域 | 综合调度与协同事实 | 港区运行上下文 | 升级时限与责任路由规则 | 港区运行方式 | 生产调度指令 | `ProductionDisruptionCase` | Role-aware Operations Workspace | `OperationsCenterKit` + 全部 V1.1 Kit | TOS/ECS、PLC/DCS | A3 剧本步骤 1–8 |
| 11 | 生产扰动与 Operational Case | 受影响作业线 | 扰动处置闭环事实 | 扰动处置上下文 | 扰动分级与处置规则 | 处置方式 | 处置指令 | `ProductionDisruptionCase` | `CaseWorkspace` | 中心 Kit + `OperationalCaseKit` | TOS/ECS、PHM/EAM | A3 剧本步骤 3 |
| 12 | 多作业线 / 多码头中心级运行协同 | 多码头运行域 | 中心级协同事实 | 多码头协同上下文 | 跨码头协同与优先级规则 | 中心级运行方式 | 中心协同指令 | `MajorOperationalEventCase` | 中心协同视图 | `MultiSiteOperationsKit` + 中心 Kit | TOS/ECS | A3 剧本步骤 6 |

**港口硬边界**：Huayan 默认 **augmentation-first**，不替代成熟 TOS / ECS 与设备安全控制，不做堆场 / 路径优化算法，不管理库存账（见基线 A3 / A8）。
## 4. Track B 逐场景映射

Track B 五个簇提供与 Track A **结构不同**的问题原型，防止用三个同质集控样板冒充跨行业验证。`#2533` 第一阶段解决方案包 B1–B5 与五个簇一一对应。本节沿用第 3.0 节规范化口径：**簇基线表 + 场景矩阵**合并后 A1–A9、B1–B17 无缺项。

**Track B 硬边界**：不替代 MES / APS / WMS / 库存账 / EMS 优化核心；Huayan 只承担现场运行协同层。

### 4.1 非煤矿山（B1，`#2445`）

#### 簇基线 · A（A2 / A3 / A5–A9）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| A2 对象层级 | 矿区运行域 → 坑口 / 采区（地下网络 + 露天采场）→ 系统 → 设备 → 部位；由 `NonCoalMineOperationsTemplate` 定义 | 本文 §6.1、`#2445` |
| A3 控制与保护边界 | 提升机 / 主扇 / 排水泵房等专控与保护、爆破与边坡专业判断外部 | `#2445`、`HY-PROD-ADAPTER-001` Tier C #14 |
| A5 数据源 / 事实权威 | FMS/WMS/WCS/RCS、PHM/EAM、GIS / 定位、安全监测为外部权威 | `HY-PROD-ADAPTER-001` Tier B #7 |
| A6 调度 / 责任 | 矿级调度组织；地下与露天两支运行责任；移动资源任务由调度统一组织 | 本文 §6.2 |
| A7 异常 / 降级 / 恢复 | 停机 / 扰动进入 Case 链；露天与地下降级路径独立 | 本文 §6.2 |
| A8 不可越界 | 爆破、边坡、矿井通风安全专业责任不得转移给 Huayan | `#2445` |
| A9 系统接口 | FMS 车辆调度、定位系统、设备 PLC、安全监测 | `HY-PROD-ADAPTER-001` Tier B #7 |

#### 簇基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：上层运行协同指令；专控命令外部 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority | 定位 / 车辆 / 设备 / 安全事实一律 `ExternalAuthoritativeFactReference` + 七要素 | G-D3 |
| B13 Designer configuration | 基于 `NonCoalMineOperationsTemplate` 创建；移动资源与动态区域映射为核心配置 | `HY-PROD-ASSET-002` §5.2 |
| B14 Runtime behavior | 岗位工作台 / 移动资源调度 / 动态区域 / Case / 交接 / 日志工作流 | `HY-PROD-ASSET-002` §4.1 |
| B16 七要素保留 | 同 G-D3 通用规则 | G-D3 |
| B17 Feature trace | V1.1 F01–F18（§7.2）；V1.2 / V1.3 装配见 §7.4 矩阵 B1 列 | 本文 §7.3 / §7.4 |

#### 场景矩阵 · A（A1 / A4）

| # | 场景 | A1 工艺 / 物流 / 能流 | A4 工况 / 模式 |
|---|---|---|---|
| 1 | 地下采掘 | 采掘 → 装运 → 提升循环 | 采掘循环工况；作业方式 |
| 2 | 提升运输 | 井筒 / 斜坡提升物流 | 提升运行方式；检修工况 |
| 3 | 排水 | 地下涌水 → 泵站 → 排水管网 | 水位工况；启停方式 |
| 4 | 通风 | 井下通风网络能流 | 通风方式；风量工况 |
| 5 | 充填 | 充填料制备 → 管输 → 采空区 | 充填配比工况；充填方式 |
| 6 | 选矿衔接 | 采出矿 → 运输 → 选厂衔接 | 衔接节奏工况；方式 |
| 7 | 露天穿孔爆破 | 穿孔 → 爆破 → 采装循环 | 爆破窗口工况；受限作业方式 |
| 8 | 采装 | 电铲 / 挖掘机采装作业 | 采装进度工况；方式 |
| 9 | 混行运输 | 矿卡混行运输网络 | 运输任务时段；路径方式 |
| 10 | 排土 | 废石运输 → 排土场堆置 | 排土计划工况；方式 |
| 11 | 破碎转运 | 破碎 → 转运 → 储运 | 破碎运行方式；堵塞工况 |

#### 场景矩阵 · B（B1 / B3–B11 / B15）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 地下采掘 | 采掘面 → 设备 → 工序 | 进度、停机事件 | 采掘面上下文 | 循环进度规则 | 作业方式 | 作业协同指令 | `DowntimeCase` | 采掘运行视图 | `NonCoalMineOperationsTemplate` | FMS/WMS、PHM/EAM | Track-B 模板夹具 |
| 2 | 提升运输 | 提升机 → 井筒 → 车场 | 提升状态、任务事件 | 提升系统上下文 | 提升任务编排规则 | 提升方式 | 提升任务指令 | `DowntimeCase` | 提升运行视图 | 同上 | FMS/WMS、PLC | 同上 |
| 3 | 排水 | 泵站 → 水仓 → 管网 | 水位、启停事件 | 泵站上下文 | 水位阈值规则 | 启停方式 | 启停指令 | `UtilityAnomalyCase` | 泵站视图 | 同上 + `UtilitiesOperationsKit` | PLC | 同上 |
| 4 | 通风 | 通风网络 → 风门 | 通风方式、风量事实 | 通风上下文 | 风量规则 | 通风方式 | 方式指令 | `EnvironmentalAnomalyCase` | 通风视图 | 同上 | 安全监测 | 同上 |
| 5 | 充填 | 充填站 → 管路 → 采空区 | 充填进度、配比事实 | 充填上下文 | 配比与管输规则 | 充填方式 | 充填任务指令 | `ProductionDisruptionCase` | 充填视图 | 同上 | PLC、PHM/EAM | 同上 |
| 6 | 选矿衔接 | 采场 → 运输 → 选厂 | 衔接节奏事实 | 厂矿衔接上下文 | 衔接节奏规则 | 衔接方式 | 衔接调度指令 | `ProductionDisruptionCase` | 衔接视图 | 同上 + `ContinuousChainKit` | FMS/WMS、QMS/LIMS | 同上 |
| 7 | 露天穿孔爆破 | 爆区 → 钻机 → 炮孔 | 爆破窗口事件 | 爆区上下文 | 爆破窗口与警戒规则 | 受限作业方式 | 爆破协同指令 | `MajorOperationalEventCase` | 露天作业视图 | 同上 + `MobileOperationsKit` | 爆破专业系统（Tier C） | 同上 |
| 8 | 采装 | 电铲 → 卡车 → 破碎 | 采装进度事件 | 采装作业上下文 | 采装配车规则 | 采装方式 | 采装任务指令 | `ProductionDisruptionCase` | 采装视图 | 同上 + `MobileOperationsKit` | FMS/WMS | 同上 |
| 9 | 混行运输 | 路网 → 车辆 → 卸载点 | 时空占用、任务事件 | 移动资源时空上下文 | 混行安全与路径规则 | 运输方式 | 运输任务指令 | `LogisticsDelayCase` | DynamicAreaRoute / Resource Board | `MobileOperationsKit`、`DynamicOperatingContextKit` | FMS/WMS、GIS/定位 | 同上 |
| 10 | 排土 | 排土场 → 卸载点 | 堆置进度事件 | 排土上下文 | 排土计划规则 | 排土方式 | 排土任务指令 | `ProductionDisruptionCase` | 排土视图 | 同上 | FMS/WMS | 同上 |
| 11 | 破碎转运 | 破碎站 → 转运 → 储运 | 运行方式、堵塞事件 | 破碎上下文 | 破碎负荷与转运规则 | 破碎方式 | 方式指令 | `DowntimeCase` | 破碎视图 | 同上 + `ContinuousChainKit` | PLC | 同上 |

### 4.2 砂石骨料（B2，`#2447`）

#### 簇基线 · A（A2 / A3 / A5–A9）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| A2 对象层级 | 矿山运行域 → 生产线（粗碎 / 中细碎 / 筛分 / 制砂）→ 输送链 → 储运发运；由 `AggregateContinuousProductionTemplate` 定义 | 本文 §6.1、`#2447` |
| A3 控制与保护边界 | 破碎 / 筛分设备专控与保护、联锁外部 | `#2447` |
| A5 数据源 / 事实权威 | PLC/DCS、QMS/LIMS（粒型 / 级配）、销售发运系统为外部权威 | `HY-PROD-ADAPTER-001` Tier A #6 |
| A6 调度 / 责任 | 厂级生产调度；产线班组责任 | 本文 §6.2 |
| A7 异常 / 降级 / 恢复 | 堵塞 / 停机 / 质量偏差进入 Case 链 | 本文 §6.2 |
| A8 不可越界 | 爆破与采矿专业责任、质量判定权威外部 | `#2447` |
| A9 系统接口 | 设备 PLC、质量检测、发运 / 销售系统 | `HY-PROD-ADAPTER-001` Tier A #6 |

#### 簇基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：生产运行组织指令；设备专控命令外部 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority | 质量 / 设备 / 发运事实 + 七要素 | G-D3 |
| B13 Designer configuration | 基于 `AggregateContinuousProductionTemplate` 创建；连续链拓扑为核心配置 | `HY-PROD-ASSET-002` §5.2 |
| B14 Runtime behavior | 连续链运行 / 停机 Case / 质量 Case / 日志台账工作流 | `HY-PROD-ASSET-002` §4.1 |
| B16 七要素保留 | 同 G-D3 通用规则 | G-D3 |
| B17 Feature trace | V1.1 F01–F18（§7.2）；V1.2 / V1.3 装配见 §7.4 矩阵 B2 列 | 本文 §7.3 / §7.4 |

#### 场景矩阵 · A（A1 / A4）

| # | 场景 | A1 工艺 / 物流 / 能流 | A4 工况 / 模式 |
|---|---|---|---|
| 1 | 原料接收 | 采矿来料 → 受料仓 | 来料节奏工况；受料方式 |
| 2 | 粗碎 | 受料仓 → 粗碎机 | 负荷工况；运行 / 检修方式 |
| 3 | 中细碎 | 粗碎 → 中细碎 → 循环返料 | 负荷与级配工况；方式 |
| 4 | 筛分 | 筛分 → 分级料流 | 筛分工况；方式 |
| 5 | 制砂 | 制砂机 → 级配调整 | 粒型工况；制砂方式 |
| 6 | 长距离输送 | 输送链 → 储运系统 | 连续输送工况；分段方式 |
| 7 | 缓冲仓 | 缓冲仓 → 出料 | 仓容工况；出料方式 |
| 8 | 装车发运 | 成品仓 → 装车 → 发运 | 发运计划工况；装车方式 |
| 9 | 质量 / 粒型偏差 | 质量流与纠正流 | 质量工况；纠正方式 |

#### 场景矩阵 · B（B1 / B3–B11 / B15）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 原料接收 | 来料点 → 受料仓 | 来料节奏事实 | 受料上下文 | 来料与库存联动规则 | 受料方式 | 受料组织指令 | `ProductionDisruptionCase` | 连续链总览 | `AggregateContinuousProductionTemplate` + `ContinuousChainKit` | PLC/DCS | Track-B 模板夹具 |
| 2 | 粗碎 | 受料仓 → 粗碎机 | 负荷、停机事件 | 粗碎上下文 | 负荷与堵塞规则 | 运行 / 检修方式 | 方式指令 | `DowntimeCase` | 产线视图 | 同上 | PLC/DCS | 同上 |
| 3 | 中细碎 | 中细碎 → 循环返料 | 负荷、级配事实 | 中细碎上下文 | 级配均衡规则 | 运行方式 | 方式指令 | `DowntimeCase` | 产线视图 | 同上 | PLC/DCS | 同上 |
| 4 | 筛分 | 筛分机组 | 筛分效率事实 | 筛分上下文 | 筛网更换与效率规则 | 运行方式 | 方式指令 | `DowntimeCase` | 产线视图 | 同上 | PLC/DCS | 同上 |
| 5 | 制砂 | 制砂机组 | 粒型结果事实 | 制砂上下文 | 粒型达标规则 | 制砂方式 | 方式指令 | `QualityDeviationCase` | 质量视图 | 同上 | PLC/DCS、QMS/LIMS | 同上 |
| 6 | 长距离输送 | 输送链（多级皮带） | 流量、停机事件 | 输送链上下文 | 煤流式均衡与联锁规则 | 连续 / 分段方式 | 方式指令 | `DowntimeCase` | 输送链视图 | 同上 | PLC/DCS | 同上 |
| 7 | 缓冲仓 | 缓冲仓组 | 仓容、料位事实 | 缓冲上下文 | 仓容上下限规则 | 出料方式 | 方式指令 | `ProductionDisruptionCase` | 缓冲视图 | 同上 | PLC/DCS | 同上 |
| 8 | 装车发运 | 成品仓 → 装车楼 | 发运量、排队事实 | 发运上下文 | 发运计划与排队规则 | 装车方式 | 发运任务指令 | `LogisticsDelayCase` | 发运视图 | 同上 | PLC/DCS、销售系统 | 同上 |
| 9 | 质量 / 粒型偏差 | 质量检测点 → 纠正路径 | 质量、粒型偏差事件 | 质量上下文 | 级配 / 粒型阈值规则 | 纠正方式 | 纠正指令 | `QualityDeviationCase` | `CaseWorkspace` | 同上 + `OperationalCaseKit` | QMS/LIMS | 同上 |

### 4.3 工业综合公辅（B3，`#2448`）

#### 簇基线 · A（A2 / A3 / A5–A9）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| A2 对象层级 | 园区运行域 → 能源站 / 管网 → 机组 / 回路 → 设备；由 `IntegratedUtilitiesOperationsTemplate` 定义 | 本文 §6.1、`#2448` |
| A3 控制与保护边界 | 供配电保护、锅炉 / 压缩机专控、微电网控制策略外部 | `#2448` |
| A5 数据源 / 事实权威 | EMS/Microgrid/BMS、PLC/DCS、化验与计量为外部权威 | `HY-PROD-ADAPTER-001` Tier B #8 |
| A6 调度 / 责任 | 动力（公辅）调度；站所值守责任；园区多站点中心协同 | 本文 §6.2 |
| A7 异常 / 降级 / 恢复 | 供给短缺 / 里程碑异常进入 Case 链；多能流互济降级 | 本文 §6.2 |
| A8 不可越界 | 电网调度权威、特种设备安全专业责任外部 | `#2448` |
| A9 系统接口 | EMS/BMS、站控 PLC、计量、化验 | `HY-PROD-ADAPTER-001` Tier B #8 |

#### 簇基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：供给与需求协同指令；保护与控制策略命令外部 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority | 能流 / 优化建议 / 计量事实 + 七要素 | G-D3 |
| B13 Designer configuration | 基于 `IntegratedUtilitiesOperationsTemplate` 创建；多能流网络拓扑为核心配置 | `HY-PROD-ASSET-002` §5.2 |
| B14 Runtime behavior | 多能流总览 / 供需协同 / Case / 日志工作流 | `HY-PROD-ASSET-002` §4.1 |
| B16 七要素保留 | 同 G-D3 通用规则 | G-D3 |
| B17 Feature trace | V1.1 F01–F18（§7.2）；V1.2 / V1.3 装配见 §7.4 矩阵 B3 列 | 本文 §7.3 / §7.4 |

#### 场景矩阵 · A（A1 / A4）

| # | 场景 | A1 工艺 / 物流 / 能流 | A4 工况 / 模式 |
|---|---|---|---|
| 1 | 供配电 | 电源 → 变配电 → 负荷电能流 | 运行 / 检修 / 倒闸方式；负荷工况 |
| 2 | 微电网 / 储能 | 分布式电源 → 储能 → 负荷 | 削峰填谷工况；并 / 离网方式 |
| 3 | 空压 | 压缩机站 → 管网 → 用户 | 压力工况；加载 / 卸载方式 |
| 4 | 蒸汽 | 锅炉 → 分汽缸 → 用户 | 汽压工况；并炉 / 检修方式 |
| 5 | 冷冻 | 冷冻站 → 管网 → 用户 | 冷负荷工况；台数控制方式 |
| 6 | 水系统 | 供水 / 循环水 / 回用管网 | 水量水质工况；供给方式 |
| 7 | 工业气体 | 制气站 → 管网 → 用户 | 产供平衡工况；供给方式 |
| 8 | 园区多站点 | 多站点 → 园区中心的能流信息流 | 中心协同方式；站点自治工况 |

#### 场景矩阵 · B（B1 / B3–B11 / B15）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 供配电 | 变电所 → 回路 → 负荷 | 供电方式、负荷事件 | 供配电上下文 | 倒闸与负荷约束规则 | 运行 / 检修方式 | 倒闸与方式指令 | `UtilityShortageCase` | 能源总览 | `IntegratedUtilitiesOperationsTemplate` + `UtilitiesOperationsKit` | EMS/BMS、PLC | Track-B 模板夹具 |
| 2 | 微电网 / 储能 | 电源 → 储能 → 负荷 | 储能 SOC、优化建议事实 | 微电网上下文 | 削峰填谷与互济规则 | 并 / 离网方式 | 协同指令 | `UtilityShortageCase` | 微电网视图 | 同上 | EMS/Microgrid/BMS | 同上 |
| 3 | 空压 | 压缩机 → 管网 → 用户 | 压力、供给事实 | 空压上下文 | 压力带与加载规则 | 加载 / 卸载方式 | 方式指令 | `UtilityAnomalyCase` | 空压视图 | 同上 | PLC、EMS | 同上 |
| 4 | 蒸汽 | 锅炉 → 分汽缸 → 用户 | 汽压、汽量事实 | 蒸汽上下文 | 汽压与并炉规则 | 并炉 / 检修方式 | 方式指令 | `UtilityAnomalyCase` | 蒸汽视图 | 同上 | PLC、EMS | 同上 |
| 5 | 冷冻 | 冷冻站 → 管网 → 用户 | 冷负荷、机组状态事实 | 冷冻上下文 | 台数与水温规则 | 台数控制方式 | 方式指令 | `UtilityAnomalyCase` | 冷冻视图 | 同上 | PLC、EMS | 同上 |
| 6 | 水系统 | 供水 / 循环 / 回用管网 | 水量水质事实 | 水系统上下文 | 水量平衡与回用规则 | 供给方式 | 方式指令 | `UtilityAnomalyCase` | 水系统视图 | 同上 + `FluidNetworkKit` | PLC、化验 | 同上 |
| 7 | 工业气体 | 制气站 → 管网 → 用户 | 产供平衡事实 | 气体供需上下文 | 产供平衡规则 | 供给方式 | 方式指令 | `UtilityShortageCase` | 气体视图 | 同上 | PLC、EMS | 同上 |
| 8 | 园区多站点 | 站点群 → 园区中心 | 站点状态、中心协同事实 | 园区多站点上下文 | 中心 / 站点责任规则 | 中心协同方式 | 中心协同指令 | `UtilityAnomalyCase` | 多站点视图 | 同上 + `MultiSiteOperationsKit` | EMS、PLC | 同上 |

### 4.4 Operational Case 横向（B4，`#2449`）

#### 簇基线 · A（A2 / A3 / A5–A9）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| A2 对象层级 | 以 Case 为中心：事件源对象 → 责任岗位 → 响应计划 → 任务 / 资源；由 `OperationalCaseValidationTemplateSet` 定义 | 本文 §6.1、`#2449` |
| A3 控制与保护边界 | 各行业原专业边界不变；Case 不进入控制链 | `#2449` |
| A5 数据源 / 事实权威 | PHM/EAM、QMS/LIMS、专业风险结果为事件源外部权威 | `HY-PROD-ADAPTER-001` Tier A #2/#6 |
| A6 调度 / 责任 | Case 责任路由与升级；响应计划任务责任 | 本文 §6.2 |
| A7 异常 / 降级 / 恢复 | 即 Case 本体：缓解 ≠ 关闭，验证留痕 | `#2474`、`#2449` |
| A8 不可越界 | 行业专业判定与安全责任随事件源行业外部 | `#2449` |
| A9 系统接口 | 事件源专业系统（随行业） | `HY-PROD-ADAPTER-001` §6 矩阵 |

#### 簇基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：Case 内响应任务指令；不签发控制命令 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority | 事件源专业事实 + 七要素 | G-D3 |
| B13 Designer configuration | 基于 `OperationalCaseValidationTemplateSet` 创建；Case 模板与责任路由为核心配置 | `HY-PROD-ASSET-002` §5.2 |
| B14 Runtime behavior | Case 全生命周期工作流（创建 → 分诊 → 响应 → 缓解 → 验证 → 关闭复盘） | `#2475` DDG-05 |
| B16 七要素保留 | 事件证据 + 七要素 | G-D3 |
| B17 Feature trace | V1.1 Case 族 F13–F18（§7.2）为必需，运行组织类 r（§7.4 矩阵 B4 列） | 本文 §7.3 / §7.4 |

#### 场景矩阵 · A（A1 / A4）

| # | 场景 | A1 事件流 | A4 工况 / 模式 |
|---|---|---|---|
| 1 | 设备健康风险 | 诊断结果 → 风险评估 → 处置 | 健康劣化工况；预防性方式 |
| 2 | 计划外停机 | 停机事件 → 影响评估 → 恢复 | 停机工况；恢复方式 |
| 3 | 生产扰动 | 扰动事件 → 协同处置 | 扰动工况；协同方式 |
| 4 | 质量偏差 | 偏差结果 → 隔离纠正 | 偏差工况；隔离方式 |
| 5 | 环境 / 能源异常 | 异常监测 → 处置 | 异常工况；限产方式 |
| 6 | 重大运行事件 | 事件升级 → 指挥处置 | 重大事件工况；应急方式 |
| 7 | 人工发现 | 人工上报 → 分诊处置 | 任意工况；上报方式 |

#### 场景矩阵 · B（B1 / B3–B11 / B15）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 设备健康风险 | 设备 → 部位 → Case | 健康诊断、风险分级事件 | 设备健康上下文 | 风险分级与路由规则 | 预防性方式 | 响应任务指令 | `HealthRiskCase` | `CaseWorkspace` | `OperationalCaseKit` + `OperationalCaseValidationTemplateSet` | PHM/EAM | DDG-05 夹具（`#2481`） |
| 2 | 计划外停机 | 设备 → 受影响产线 | 停机、恢复事件 | 停机上下文 | 停机分级与恢复规则 | 恢复方式 | 响应任务指令 | `DowntimeCase` | `CaseQueue` | 同上 | PHM/EAM、PLC | 同上 |
| 3 | 生产扰动 | 受影响运行域 | 扰动事件 | 扰动上下文 | 扰动分级规则 | 协同方式 | 协同指令 | `ProductionDisruptionCase` | `CaseWorkspace` | 同上 | 随事件源行业 | 同上 |
| 4 | 质量偏差 | 批次 → 隔离路径 | 偏差、隔离事件 | 质量上下文 | 偏差阈值与隔离规则 | 隔离方式 | 隔离纠正指令 | `QualityDeviationCase` | `CaseWorkspace` | 同上 | QMS/LIMS | 同上 |
| 5 | 环境 / 能源异常 | 监测点 → 处置路径 | 异常监测事件 | 环能上下文 | 限产与处置规则 | 限产方式 | 处置指令 | `EnvironmentalAnomalyCase` | `CaseWorkspace` | 同上 | 环保监测、EMS | 同上 |
| 6 | 重大运行事件 | 受影响运行域 | 升级、指挥事件 | 应急上下文 | 重大事件升级规则 | 应急方式 | 指挥协同指令 | `MajorOperationalEventCase` | `CaseWorkspace` | 同上 | 随事件源行业 | 同上 |
| 7 | 人工发现 | 上报人 → 分诊 → Case | 上报、分诊事件 | 上报上下文 | 上报受理与分诊规则 | 上报方式 | 响应任务指令 | 全部 10 类模板 | `CaseQueue` | 同上 | 无（人工事件源） | 同上 |

### 4.5 离散制造（B5，`#2450`）

#### 簇基线 · A（A2 / A3 / A5–A9）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| A2 对象层级 | 工厂运行域 → 车间 → 产线 → 工位 → 设备；批次 / 序列贯穿；由 `DiscreteOperationsCoordinationTemplate` 定义 | 本文 §6.1、`#2450` |
| A3 控制与保护边界 | 设备专控、AGV 调度核心（WCS/RCS）外部 | `#2450` |
| A5 数据源 / 事实权威 | MES/MOM/APS、QMS、WMS/WCS/RCS 为外部权威 | `HY-PROD-ADAPTER-001` Tier B #9/#7 |
| A6 调度 / 责任 | 车间运行组织；工位与线边责任；序列执行责任在班组 | 本文 §6.2 |
| A7 异常 / 降级 / 恢复 | 计划扰动 / 质量 / 返工进入 Case 链 | 本文 §6.2 |
| A8 不可越界 | APS 排产核心、MES 执行核心、质量判定权威外部 | `#2450` |
| A9 系统接口 | MES/MOM/APS、QMS、WMS/WCS/RCS、设备 PLC | `HY-PROD-ADAPTER-001` Tier B #9 |

#### 簇基线 · B（B2 / B12 / B13 / B14 / B16 / B17）

| 字段 | 簇基线值 | Canonical anchor |
|---|---|---|
| B2 Capability / Command boundary | G-D2：现场运行协同指令；排产与调度核心命令外部 | `HY-PROD-DESIGN-001` G-D2 |
| B12 SourceReference / authority | 工单 / 序列 / 质量 / 物流事实 + 七要素 | G-D3 |
| B13 Designer configuration | 基于 `DiscreteOperationsCoordinationTemplate` 创建；工位 / 线边拓扑与序列上下文为核心配置 | `HY-PROD-ASSET-002` §5.2 |
| B14 Runtime behavior | 工位产线视图 / 线边物流 / Case / 交接 / 日志工作流 | `HY-PROD-ASSET-002` §4.1 |
| B16 七要素保留 | 同 G-D3 通用规则 | G-D3 |
| B17 Feature trace | V1.1 F01–F18（§7.2）；V1.2 / V1.3 装配见 §7.4 矩阵 B5 列 | 本文 §7.3 / §7.4 |

#### 场景矩阵 · A（A1 / A4）

| # | 场景 | A1 工艺 / 物流 / 能流 | A4 工况 / 模式 |
|---|---|---|---|
| 1 | 计划扰动 | 计划变更 → 序列重排 → 执行 | 扰动工况；重排方式 |
| 2 | 工位 / 产线运行 | 工序流转 + 物料配送 | 节拍工况；运行 / 换型方式 |
| 3 | 设备可用性 | 设备状态 → 产能影响 | 可用性工况；检修方式 |
| 4 | 线边物流 / AGV | 线边补给物流网络 | 补给时段；配送方式 |
| 5 | 换型批次 | 换型 → 批次切换流 | 换型工况；批次方式 |
| 6 | 质量偏差 | 检测 → 隔离纠正流 | 偏差工况；隔离方式 |
| 7 | 返工隔离 | 隔离 → 返工 → 再检 | 返工工况；隔离方式 |

#### 场景矩阵 · B（B1 / B3–B11 / B15）

| # | 场景 | B1 对象 / 拓扑 | B3 状态 / 事件 | B4 上下文 | B5 规则 | B6 模式 | B7 Dispatch | B8 Case | B9 页面 | B10 Kit / Template | B11 契约 | B15 验收锚 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 计划扰动 | 工单 → 产线 → 序列 | 扰动、重排事件 | 计划执行上下文 | 扰动响应与重排规则 | 重排方式 | 协同指令 | `ProductionDisruptionCase` | Plan-vs-Actual View | `DiscreteOperationsCoordinationTemplate` | MES/MOM/APS | Track-B 模板夹具 |
| 2 | 工位 / 产线运行 | 工位 → 设备 → 工序 | 节拍、工序状态事实 | 工位上下文 | 节拍与工序衔接规则 | 运行 / 换型方式 | 工序协同指令 | `ProductionDisruptionCase` | 产线运行视图 | 同上 | MES/MOM、PLC | 同上 |
| 3 | 设备可用性 | 设备 → 部位 → 产线 | 可用性、停机事件 | 设备上下文 | 可用性与检修规则 | 检修方式 | 检修任务指令 | `DowntimeCase`、`HealthRiskCase` | 设备视图 | 同上 + `OperationalCaseKit` | PHM/EAM | 同上 |
| 4 | 线边物流 / AGV | 库位 → AGV → 工位 | 配送任务、时空占用事件 | 线边物流上下文 | 补给触发与路径规则 | 配送方式 | 配送任务指令 | `LogisticsDelayCase` | DynamicAreaRoute / Resource Board | 同上 + `MobileOperationsKit` | WMS/WCS/RCS | 同上 |
| 5 | 换型批次 | 产线 → 批次 → 工装 | 换型进度、批次事实 | 换型上下文 | 换型时序与批次隔离规则 | 换型方式 | 换型协同指令 | `ProductionDisruptionCase` | 产线视图 | 同上 | MES/MOM | 同上 |
| 6 | 质量偏差 | 检测点 → 批次 | 偏差事件 | 质量上下文 | 偏差阈值与放行规则 | 隔离方式 | 隔离纠正指令 | `QualityDeviationCase` | `CaseWorkspace` | 同上 + `OperationalCaseKit` | QMS | 同上 |
| 7 | 返工隔离 | 隔离区 → 返工工位 | 返工、再检事件 | 返工上下文 | 返工路径与再检规则 | 返工方式 | 返工任务指令 | `QualityDeviationCase` | `CaseWorkspace` | 同上 | QMS | 同上 |

**Track B 目的**：提供与 Track A **结构不同**的问题原型，防止用三个同质集控样板冒充跨行业验证。本节基线表与场景矩阵的合并恢复口径与第 3.0 节一致。
## 5. Expansion / Ecosystem Solution-entry 映射

| # | 行业场景簇 | 进入切口 | 依赖的主要资产 | 依赖的主要专业契约 | 不可越界 | 进入结论 |
|---|---|---|---|---|---|---|
| 9 | 油气 / 燃气 / 供热 | 上层运行协同、Case、多站点与专业系统融合 | 通用运行中心、`MultiSiteOperationsKit`、管网类资产 | 管输 / 热网模型（Tier C） | 油气 DCS/SIS/SCADA、管道安全、燃气泄漏切断、供热专业调度 | Solution-entry 成立，需 Tier C 契约 |
| 10 | 集装箱 / 物流仓储 / 多式联运 | TOS / WMS / WCS / RCS 之上的现场运行协同 | `MobileOperationsKit`、`PlanExecutionBridgeKit` | FMS/WMS/WCS/RCS（Tier B） | TOS / WMS 核心、堆场与 AGV 核心优化、库存账 | Solution-entry 成立，依赖 Tier B 契约 |
| 11 | 水泥 / 玻璃 | 跨系统运行协同与热工连续过程差异管理 | `ContinuousChainKit`、连续生产资产 | DCS/APC、LIMS、MES | 窑炉工艺优化、APC、质量判定 | Solution-entry 成立，与砂石长链高度复用 |
| 12 | 钢铁 / 有色 / 石化 / 造纸 | 跨工序、跨专业与多基地运行协同 | `MultiSiteOperationsKit`、`DynamicOperatingContextKit` | DCS/SIS/APC/MES/LIMS/EMS | DCS/SIS、APC、MES 执行、LIMS 判定 | Solution-entry 成立，替换摩擦高 |
| 13 | 环保 / 资源循环 | 生产运行、物流任务、异常闭环与多站点协同 | 通用运行中心、Case 资产 | 监管 / 联单平台（Tier C）、CEMS | 排放监测、危废合规台账与转移联单、焚烧 DCS/SIS | Solution-entry 成立，合规权威不可越界 |

**Expansion 口径**：只判断"是否具备进入 Huayan 的产品切口"，不承诺成熟度、优先级或交付时间。

## 6. 跨行业复用清单

### 6.1 对象与关系复用

- 运行域 / 区域 / 路径 / 资源成员关系：跨全部 13 簇复用，受 **G-D1** 约束，成员关系可动态变化。
- 设备 / 部位 / 检修窗口：跨 Track A 与 Track B 复用，行业差异只体现在 Asset 字段。
- 网络（管网 / 能流 / 输送路径）：供水、排水、港口流程、公辅、油气与供热复用同一网络对象语义。

### 6.2 规则与模式复用

- 运行模式与模式切换：全部簇复用，行业模式集合由 Asset 定义。
- 责任接替与交接：全部簇复用，班次与班制差异由 Asset 定义。
- 调度指令生命周期：全部簇复用，专业执行映射差异由 Adapter / Plugin 承接。

### 6.3 页面与工作区复用

Role-aware Operations Workspace、`CurrentDutyBar`、`DispatchQueue/Detail/Timeline`、`CaseQueue/Workspace/Timeline`、`HandoverWorkspace`、`OperationsLogTimeline`、`ShiftLedgerView`、`SourceAuthorityBadge`、`FreshnessQualityIndicator` 跨全部簇复用；行业页面组合差异由 Asset 定义。

### 6.4 Kit 与 Adapter 复用

14 个跨行业参考资产候选见 [Huayan 行业 Asset 产品基线](Huayan行业Asset产品基线.md)（`HY-PROD-ASSET-002`）；Adapter / Plugin 契约见 [Huayan Professional Adapter/Plugin 产品约束](HuayanProfessionalAdapterPlugin产品约束.md)（`HY-PROD-ADAPTER-001`）。

**复用判据**：若某行业需要克隆通用 Kit 代码才能完成，则该能力尚未完成资产品化，按 Asset Gap 处理。

## 7. 技术特征 → 60 Feature 追踪矩阵

### 7.1 60 Feature 基线的构成与实体状态

`#2533` 定义第一阶段 8 个解决方案包 × **V1.1 / V1.2 / V1.3 共 60 个 Feature** 的产品装配矩阵。60 个 Feature **全部为 Owner 已创建的正式实体**，构成与实体区间如下：

| 版本 | Feature 数 | 实体区间 | 版本主题（`#2413`） | Authority |
|---|---|---|---|---|
| V1.1.0.0 | 18 | `#2457`–`#2474` | 运行责任、调度闭环与 Operational Case | `#2456`、`#2475` DDG-00~06 全 PASS |
| V1.2.0.0 | 19 | `#2490`–`#2508` | 运行模式与受控执行协同（FR = 4） | `#2413`、`#2533` |
| V1.3.0.0 | 23 | `#2510`–`#2532` | 多站点集中运行与专业系统协同（FR = 5） | `#2413`、`#2533` |
| **合计** | **60** | — | — | `#2533` |

**约束**：`#2412` 明令禁止创建或改写正式 V1.1 / V1.2 / V1.3 产品版本与 FR 实体。因此本文**只引用既有 Feature 实体**——不新增实体、不改写编号、不重新划分版本边界；V1.1 的 18 个见第 7.2 节，V1.2 / V1.3 的 42 个见第 7.3 节，8 个解决方案包对 60 个 Feature 的装配口径见第 7.4 节。
### 7.2 V1.1 18 Feature 追踪（18/18）

| # | Feature | Issue | 主要承接的技术特征 | 复用行业簇 | 验收夹具 |
|---|---|---|---|---|---|
| 1 | 运行岗位与席位定义 | `#2457` | A2、A6 | 全部 13 簇 | 煤矿调度席位、水务中心、港口多作业线 |
| 2 | 当班绑定与运行责任范围 | `#2458` | A6、A8 | 全部 13 簇 | 动态责任范围（G-D1） |
| 3 | 责任接替、临时替岗与责任时间线 | `#2459` | A6 | 全部 13 簇 | 席位移交与临时替岗 |
| 4 | 班次运行快照 | `#2460` | A4、A7 | 全部 13 簇 | 不可变投影证据 |
| 5 | 交接包与未结事项自动聚合 | `#2461` | A7 | 全部 13 簇 | 未结 Case / Dispatch 聚合 |
| 6 | 交接确认、拒绝补充与责任切换 | `#2462` | A6、A8 | 全部 13 簇 | 拒绝与延迟交接可追溯 |
| 7 | 调度指令模板与实例 | `#2463` | A6 | 全部 13 簇 | 定义 / 实例分离 |
| 8 | 调度指令接受、拒绝、撤销与过期 | `#2464` | A7 | 全部 13 簇 | 过期指令不得继续执行 |
| 9 | 调度指令到业务任务与专业系统执行映射 | `#2465` | A9 | 全部 13 簇 | FMS / TOS / 水网 / MES 映射 |
| 10 | 调度执行反馈、完成确认与责任时间线 | `#2466` | A6、A7 | 全部 13 簇 | 执行者反馈 ≠ 发令者确认 |
| 11 | 自动运行日志事实投影 | `#2467` | A4、A7 | 全部 13 簇 | Projection 不拥有源事实 |
| 12 | 人工调度记录、补充说明与签认 | `#2468` | A6、A8 | 全部 13 簇 | 不可无痕覆盖 |
| 13 | 班次台账、归档与事实溯源 | `#2469` | A7、A8 | 全部 13 簇 | 台账可跳回源时间线 |
| 14 | Operational Case 创建、来源与影响范围 | `#2470` | A7、A5 | 全部 13 簇 | 多来源 Case 创建 |
| 15 | Operational Case 分诊、责任认领与升级 | `#2471` | A6、A8 | 全部 13 簇 | 责任路由与升级时限 |
| 16 | Operational Case 响应计划与任务资源指令关联 | `#2472` | A6、A9 | 全部 13 簇 | 只关联不复制状态 |
| 17 | Operational Case 缓解、验证、关闭与复盘 | `#2473` | A7、A8 | 全部 13 簇 | 缓解 ≠ 关闭，验证留痕 |
| 18 | Operational Case 模板与行业扩展 | `#2474` | A8 | 全部 13 簇 | Template 只扩行业字段 |

### 7.3 V1.2 / V1.3 追踪（42 Feature，`#2490`–`#2508`、`#2510`–`#2532`）

V1.2 / V1.3 的 42 个 Feature 均为 Owner 已创建的正式实体，本文按 FR 组逐条引用其 canonical 实体与名称，不新增、不改写、不重新划分版本边界。

#### 7.3.1 V1.2.0.0 — 运行模式与受控执行协同（19，`#2490`–`#2508`）

| Feature 实体 | 名称 | FR 组 |
|---|---|---|
| `#2490` | 运行模式定义与适用范围 | V1.2.1 运行模式 |
| `#2491` | 运行模式层级、组合与作用域一致性 | V1.2.1 运行模式 |
| `#2492` | 模式进入退出资格与条件评估 | V1.2.1 运行模式 |
| `#2493` | 运行模式切换请求与生命周期 | V1.2.1 运行模式 |
| `#2494` | 当前模式事实、切换历史与模式版本 | V1.2.1 运行模式 |
| `#2495` | 现场执行绑定定义 | V1.2.2 现场执行绑定 |
| `#2496` | 现场执行上下文快照 | V1.2.2 现场执行绑定 |
| `#2497` | 业务任务到对象能力与受控执行关联 | V1.2.2 现场执行绑定 |
| `#2498` | 现场执行进度、实际结果与差异追踪 | V1.2.2 现场执行绑定 |
| `#2499` | 受控执行许可契约定义 | V1.2.3 受控执行许可 |
| `#2500` | 上层运行控制请求实例 | V1.2.3 受控执行许可 |
| `#2501` | 现场许可、拒绝与权威来源 | V1.2.3 受控执行许可 |
| `#2502` | 执行受理、执行状态与结果关联 | V1.2.3 受控执行许可 |
| `#2503` | 超时取消、结果未知与非幂等重试保护 | V1.2.3 受控执行许可 |
| `#2504` | 模式约束与运行协调上下文 | V1.2.4 降级与恢复 |
| `#2505` | 资源冲突与模式约束事实关联 | V1.2.4 降级与恢复 |
| `#2506` | 降级运行模式与受控切换 | V1.2.4 降级与恢复 |
| `#2507` | 人工接管与受控介入 | V1.2.4 降级与恢复 |
| `#2508` | 恢复条件、恢复验证与模式时间线 | V1.2.4 降级与恢复 |

#### 7.3.2 V1.3.0.0 — 多站点集中运行与专业系统协同（23，`#2510`–`#2532`）

| Feature 实体 | 名称 | FR 组 |
|---|---|---|
| `#2510` | 运行域、站点与区域定义 | V1.3.1 多站点运行域 |
| `#2511` | Runtime 与站点成员关系及业务归属 | V1.3.1 多站点运行域 |
| `#2512` | 中心与本地运行责任及角色边界 | V1.3.1 多站点运行域 |
| `#2513` | 运行域状态、站点可用性与中心业务视图 | V1.3.1 多站点运行域 |
| `#2514` | 跨站点协同任务定义与目标分解 | V1.3.2 跨站点协同 |
| `#2515` | 中心协同指令下发与站点接受拒绝 | V1.3.2 跨站点协同 |
| `#2516` | 跨站优先级、约束与协调关系 | V1.3.2 跨站点协同 |
| `#2517` | 多站反馈聚合、部分完成与中心时间线 | V1.3.2 跨站点协同 |
| `#2518` | 中心连接状态与本地自治策略 | V1.3.3 断链自治与恢复 |
| `#2519` | 中心命令有效性、冻结与过期 | V1.3.3 断链自治与恢复 |
| `#2520` | 本地运行事实缓冲与同步队列 | V1.3.3 断链自治与恢复 |
| `#2521` | 重连同步、差异检测与事实对账 | V1.3.3 断链自治与恢复 |
| `#2522` | 冲突处置、恢复确认与恢复时间线 | V1.3.3 断链自治与恢复 |
| `#2523` | Professional Context Envelope 与 Capability 描述 | V1.3.4 专业系统协同 |
| `#2524` | Professional Task Request 与接受拒绝契约 | V1.3.4 专业系统协同 |
| `#2525` | Professional Result、Recommendation 与 Diagnosis 契约 | V1.3.4 专业系统协同 |
| `#2526` | 专业协同关联、来源版本与质量语义 | V1.3.4 专业系统协同 |
| `#2527` | Adapter/Plugin Binding 与 vendor-neutral Mapping | V1.3.4 专业系统协同 |
| `#2528` | 外部生产计划引用与版本事实 | V1.3.5 计划执行桥 |
| `#2529` | 计划项到调度与业务任务的受控分解 | V1.3.5 计划执行桥 |
| `#2530` | 计划变更、取消与现场执行影响对账 | V1.3.5 计划执行桥 |
| `#2531` | 实际完成、偏差与原因归因 | V1.3.5 计划执行桥 |
| `#2532` | 上游实绩回传、闭环状态与时间线 | V1.3.5 计划执行桥 |

### 7.4 8 解决方案包 × 60 Feature 装配矩阵（`#2533`）

装配标记：**R** = required（该方案包必需）、**r** = recommended（推荐装配）、**–** = not needed（该版本不进入）。本矩阵是 `#2533` 要求的装配关系恢复载体；Feature 实体与名称见 §7.2 / §7.3，本文不改写任何实体语义。

| Feature | 实体 | A1 煤矿 | A2 水务 | A3 港口 | B1 非煤 | B2 骨料 | B3 公辅 | B4 Case 横向 | B5 离散 |
|---|---|---|---|---|---|---|---|---|---|
| F01–F18（V1.1 逐条见 §7.2） | `#2457`–`#2474` | R | R | R | R | R | R | Case 相关 R，其余 r | R |
| 运行模式定义与适用范围 | `#2490` | R | R | R | R | r | R | – | R |
| 运行模式层级、组合与作用域一致性 | `#2491` | R | R | R | R | r | R | – | R |
| 模式进入退出资格与条件评估 | `#2492` | R | R | R | R | r | R | – | R |
| 运行模式切换请求与生命周期 | `#2493` | R | R | R | R | r | R | – | R |
| 当前模式事实、切换历史与模式版本 | `#2494` | R | R | R | R | r | R | – | R |
| 现场执行绑定定义 | `#2495` | R | R | R | R | R | R | – | R |
| 现场执行上下文快照 | `#2496` | R | R | R | R | R | R | – | R |
| 业务任务到对象能力与受控执行关联 | `#2497` | R | R | R | R | R | R | r | R |
| 现场执行进度、实际结果与差异追踪 | `#2498` | R | R | R | R | R | R | r | R |
| 受控执行许可契约定义 | `#2499` | R | R | R | R | R | R | r | R |
| 上层运行控制请求实例 | `#2500` | R | R | R | R | R | R | r | R |
| 现场许可、拒绝与权威来源 | `#2501` | R | R | R | R | R | R | r | R |
| 执行受理、执行状态与结果关联 | `#2502` | R | R | R | R | R | R | r | R |
| 超时取消、结果未知与非幂等重试保护 | `#2503` | R | R | R | R | R | R | r | R |
| 模式约束与运行协调上下文 | `#2504` | R | R | R | R | r | R | r | r |
| 资源冲突与模式约束事实关联 | `#2505` | R | R | R | R | r | R | r | r |
| 降级运行模式与受控切换 | `#2506` | R | R | R | R | r | R | r | r |
| 人工接管与受控介入 | `#2507` | R | R | R | R | r | R | r | r |
| 恢复条件、恢复验证与模式时间线 | `#2508` | R | R | R | R | r | R | r | r |
| 运行域、站点与区域定义 | `#2510` | r | R | R | r | – | R | – | r |
| Runtime 与站点成员关系及业务归属 | `#2511` | r | R | R | r | – | R | – | r |
| 中心与本地运行责任及角色边界 | `#2512` | r | R | R | r | – | R | – | r |
| 运行域状态、站点可用性与中心业务视图 | `#2513` | r | R | R | r | – | R | – | r |
| 跨站点协同任务定义与目标分解 | `#2514` | r | R | R | r | – | R | – | r |
| 中心协同指令下发与站点接受拒绝 | `#2515` | r | R | R | r | – | R | – | r |
| 跨站优先级、约束与协调关系 | `#2516` | r | R | R | r | – | R | – | r |
| 多站反馈聚合、部分完成与中心时间线 | `#2517` | r | R | R | r | – | R | – | r |
| 中心连接状态与本地自治策略 | `#2518` | r | R | R | r | – | R | – | r |
| 中心命令有效性、冻结与过期 | `#2519` | r | R | R | r | – | R | – | r |
| 本地运行事实缓冲与同步队列 | `#2520` | r | R | R | r | – | R | – | r |
| 重连同步、差异检测与事实对账 | `#2521` | r | R | R | r | – | R | – | r |
| 冲突处置、恢复确认与恢复时间线 | `#2522` | r | R | R | r | – | R | – | r |
| Professional Context Envelope 与 Capability 描述 | `#2523` | R | R | R | R | R | R | – | R |
| Professional Task Request 与接受拒绝契约 | `#2524` | R | R | R | R | R | R | – | R |
| Professional Result、Recommendation 与 Diagnosis 契约 | `#2525` | R | R | R | R | R | R | – | R |
| 专业协同关联、来源版本与质量语义 | `#2526` | R | R | R | R | R | R | – | R |
| Adapter/Plugin Binding 与 vendor-neutral Mapping | `#2527` | R | R | R | R | R | R | – | R |
| 外部生产计划引用与版本事实 | `#2528` | R | R | R | r | R | r | – | R |
| 计划项到调度与业务任务的受控分解 | `#2529` | R | R | R | r | R | r | – | R |
| 计划变更、取消与现场执行影响对账 | `#2530` | R | R | R | r | R | r | – | R |
| 实际完成、偏差与原因归因 | `#2531` | R | R | R | r | R | r | – | R |
| 上游实绩回传、闭环状态与时间线 | `#2532` | R | R | R | r | R | r | – | R |

**装配口径说明**：

1. A1–A3 与 B1/B2/B3/B5 为运行中心型方案包，V1.1 的 18 个 Feature 全部必需；B4（Operational Case 横向验证包）以 Case 相关 Feature（§7.2 中 Case 族）为必需、运行组织类为推荐；
2. V1.2.3 受控执行许可与安全 / 控制边界（A3 / A8）共同生效：许可权威保持外部，Huayan 只承载上层控制请求与受理状态；
3. V1.3.1–V1.3.3 多站点能力以 A2（区域多站点水务）、A3（多码头）与 B3（园区多站点）为主承载，A1/B1 单矿场景先以推荐进入；
4. V1.3.4 专业系统协同是全部行业方案包装配 Professional Adapter 契约（`HY-PROD-ADAPTER-001` Tier A）的 Feature 载体；
5. V1.3.5 计划执行桥的必需性取决于上游计划系统存在性（煤矿生产计划 / TOS / MES / 销售开采计划）；
6. 本矩阵不改变任何 Feature 实体；方案包与 Feature 的产品装配裁决权在产品负责人，后续调整以修订记录追踪。
## 8. Gap 分类规则

每个场景完成映射后必须给出且只给出下列四种结论之一：

| 分类 | 判据 | 处置 |
|---|---|---|
| **No Gap** | 现有 Core Feature + Asset + Adapter 可自然承接 | 直接进入 Solution DDG / 资产设计 |
| **Asset Gap** | 差异只在行业术语、字段、模式集合、页面组合、Case 模板 | 进入行业 Asset 设计，不扩 Core |
| **Adapter Gap** | 差异只在专业系统接入、协议、供应商字段、专业算法结果引用 | 进入 Adapter / Plugin 契约设计 |
| **Core Gap** | 跨 ≥3 种结构不同的问题原型重复出现，且现有 Feature 无法自然表达 | **回产品负责人 FR Gate**，不在本文改版本 |

**Core Gap 举证责任**：提出 Core Gap 必须同时给出三种结构不同问题原型的证据，以及"现有 Feature 无法自然承接"的具体论证。举证不足一律降级为 Asset Gap 或 Adapter Gap。

**当前结论**：Track A / Track B / Expansion 13 个簇完成映射后，Core / FR / Version Gap = **0**；全部行业差异归入 Asset 与 Adapter / Plugin，不改变 V1.1 → V1.3 的版本边界。

## 约束与限制

- 本文不重新研究行业，不改变行业优先级、进入顺序或商业承诺。
- 本文不创建或修改任何产品版本、功能需求或 Feature 实体。
- 本文不定义专业算法、协议实现与供应商字段；这些内容属于 Adapter / Plugin。
- 本文不修改 V1.0 及更早的已冻结 Authority。
- 本文的行业分组 Track A / Track B / Expansion 不构成行业覆盖轴或场景抽象轴的层级。
- Huayan 仍是**模型驱动工业应用平台**，不因任何行业映射降格为 SCADA/HMI。
- 本文的 V1.2 / V1.3 追踪为预留结构，在 Feature 实体创建前不具备验收效力。

## 相关文档与追踪

- `#2538`：目标行业逐场景技术特征→Huayan 产品资产与能力映射专项（本文主 Authority）。
- `#2533`：第一阶段解决方案 × V1.1–V1.3 60 Feature 产品装配矩阵。
- `#2439`：全行业逐场景高级工程师级深度分析与产品回压。
- `#2413`：Huayan V1.0 GA 后产品版本规划基线（V1.1/V1.2/V1.3 与 14 FR 规划）。
- `#2456`、`#2457`–`#2474`：V1.1 Feature 基线与 18 个 Feature。
- [行业覆盖与场景产品化](行业覆盖与场景产品化.md)（`HY-PROD-IND-002`）。
- [场景架构总览](场景架构总览.md)（`HY-PROD-SCENE-001`）。
- [V1.1 产品详细设计基线](V1.1产品详细设计基线.md)（`HY-PROD-DESIGN-001`）。
- [Huayan 行业 Asset 产品基线](Huayan行业Asset产品基线.md)（`HY-PROD-ASSET-002`）。
- [Huayan Professional Adapter/Plugin 产品约束](HuayanProfessionalAdapterPlugin产品约束.md)（`HY-PROD-ADAPTER-001`）。
- 三份 Solution Product DDG：`HY-PROD-SOL-COAL-001`、`HY-PROD-SOL-WATER-001`、`HY-PROD-SOL-PORT-001`。

## 修订记录

| 版本 | 日期 | 修订内容 | 修订人 |
|---|---|---|---|
| 0.1 | 2026-09-04 | 首次落库：13 行业场景簇与分组口径、A 类 9 项技术事实与 B 类 17 项产品映射框架、Track A 三行业 34 个场景映射表、Track B 五簇映射、Expansion 五簇 Solution-entry 判断、跨行业复用清单、技术特征→60 Feature 追踪矩阵（V1.1 18/18 + V1.2/V1.3 pending-entity）、Gap 分类规则。Authority 溯源 `#2538`、`#2533`、`#2439`、`#2413`、`#2456`、`#2457`–`#2474`。 | 产品负责人 |
| 0.2 | 2026-09-04 | `#2652` C1/C4 修正：新增 §3.0 规范化映射口径，Track A/B 改为行业（簇）基线表 + 场景矩阵（A1–A9 / B1–B17 全字段可恢复）；§7.1 更正 60 Feature 全部为既有实体（18+19+23），§7.3 落实 V1.2/V1.3 42 个 Feature（`#2490`–`#2508`、`#2510`–`#2532`）逐条追踪，新增 §7.4 8 解决方案包 × 60 Feature 装配矩阵（`#2533`）。Authority 溯源 `#2652`、`#2533`、`#2538`。 | 产品负责人 |
