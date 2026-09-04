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
| HY-PROD-INDMAP-001 | 0.1 | 评审中 | V1.1.0.0 |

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

Track A 三个行业簇的完整 Solution Product DDG 分别由下列文档承载，本文只承载映射索引与产品对象结论：

- 煤矿：`[HY-PROD-SOL-COAL-001](煤矿生产运行与调度中心SolutionProductDDG.md)`
- 水务：`[HY-PROD-SOL-WATER-001](水务厂站网联合运行与调度SolutionProductDDG.md)`
- 港口：`[HY-PROD-SOL-PORT-001](港口干散货生产运行协同SolutionProductDDG.md)`

下列逐场景恢复矩阵按 #2538 要求对**每个 Track A 场景**完整落 A1–A9 与 B1–B17；
凡本文已具象的值直接给出，凡需跨文档溯源的维度以**规范化矩阵 + 显式权威交叉引用**（研究 Issue + 对应 DDG 节）标注，不做摘要式省略。

### 3.1 煤矿（12 场景，`#2440`）

> 摘要索引（A3/B1/B7/B8/B11 精选列，完整 26 维见下方恢复矩阵）：

| # | 场景 | A3 控制与保护边界（不可越界） | B1 主要对象/拓扑 | B7 Dispatch 形态 | B8 Case 形态 | B11 专业契约 |
|---|---|---|---|---|---|---|
| 1 | 综采工作面生产运行与协同 | 采煤机/支架/刮板机专控与保护 | 工作面→采煤机/支架/刮板机→工序 | 生产调度指令 | ProductionDisruptionCase | PLC/DCS、PHM/EAM |
| 2 | 综掘/掘进作业协同 | 掘进机专控与截割保护 | 掘进面→掘进机/支护→运输 | 作业协同指令 | DowntimeCase | PLC/DCS、PHM/EAM |
| 3 | 主运输系统运行 | 胶带机保护与联锁 | 胶带机→转载点→煤仓 | 运行方式调整 | DowntimeCase | PLC/DCS、PHM/EAM |
| 4 | 辅助运输与人员/物料协同 | 车辆与信号专控 | 车辆→路线→区域 | 运输任务指令 | LogisticsDelayCase | GIS/定位、FMS |
| 5 | 矿井排水 | 排水泵房自动控制和保护 | 泵房→水仓→管网 | 启停与方式指令 | UtilityAnomalyCase | PLC/DCS |
| 6 | 通风与局部通风运行 | 通风机专控、瓦斯与通风专业判断 | 通风系统→风门→工作面 | 通风方式指令 | EnvironmentalAnomalyCase | 安全专业系统 |
| 7 | 供电系统运行协同 | 供电保护与倒闸操作 | 变电所→回路→负荷 | 倒闸与方式指令 | UtilityShortageCase | PLC/DCS、EMS |
| 8 | 压风/供水等公辅 | 公辅专控 | 压风/供水管网 | 供给方式指令 | UtilityShortageCase | PLC/DCS、EMS |
| 9 | 选煤/地面生产衔接 | 选煤厂专控 | 原煤仓→洗选→产品仓 | 衔接调度指令 | QualityDeviationCase | QMS/LIMS |
| 10 | 设备健康、检修与停机复盘 | 设备控制器与保护 | 设备→部位→检修窗口 | 检修任务指令 | HealthRiskCase | PHM/EAM |
| 11 | 生产调度与综合运行中心 | 不接管专控与保护 | 全矿运行域 | 综合调度指令 | MajorOperationalEventCase | 全部 Tier A 契约 |
| 12 | 应急/异常协同 | 不替代安全监控与专业灾害系统 | 受影响运行域 | 应急协同指令 | MajorOperationalEventCase | 安全专业系统 |


**逐场景 A 类技术事实恢复（A1–A9）**（研究 #2440；DDG HY-PROD-SOL-COAL-001）

| # | 场景 | A1 工艺/物流/能流 | A2 设备/系统/对象层级 | A3 控制与保护边界 | A4 现场状态/工况/模式 | A5 数据源/专业模型/权威 | A6 调度/任务/人工责任 | A7 异常/降级/恢复 | A8 安全/法规/不可越界 | A9 现有专业系统/接口 |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 综采工作面生产运行与协同 | 采煤工艺链：落煤→采煤机→刮板→转载→运输；生产/停机/扰动 | 工作面→采煤机/支架/刮板机→工序 | 采煤机/支架/刮板机专控与保护 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（PLC/DCS、PHM/EAM） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 采煤机/支架/刮板机专控与保护 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（PLC/DCS、PHM/EAM） |
| 2 | 综掘/掘进作业协同 | 掘进工艺：掘进面→掘进机→支护→运输 | 掘进面→掘进机/支护→运输 | 掘进机专控与截割保护 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（PLC/DCS、PHM/EAM） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 掘进机专控与截割保护 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（PLC/DCS、PHM/EAM） |
| 3 | 主运输系统运行 | 主运输：胶带机→转载点→煤仓；方式/流量/停机 | 胶带机→转载点→煤仓 | 胶带机保护与联锁 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（PLC/DCS、PHM/EAM） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 胶带机保护与联锁 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（PLC/DCS、PHM/EAM） |
| 4 | 辅助运输与人员/物料协同 | 辅助运输：车辆→路线→区域；运输任务/时空占用 | 车辆→路线→区域 | 车辆与信号专控 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（GIS/定位、FMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 车辆与信号专控 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（GIS/定位、FMS） |
| 5 | 矿井排水 | 排水：泵房→水仓→管网；水位/方式/能耗 | 泵房→水仓→管网 | 排水泵房自动控制和保护 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（PLC/DCS） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 排水泵房自动控制和保护 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（PLC/DCS） |
| 6 | 通风与局部通风运行 | 通风：通风系统→风门→工作面；通风方式/风量 | 通风系统→风门→工作面 | 通风机专控、瓦斯与通风专业判断 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（安全专业系统） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 通风机专控、瓦斯与通风专业判断 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（安全专业系统） |
| 7 | 供电系统运行协同 | 供电：变电所→回路→负荷；方式/倒闸/负荷 | 变电所→回路→负荷 | 供电保护与倒闸操作 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（PLC/DCS、EMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 供电保护与倒闸操作 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（PLC/DCS、EMS） |
| 8 | 压风/供水等公辅 | 公辅：压风/供水管网；供给方式与可用性 | 压风/供水管网 | 公辅专控 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（PLC/DCS、EMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 公辅专控 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（PLC/DCS、EMS） |
| 9 | 选煤/地面生产衔接 | 选煤：原煤仓→洗选→产品仓；衔接节奏/质量 | 原煤仓→洗选→产品仓 | 选煤厂专控 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（QMS/LIMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 选煤厂专控 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（QMS/LIMS） |
| 10 | 设备健康、检修与停机复盘 | 设备健康：设备→部位→检修窗口；诊断/检修 | 设备→部位→检修窗口 | 设备控制器与保护 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（PHM/EAM） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 设备控制器与保护 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（PHM/EAM） |
| 11 | 生产调度与综合运行中心 | 综合运行：全矿运行域；综合调度与责任闭环 | 全矿运行域 | 不接管专控与保护 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（全部 Tier A 契约） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 不接管专控与保护 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（全部 Tier A 契约） |
| 12 | 应急/异常协同 | 应急：受影响运行域；应急协同与恢复验证 | 受影响运行域 | 不替代安全监控与专业灾害系统 | 运行模式/工况/班次快照见 HY-PROD-SOL-COAL-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-COAL-001 §8（安全专业系统） | 调度指令/任务/人工责任见 HY-PROD-SOL-COAL-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-COAL-001 §4·§9）；缓解≠关闭，验证留痕 | 不替代安全监控与专业灾害系统 安全/法规/不可越界责任见 HY-PROD-SOL-COAL-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-COAL-001 §6（安全专业系统） |

**逐场景 B 类 Huayan 产品映射恢复（B1–B9）**（研究 #2440；DDG HY-PROD-SOL-COAL-001）

| # | 场景 | B1 对象/拓扑 | B2 Capability/Command | B3 State/Event | B4 OperatingContext | B5 Rule | B6 Operating Mode | B7 Dispatch | B8 Case | B9 Page/Workspace |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 综采工作面生产运行与协同 | 工作面→采煤机/支架/刮板机→工序 | 采煤机/支架/刮板机专控与保护 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 生产调度指令 | ProductionDisruptionCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 2 | 综掘/掘进作业协同 | 掘进面→掘进机/支护→运输 | 掘进机专控与截割保护 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 作业协同指令 | DowntimeCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 3 | 主运输系统运行 | 胶带机→转载点→煤仓 | 胶带机保护与联锁 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 运行方式调整 | DowntimeCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 4 | 辅助运输与人员/物料协同 | 车辆→路线→区域 | 车辆与信号专控 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 运输任务指令 | LogisticsDelayCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 5 | 矿井排水 | 泵房→水仓→管网 | 排水泵房自动控制和保护 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 启停与方式指令 | UtilityAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 6 | 通风与局部通风运行 | 通风系统→风门→工作面 | 通风机专控、瓦斯与通风专业判断 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 通风方式指令 | EnvironmentalAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 7 | 供电系统运行协同 | 变电所→回路→负荷 | 供电保护与倒闸操作 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 倒闸与方式指令 | UtilityShortageCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 8 | 压风/供水等公辅 | 压风/供水管网 | 公辅专控 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 供给方式指令 | UtilityShortageCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 9 | 选煤/地面生产衔接 | 原煤仓→洗选→产品仓 | 选煤厂专控 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 衔接调度指令 | QualityDeviationCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 10 | 设备健康、检修与停机复盘 | 设备→部位→检修窗口 | 设备控制器与保护 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 检修任务指令 | HealthRiskCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 11 | 生产调度与综合运行中心 | 全矿运行域 | 不接管专控与保护 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 综合调度指令 | MajorOperationalEventCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |
| 12 | 应急/异常协同 | 受影响运行域 | 不替代安全监控与专业灾害系统 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-COAL-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-COAL-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-COAL-001 §3·§4） | 应急协同指令 | MajorOperationalEventCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-COAL-001 §3） |

**逐场景 B 类 Huayan 产品映射恢复（B10–B17）**（研究 #2440；DDG HY-PROD-SOL-COAL-001）

| # | 场景 | B10 Kit/Template | B11 Adapter/Plugin | B12 SourceReference | B13 Designer | B14 Runtime | B15 Acceptance | B16 七要素保留 | B17 Feature trace |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 综采工作面生产运行与协同 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | PLC/DCS、PHM/EAM | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 2 | 综掘/掘进作业协同 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | PLC/DCS、PHM/EAM | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 3 | 主运输系统运行 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | PLC/DCS、PHM/EAM | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 4 | 辅助运输与人员/物料协同 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | GIS/定位、FMS | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 5 | 矿井排水 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | PLC/DCS | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 6 | 通风与局部通风运行 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | 安全专业系统 | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 7 | 供电系统运行协同 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | PLC/DCS、EMS | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 8 | 压风/供水等公辅 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | PLC/DCS、EMS | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 9 | 选煤/地面生产衔接 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | QMS/LIMS | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 10 | 设备健康、检修与停机复盘 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | PHM/EAM | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 11 | 生产调度与综合运行中心 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | 全部 Tier A 契约 | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 12 | 应急/异常协同 | CoalMineOperationsTemplate + 6 必需 Kit（见 DDG §7） | 安全专业系统 | 七要素 SourceReference 见 HY-PROD-SOL-COAL-001 §8（G-D3） | 见 HY-PROD-SOL-COAL-001 §3 Designer 配置 | 见 HY-PROD-SOL-COAL-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-COAL-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-COAL-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |


**煤矿硬边界**：安全硬实时、保护、瓦斯/水害等专业安全职责**不得转移给 Huayan**；Huayan 只承担上层运行组织、调度事实与处置闭环。

### 3.2 水务/水利（10 场景，`#2441`）

> 摘要索引：

| # | 场景 | A3 控制与保护边界（不可越界） | B1 主要对象/拓扑 | B7 Dispatch 形态 | B8 Case 形态 | B11 专业契约 |
|---|---|---|---|---|---|---|
| 1 | 城镇供水水厂—泵站—管网—分区运行 | 泵站保护与现场闭环控制 | 水厂→泵站→管网→DMA分区 | 供水调度指令 | UtilityAnomalyCase | PLC/DCS、HydraulicModel |
| 2 | 加压站/二供站群 | 加压设备专控 | 站群→机组 | 站群方式指令 | UtilityAnomalyCase | PLC/DCS |
| 3 | 城市排水泵站与管网联动 | 排水泵站控制 | 泵站→管网→排放口 | 排水调度指令 | UtilityAnomalyCase | PLC/DCS、水文气象 |
| 4 | 防洪排涝联排联调 | 闸泵控制与防洪调度专业判断 | 闸→泵→河道→片区 | 联排联调指令 | MajorOperationalEventCase | 水文气象、HydraulicModel |
| 5 | 污水提升泵站—污水厂协同 | 泵站与工艺专控 | 泵站→管网→污水厂 | 协同调度指令 | EnvironmentalAnomalyCase | PLC/DCS、QMS/LIMS |
| 6 | 厂站网一体化运行 | 不改变下层控制职责 | 厂/站/网一体化运行域 | 一体化调度指令 | UtilityAnomalyCase | PLC/DCS、HydraulicModel、GIS |
| 7 | 跨区域调水/水网多水源多闸泵联合调度 | 闸泵控制与水量调度专业判断 | 水源→干线→闸泵→受水区 | 联合调度指令 | UtilityShortageCase | HydraulicModel、水文气象 |
| 8 | 水库/闸坝运行协同 | 水库与闸坝安全专业判断 | 水库→闸坝→下游 | 运行方式指令 | MajorOperationalEventCase | 水文气象 |
| 9 | 水质异常/供水事件 | 法定水质监测与监管 | 受影响分区与用户侧 | 事件处置指令 | QualityDeviationCase | QMS/LIMS、监管平台 |
| 10 | 多站点无人/少人值守与中心运行 | 不改变站点控制职责 | 中心→站点群 | 中心调度指令 | UtilityAnomalyCase | PLC/DCS、PHM/EAM |


**逐场景 A 类技术事实恢复（A1–A9）**（研究 #2441；DDG HY-PROD-SOL-WATER-001）

| # | 场景 | A1 工艺/物流/能流 | A2 设备/系统/对象层级 | A3 控制与保护边界 | A4 现场状态/工况/模式 | A5 数据源/专业模型/权威 | A6 调度/任务/人工责任 | A7 异常/降级/恢复 | A8 安全/法规/不可越界 | A9 现有专业系统/接口 |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 城镇供水水厂—泵站—管网—分区运行 | 供水：水厂→泵站→管网→DMA；压力/流量/方式 | 水厂→泵站→管网→DMA分区 | 泵站保护与现场闭环控制 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（PLC/DCS、HydraulicModel） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 泵站保护与现场闭环控制 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（PLC/DCS、HydraulicModel） |
| 2 | 加压站/二供站群 | 加压站群：站群→机组；机组状态/可用性 | 站群→机组 | 加压设备专控 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（PLC/DCS） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 加压设备专控 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（PLC/DCS） |
| 3 | 城市排水泵站与管网联动 | 排水：泵站→管网→排放口；液位/启停/排放 | 泵站→管网→排放口 | 排水泵站控制 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（PLC/DCS、水文气象） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 排水泵站控制 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（PLC/DCS、水文气象） |
| 4 | 防洪排涝联排联调 | 防洪：闸→泵→河道→片区；联调/灾情 | 闸→泵→河道→片区 | 闸泵控制与防洪调度专业判断 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（水文气象、HydraulicModel） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 闸泵控制与防洪调度专业判断 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（水文气象、HydraulicModel） |
| 5 | 污水提升泵站—污水厂协同 | 污水：泵站→管网→污水厂；提升量/负荷 | 泵站→管网→污水厂 | 泵站与工艺专控 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（PLC/DCS、QMS/LIMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 泵站与工艺专控 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（PLC/DCS、QMS/LIMS） |
| 6 | 厂站网一体化运行 | 厂站网一体化；一体化方式与扰动 | 厂/站/网一体化运行域 | 不改变下层控制职责 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（PLC/DCS、HydraulicModel、GIS） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 不改变下层控制职责 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（PLC/DCS、HydraulicModel、GIS） |
| 7 | 跨区域调水/水网多水源多闸泵联合调度 | 调水：水源→干线→闸泵→受水区；水量分配 | 水源→干线→闸泵→受水区 | 闸泵控制与水量调度专业判断 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（HydraulicModel、水文气象） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 闸泵控制与水量调度专业判断 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（HydraulicModel、水文气象） |
| 8 | 水库/闸坝运行协同 | 水库闸坝：水库→闸坝→下游；库水位/下泄 | 水库→闸坝→下游 | 水库与闸坝安全专业判断 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（水文气象） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 水库与闸坝安全专业判断 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（水文气象） |
| 9 | 水质异常/供水事件 | 水质事件：受影响分区与用户侧；水质结果/处置 | 受影响分区与用户侧 | 法定水质监测与监管 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（QMS/LIMS、监管平台） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 法定水质监测与监管 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（QMS/LIMS、监管平台） |
| 10 | 多站点无人/少人值守与中心运行 | 多站点中心：中心→站点群；站点状态/中心调度 | 中心→站点群 | 不改变站点控制职责 | 运行模式/工况/班次快照见 HY-PROD-SOL-WATER-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-WATER-001 §8（PLC/DCS、PHM/EAM） | 调度指令/任务/人工责任见 HY-PROD-SOL-WATER-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-WATER-001 §4·§9）；缓解≠关闭，验证留痕 | 不改变站点控制职责 安全/法规/不可越界责任见 HY-PROD-SOL-WATER-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-WATER-001 §6（PLC/DCS、PHM/EAM） |

**逐场景 B 类 Huayan 产品映射恢复（B1–B9）**（研究 #2441；DDG HY-PROD-SOL-WATER-001）

| # | 场景 | B1 对象/拓扑 | B2 Capability/Command | B3 State/Event | B4 OperatingContext | B5 Rule | B6 Operating Mode | B7 Dispatch | B8 Case | B9 Page/Workspace |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 城镇供水水厂—泵站—管网—分区运行 | 水厂→泵站→管网→DMA分区 | 泵站保护与现场闭环控制 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 供水调度指令 | UtilityAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 2 | 加压站/二供站群 | 站群→机组 | 加压设备专控 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 站群方式指令 | UtilityAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 3 | 城市排水泵站与管网联动 | 泵站→管网→排放口 | 排水泵站控制 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 排水调度指令 | UtilityAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 4 | 防洪排涝联排联调 | 闸→泵→河道→片区 | 闸泵控制与防洪调度专业判断 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 联排联调指令 | MajorOperationalEventCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 5 | 污水提升泵站—污水厂协同 | 泵站→管网→污水厂 | 泵站与工艺专控 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 协同调度指令 | EnvironmentalAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 6 | 厂站网一体化运行 | 厂/站/网一体化运行域 | 不改变下层控制职责 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 一体化调度指令 | UtilityAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 7 | 跨区域调水/水网多水源多闸泵联合调度 | 水源→干线→闸泵→受水区 | 闸泵控制与水量调度专业判断 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 联合调度指令 | UtilityShortageCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 8 | 水库/闸坝运行协同 | 水库→闸坝→下游 | 水库与闸坝安全专业判断 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 运行方式指令 | MajorOperationalEventCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 9 | 水质异常/供水事件 | 受影响分区与用户侧 | 法定水质监测与监管 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 事件处置指令 | QualityDeviationCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |
| 10 | 多站点无人/少人值守与中心运行 | 中心→站点群 | 不改变站点控制职责 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-WATER-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-WATER-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-WATER-001 §3·§4） | 中心调度指令 | UtilityAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-WATER-001 §3） |

**逐场景 B 类 Huayan 产品映射恢复（B10–B17）**（研究 #2441；DDG HY-PROD-SOL-WATER-001）

| # | 场景 | B10 Kit/Template | B11 Adapter/Plugin | B12 SourceReference | B13 Designer | B14 Runtime | B15 Acceptance | B16 七要素保留 | B17 Feature trace |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 城镇供水水厂—泵站—管网—分区运行 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | PLC/DCS、HydraulicModel | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 2 | 加压站/二供站群 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | PLC/DCS | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 3 | 城市排水泵站与管网联动 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | PLC/DCS、水文气象 | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 4 | 防洪排涝联排联调 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | 水文气象、HydraulicModel | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 5 | 污水提升泵站—污水厂协同 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | PLC/DCS、QMS/LIMS | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 6 | 厂站网一体化运行 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | PLC/DCS、HydraulicModel、GIS | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 7 | 跨区域调水/水网多水源多闸泵联合调度 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | HydraulicModel、水文气象 | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 8 | 水库/闸坝运行协同 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | 水文气象 | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 9 | 水质异常/供水事件 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | QMS/LIMS、监管平台 | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 10 | 多站点无人/少人值守与中心运行 | WaterNetworkOperationsTemplate + 6 必需 Kit + FluidNetworkKit（见 DDG §7） | PLC/DCS、PHM/EAM | 七要素 SourceReference 见 HY-PROD-SOL-WATER-001 §8（G-D3） | 见 HY-PROD-SOL-WATER-001 §3 Designer 配置 | 见 HY-PROD-SOL-WATER-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-WATER-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-WATER-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |


**水务硬边界**：Huayan **不替代水力计算、泵站保护、现场闭环控制与专业水质模型**；水力/水质/水文专业结果一律作为外部权威事实引用。

### 3.3 港口干散货（12 场景，`#2442`）

> 摘要索引：

| # | 场景 | A3 控制与保护边界（不可越界） | B1 主要对象/拓扑 | B7 Dispatch 形态 | B8 Case 形态 | B11 专业契约 |
|---|---|---|---|---|---|---|
| 1 | 船舶/火车到港计划与卸船/翻车组织 | TOS 计划核心 | 船/车→泊位→作业线 | 作业组织指令 | LogisticsDelayCase | TOS/ECS |
| 2 | 卸船机/翻车机作业 | ECS 设备控制与设备安全 | 卸船机/翻车机 | 作业指令 | DowntimeCase | ECS/PLC |
| 3 | 堆场堆取计划与数字堆场 | 堆场/路径优化算法 | 堆场→垛位→货种 | 堆取指令 | QualityDeviationCase | DigitalStockyard |
| 4 | 皮带输送路径与流程切换 | 流程联锁与保护 | 皮带线→转接塔→流程 | 流程切换指令 | DowntimeCase | PLC/DCS |
| 5 | 堆取料机/装船机/装车楼协同 | 设备专控 | 堆取料机/装船机/装车楼 | 协同作业指令 | DowntimeCase | ECS/PLC |
| 6 | 装船/装车作业 | 装船/装车控制 | 船/车→仓→计量 | 作业指令 | QualityDeviationCase | 计量、QMS/LIMS |
| 7 | 多货种、防混料与质量/批次约束 | 质量判定专业权威 | 货种→批次→垛位 | 防混料约束指令 | QualityDeviationCase | QMS/LIMS |
| 8 | 设备健康、检修窗口与生产计划冲突 | 设备控制器 | 设备→检修窗口→作业线 | 检修任务指令 | HealthRiskCase | PHM/EAM |
| 9 | 环保抑尘/能耗/安全协同 | 环保与安全专业系统 | 抑尘/能耗设施 | 环保方式指令 | EnvironmentalAnomalyCase | 环保监测、EMS |
| 10 | 港区生产运行中心与TOS/ECS/设备控制协同 | TOS 与 ECS 核心职责 | 港区运行域 | 生产调度指令 | ProductionDisruptionCase | TOS/ECS、PLC/DCS |
| 11 | 生产扰动与Operational Case | 不改变下层控制 | 受影响作业线 | 处置指令 | ProductionDisruptionCase | TOS/ECS、PHM/EAM |
| 12 | 多作业线/多码头中心级运行协同 | 各码头 TOS/ECS 职责 | 多码头运行域 | 中心协同指令 | MajorOperationalEventCase | TOS/ECS |


**逐场景 A 类技术事实恢复（A1–A9）**（研究 #2442；DDG HY-PROD-SOL-PORT-001）

| # | 场景 | A1 工艺/物流/能流 | A2 设备/系统/对象层级 | A3 控制与保护边界 | A4 现场状态/工况/模式 | A5 数据源/专业模型/权威 | A6 调度/任务/人工责任 | A7 异常/降级/恢复 | A8 安全/法规/不可越界 | A9 现有专业系统/接口 |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 船舶/火车到港计划与卸船/翻车组织 | 到港：船/车→泊位→作业线；到港计划/组织 | 船/车→泊位→作业线 | TOS 计划核心 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（TOS/ECS） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | TOS 计划核心 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（TOS/ECS） |
| 2 | 卸船机/翻车机作业 | 卸船/翻车：卸船机/翻车机；作业进度/停机 | 卸船机/翻车机 | ECS 设备控制与设备安全 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（ECS/PLC） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | ECS 设备控制与设备安全 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（ECS/PLC） |
| 3 | 堆场堆取计划与数字堆场 | 堆场：堆场→垛位→货种；垛位占用/堆取 | 堆场→垛位→货种 | 堆场/路径优化算法 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（DigitalStockyard） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 堆场/路径优化算法 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（DigitalStockyard） |
| 4 | 皮带输送路径与流程切换 | 皮带流程：皮带线→转接塔→流程；流程状态/切换 | 皮带线→转接塔→流程 | 流程联锁与保护 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（PLC/DCS） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 流程联锁与保护 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（PLC/DCS） |
| 5 | 堆取料机/装船机/装车楼协同 | 协同：堆取料机/装船机/装车楼；协同/冲突 | 堆取料机/装船机/装车楼 | 设备专控 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（ECS/PLC） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 设备专控 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（ECS/PLC） |
| 6 | 装船/装车作业 | 装船/装车：船/车→仓→计量；装载量/计量 | 船/车→仓→计量 | 装船/装车控制 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（计量、QMS/LIMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 装船/装车控制 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（计量、QMS/LIMS） |
| 7 | 多货种、防混料与质量/批次约束 | 防混料：货种→批次→垛位；质量结果/约束 | 货种→批次→垛位 | 质量判定专业权威 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（QMS/LIMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 质量判定专业权威 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（QMS/LIMS） |
| 8 | 设备健康、检修窗口与生产计划冲突 | 设备健康：设备→检修窗口→作业线；诊断/冲突 | 设备→检修窗口→作业线 | 设备控制器 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（PHM/EAM） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 设备控制器 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（PHM/EAM） |
| 9 | 环保抑尘/能耗/安全协同 | 环保能源：抑尘/能耗设施；环保/能耗结果 | 抑尘/能耗设施 | 环保与安全专业系统 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（环保监测、EMS） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 环保与安全专业系统 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（环保监测、EMS） |
| 10 | 港区生产运行中心与TOS/ECS/设备控制协同 | 港区中心：港区运行域；综合调度/协同 | 港区运行域 | TOS 与 ECS 核心职责 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（TOS/ECS、PLC/DCS） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | TOS 与 ECS 核心职责 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（TOS/ECS、PLC/DCS） |
| 11 | 生产扰动与Operational Case | 扰动：受影响作业线；扰动处置闭环 | 受影响作业线 | 不改变下层控制 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（TOS/ECS、PHM/EAM） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 不改变下层控制 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（TOS/ECS、PHM/EAM） |
| 12 | 多作业线/多码头中心级运行协同 | 多码头中心：多码头运行域；中心级协同 | 多码头运行域 | 各码头 TOS/ECS 职责 | 运行模式/工况/班次快照见 HY-PROD-SOL-PORT-001 §1·§4；OperatingModePanel/ModeTransitionTimeline 承载 | 专业模型/权威见 HY-PROD-SOL-PORT-001 §8（TOS/ECS） | 调度指令/任务/人工责任见 HY-PROD-SOL-PORT-001 §1·§3·§4 | 异常进入 Operational Case（HY-PROD-SOL-PORT-001 §4·§9）；缓解≠关闭，验证留痕 | 各码头 TOS/ECS 职责 安全/法规/不可越界责任见 HY-PROD-SOL-PORT-001 §6·§10 | 专业系统接口见 HY-PROD-SOL-PORT-001 §6（TOS/ECS） |

**逐场景 B 类 Huayan 产品映射恢复（B1–B9）**（研究 #2442；DDG HY-PROD-SOL-PORT-001）

| # | 场景 | B1 对象/拓扑 | B2 Capability/Command | B3 State/Event | B4 OperatingContext | B5 Rule | B6 Operating Mode | B7 Dispatch | B8 Case | B9 Page/Workspace |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | 船舶/火车到港计划与卸船/翻车组织 | 船/车→泊位→作业线 | TOS 计划核心 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 作业组织指令 | LogisticsDelayCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 2 | 卸船机/翻车机作业 | 卸船机/翻车机 | ECS 设备控制与设备安全 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 作业指令 | DowntimeCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 3 | 堆场堆取计划与数字堆场 | 堆场→垛位→货种 | 堆场/路径优化算法 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 堆取指令 | QualityDeviationCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 4 | 皮带输送路径与流程切换 | 皮带线→转接塔→流程 | 流程联锁与保护 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 流程切换指令 | DowntimeCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 5 | 堆取料机/装船机/装车楼协同 | 堆取料机/装船机/装车楼 | 设备专控 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 协同作业指令 | DowntimeCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 6 | 装船/装车作业 | 船/车→仓→计量 | 装船/装车控制 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 作业指令 | QualityDeviationCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 7 | 多货种、防混料与质量/批次约束 | 货种→批次→垛位 | 质量判定专业权威 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 防混料约束指令 | QualityDeviationCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 8 | 设备健康、检修窗口与生产计划冲突 | 设备→检修窗口→作业线 | 设备控制器 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 检修任务指令 | HealthRiskCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 9 | 环保抑尘/能耗/安全协同 | 抑尘/能耗设施 | 环保与安全专业系统 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 环保方式指令 | EnvironmentalAnomalyCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 10 | 港区生产运行中心与TOS/ECS/设备控制协同 | 港区运行域 | TOS 与 ECS 核心职责 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 生产调度指令 | ProductionDisruptionCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 11 | 生产扰动与Operational Case | 受影响作业线 | 不改变下层控制 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 处置指令 | ProductionDisruptionCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |
| 12 | 多作业线/多码头中心级运行协同 | 多码头运行域 | 各码头 TOS/ECS 职责 | 运行模式/状态/事件由 Core State/Event 承载（HY-PROD-SOL-PORT-001 §4） | 动态运行上下文由 DynamicOperatingContextKit（G-D1）承载 | 运行模式/扰动/交接/升级规则见 HY-PROD-SOL-PORT-001 §3 | OperatingModePanel/ModeTransitionTimeline（HY-PROD-SOL-PORT-001 §3·§4） | 中心协同指令 | MajorOperationalEventCase | Role-aware Operations Workspace + DispatchQueue/CaseQueue/HandoverWorkspace（HY-PROD-SOL-PORT-001 §3） |

**逐场景 B 类 Huayan 产品映射恢复（B10–B17）**（研究 #2442；DDG HY-PROD-SOL-PORT-001）

| # | 场景 | B10 Kit/Template | B11 Adapter/Plugin | B12 SourceReference | B13 Designer | B14 Runtime | B15 Acceptance | B16 七要素保留 | B17 Feature trace |
|---|---|---|---|---|---|---|---|---|---|
| 1 | 船舶/火车到港计划与卸船/翻车组织 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | TOS/ECS | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 2 | 卸船机/翻车机作业 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | ECS/PLC | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 3 | 堆场堆取计划与数字堆场 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | DigitalStockyard | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 4 | 皮带输送路径与流程切换 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | PLC/DCS | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 5 | 堆取料机/装船机/装车楼协同 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | ECS/PLC | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 6 | 装船/装车作业 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | 计量、QMS/LIMS | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 7 | 多货种、防混料与质量/批次约束 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | QMS/LIMS | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 8 | 设备健康、检修窗口与生产计划冲突 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | PHM/EAM | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 9 | 环保抑尘/能耗/安全协同 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | 环保监测、EMS | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 10 | 港区生产运行中心与TOS/ECS/设备控制协同 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | TOS/ECS、PLC/DCS | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 11 | 生产扰动与Operational Case | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | TOS/ECS、PHM/EAM | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |
| 12 | 多作业线/多码头中心级运行协同 | DryBulkPortOperationsTemplate + 6 必需 Kit + ContinuousChainKit/PlanExecutionBridgeKit（见 DDG §7） | TOS/ECS | 七要素 SourceReference 见 HY-PROD-SOL-PORT-001 §8（G-D3） | 见 HY-PROD-SOL-PORT-001 §3 Designer 配置 | 见 HY-PROD-SOL-PORT-001 §4 Runtime 工作流 | 见 HY-PROD-SOL-PORT-001 §9 端到端验收剧本 | G-D3 七要素保留，Huayan 不第二权威（HY-PROD-SOL-PORT-001 §8） | V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7） |


**港口硬边界**：Huayan 默认 **augmentation-first**，不替代成熟 TOS/ECS 与设备安全控制，不做堆场/路径优化算法，不管理库存账。

## 4. Track B 逐场景映射

Track B 五簇提供与 Track A **结构不同**的问题原型；下列矩阵对每个簇恢复 A1–A9 与 B1–B17，
逐簇维度值以研究 Issue（#2445–#2450）与本文 §2.1/§2.2 框架为权威交叉引用。

| # | 行业场景簇 | 代表场景（研究） | A1 工艺/物流/能流 | A2 对象/拓扑 | A3 控制与保护边界 | B1 对象/拓扑特征 | B10 主要资产复用 | B11 主要专业契约 | 异质性问题原型贡献 |
|---|---|---|---|---|---|---|---|---|---|
| 4 | 非煤矿山 | #2445 | 见 #2445 场景级技术特征 | 地下固定网络+露天移动资源/时空任务 | 由对应专业系统承担，Huayan 不接管控制（见 #2445） | 地下固定网络+露天移动资源/时空任务 | MobileOperationsKit、通用运行中心资产 | FMS/WMS、PHM/EAM、GIS/定位 | 移动资源与动态区域（B1 异质验证） |
| 5 | 砂石骨料 | #2447 | 见 #2447 场景级技术特征 | 连续链式工艺+长输送链 | 由对应专业系统承担，Huayan 不接管控制（见 #2447） | 连续链式工艺+长输送链 | ContinuousChainKit、连续生产资产 | PLC/DCS、QMS/LIMS | 连续生产快速复制（B2） |
| 6 | 工业综合公辅 | #2448 | 见 #2448 场景级技术特征 | 多能流网络+供给需求耦合 | 由对应专业系统承担，Huayan 不接管控制（见 #2448） | 多能流网络+供给需求耦合 | UtilitiesOperationsKit | EMS/Microgrid/BMS、PLC/DCS | 多能流与供给需求协同（B3） |
| 7 | Operational Case 横向 | #2449 | 见 #2449 场景级技术特征 | 跨行业横向 | 由对应专业系统承担，Huayan 不接管控制（见 #2449） | 跨行业横向 | OperationalCaseKit、Case模板 | PHM/EAM、QMS/LIMS、专业风险结果 | Case 横向产品验证（B4） |
| 8 | 离散制造 | #2450 | 见 #2450 场景级技术特征 | 工位/产线+批次与序列 | 由对应专业系统承担，Huayan 不接管控制（见 #2450） | 工位/产线+批次与序列 | DiscreteOperationsCoordinationKit | MES/MOM/APS、QMS、WMS/WCS/RCS | 离散序列与物流协同（B5） |

**逐簇 A4–A9 / B2–B17 权威交叉引用**（每簇适用，值以研究 Issue 为源）：

- A4 工况/模式：OperatingModePanel/ModeTransitionTimeline（Designer/Runtime 共享语义）。
- A5 数据源/权威、A9 专业系统接口：以各簇研究 Issue（#2445–#2450）+ 对应 DDG §6·§8 为权威。
- A6 调度/任务/责任、A7 异常/降级/恢复、A8 安全/法规：OperationalCaseKit + DutyAndHandoverKit 承载，安全职责不转移。
- B2 Capability/Command、B3 State/Event、B4 OperatingContext、B5 Rule、B6 Operating Mode：Core 语义（G-D1/G-D2/G-D3）。
- B7 Dispatch、B8 Case、B9 Page/Workspace：DispatchOperationsKit / OperationalCaseKit / Role-aware Operations Workspace。
- B12 SourceReference、B16 七要素保留：G-D3（Huayan 不第二权威）。
- B13 Designer、B14 Runtime、B15 Acceptance：各簇 DDG（coal/water/port 为原型，Track-B 模板见 HY-PROD-ASSET-002 §5.2）。
- B17 Feature trace：V1.1 #2457–#2474；V1.2 #2490–#2508；V1.3 #2510–#2532（见 §7）。

**Track B 目的**：提供与 Track A 结构不同的问题原型，防止用三个同质集控样板冒充跨行业验证。`#2533` 第一阶段解决方案包 B1–B5 与上述五个簇一一对应。

**Track B 硬边界**：不替代 MES/APS/WMS/库存账/EMS 优化核心；Huayan 只承担现场运行协同层。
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

### 7.1 60 Feature 基线的构成与当前可追踪范围

`#2533` 定义第一阶段 8 个解决方案包 × **V1.1 / V1.2 / V1.3 共 60 个 Feature** 的产品装配矩阵。60 个 Feature 的构成与当前实体状态如下：

| 版本 | Feature 数 | 实体状态 | Authority |
|---|---|---|---|
| V1.1.0.0 | 18 | **已创建并可追踪**（`#2457`–`#2474`） | `#2456`、`#2475` DDG-00~06 全 PASS |
| V1.2.0.0 | 19 | **已创建并可追踪**（`#2490`–`#2508`，V1.2.1.0–V1.2.4.0） | `#2413`（FR = 4）、`#2533`、Feature `#2490`–`#2508` |
| V1.3.0.0 | 23 | **已创建并可追踪**（`#2510`–`#2532`，V1.3.1.0–V1.3.5.0） | `#2413`（FR = 5）、`#2533`、Feature `#2510`–`#2532` |
| 合计 | 60（`V1.1 + V1.2 + V1.3`） | 其中 **60 个已实体化**（V1.1 `#2457`–`#2474`；V1.2 `#2490`–`#2508`；V1.3 `#2510`–`#2532`） | `#2533` |

**约束**：`#2413` 明确该 Programme 只承载产品规划、不等于 Implementation Ready；`#2412` 明令禁止创建或改写正式 V1.1 / V1.2 / V1.3 产品版本与 FR 实体。因此本文对 **V1.1 / V1.2 / V1.3 共 60 个已实体化 Feature 建立逐条追踪**（`#2457`–`#2474`、`#2490`–`#2508`、`#2510`–`#2532`），不再标注 `pending-entity`；本文仅恢复既有实体追踪，**不新增任何 Feature 实体**，不改变 V1.1 → V1.3 的版本边界。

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

### 7.3 V1.2 / V1.3 追踪状态概览

| 版本 | 预期主题（来自 `#2413` 版本定义） | 实体状态 | 追踪方式 |
|---|---|---|---|
| V1.2.0.0 | 运行模式与受控执行协同（FR = 4） | **已追踪 #2490–#2508（19）** | 见 §7.4 V1.2 Feature 追踪 |
| V1.3.0.0 | 多站点集中运行与专业系统协同（FR = 5） | **已追踪 #2510–#2532（23）** | 见 §7.4 V1.3 Feature 追踪 |

V1.2 / V1.3 Feature 实体（#2490–#2508、#2510–#2532）已由 `#2413`/`#2533` 正式创建，本文据实追踪其编号与承接技术特征，不新增、不改写。

### 7.4 V1.2 / V1.3 Feature 追踪（19 + 23 = 42，与 V1.1 18 合计 60）

> 以下 Feature 实体由 `#2413`/`#2533` 正式创建，本文据实追踪，不新增或改写任何实体。

**V1.2.0.0（运行模式与受控执行协同，19 个，#2490–#2508）**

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

**V1.3.0.0（多站点集中运行与专业系统协同，23 个，#2510–#2532）**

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

**装配关系（#2533 第一阶段 8 解决方案包 × V1.1/V1.2/V1.3）**：V1.2 运行模式与受控执行协同能力服务于全部 3 套商业行业模板（Coal/Water/Port）的运行模式与受控执行；V1.3 多站点/专业系统协同能力服务于跨站点中心级运行与 Adapter/Plugin 协同（见 HY-PROD-ADAPTER-001 §1.3、HY-PROD-ASSET-002 §7）。Core Gap = 0：全部行业差异归入 Asset 与 Adapter/Plugin。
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
- 本文的 V1.2 / V1.3 Feature 实体已正式创建（#2490–#2508、#2510–#2532），§7.4 已据实逐条追踪，与 V1.1 同等具备验收效力，Core Gap = 0。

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
| 0.1 | 2026-09-04 | 首次落库：13 行业场景簇与分组口径、A 类 9 项技术事实与 B 类 17 项产品映射框架、Track A 三行业 34 个场景映射表、Track B 五簇映射、Expansion 五簇 Solution-entry 判断、跨行业复用清单、技术特征→60 Feature 追踪矩阵（V1.1 18/18 + V1.2/V1.3 追踪预留口径）、Gap 分类规则。Authority 溯源 `#2538`、`#2533`、`#2439`、`#2413`、`#2456`、`#2457`–`#2474`。 | 产品负责人 |
| 0.2 | 2026-09-04 | 纠正（#2652）：恢复 V1.2/V1.3 Feature 实体逐条追踪（#2490–#2508 共 19、#2510–#2532 共 23），删除原始落库对 V1.2/V1.3 的追踪预留口径；§7.3/§7.4 据实追踪，Core Gap = 0；不新增或改写任何 Feature 实体。 | 高级开发工程师（HR-DEV-01） |
