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
| HY-PROD-ASSET-002 | 0.2 | 评审中 | V1.1.0.0 |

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

### 2.1 各 Kit 强制定义（第 6.1 节 10 项逐项实例化）

下列 14 个小节按第 6.1 节强制定义项（purpose / 包含内容 / required Core Features / dependencies / Designer install-config flow / Runtime behavior / version-compatibility / industry extension points / acceptance fixtures / promotion level）逐 Kit 实例化。**Core Feature 引用只指向既有 Feature 实体**（V1.1 见 `HY-PROD-DESIGN-001` 与本文 §7.2；V1.2 / V1.3 见本文 §7.3），不新增 Core 语义。

#### 2.1.1 `OperationsCenterKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 组装运行中心工作台（岗位 / 调度 / 处置 / 交接 / 日志 / 台账视图组合）；不拥有下层事实，不做行业页面发明 |
| included objects / relations / rules / pages / workflows | 对象：工作台组合与席位布局；关系：视图 ↔ 下层 Kit 视图槽位；规则：组合装配与角色可见性规则；页面：Role-aware Operations Workspace 及其槽位；工作流：工作台聚合呈现 |
| required Core Features | V1.1：F01–F18 的视图承载（DDG-00~06 视图语义，`#2476`–`#2482`） |
| dependencies | `DutyAndHandoverKit`、`DispatchOperationsKit`、`OperationalCaseKit`、`OperationsLogLedgerKit`、`ProfessionalFactCollaborationKit`（≥V1.1）、`DynamicOperatingContextKit`（V1.2 起引用） |
| Designer install / config flow | 安装 AssetPackage → 选择岗位 / 席位布局 → 绑定下层 Kit 视图槽位 → 发布前依赖解析 |
| Runtime behavior | 按装配组合呈现各槽位视图；下层 Kit 不可用时对应槽位降级为不可用占位，不影响其余槽位 |
| version / compatibility | 兼容 V1.1.0.0+；组合语义变化须保持 Designer / Runtime 同源消费 |
| industry extension points | 岗位 / 席位布局、槽位组合、行业页签（由行业 Template 注入） |
| acceptance fixtures | A1/A2/A3 DDG §9 步骤 1（岗位与交接） |
| promotion level | `reference`（V1.1 冻结，`#2486`） |

#### 2.1.2 `DutyAndHandoverKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 承载岗位 / 席位 / Duty / 责任接替 / 班次快照 / 交接包；不做排班系统 |
| included | 对象：Seat、DutyInstance、ShiftSnapshot、HandoverPackage、ResponsibilityScope；关系：席位 ↔ 岗位 ↔ 运行域；规则：交接强制项、责任接替规则；页面：`CurrentDutyBar`、`HandoverWorkspace`；工作流：当班绑定、快照生成、交接包聚合、接替 |
| required Core Features | V1.1：F01–F04（DDG-01 `#2477`、DDG-02 `#2478`） |
| dependencies | `ProfessionalFactCollaborationKit`（底层引用）、`DynamicOperatingContextKit`（V1.2 起） |
| Designer install / config flow | 安装 → 配置班制与席位 → 绑定运行域责任范围 → 配置交接强制项 |
| Runtime behavior | 快照自动生成；交接包自动聚合未结事项；拒绝 / 延迟交接可追溯；快照不可篡改 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 班制（班次数 / 时长）、交接强制项清单、责任范围模板 |
| acceptance fixtures | A1/A2/A3 DDG §9 步骤 1 |
| promotion level | `reference`（V1.1 冻结） |

#### 2.1.3 `DispatchOperationsKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 承载 Dispatch Definition / 指令实例 / 生命周期 / 执行映射 / 反馈；不替代专业系统控制命令 |
| included | 对象：DispatchDefinition、DispatchInstance、ExecutionMapping、反馈事实；关系：指令 ↔ 对象能力 ↔ 执行绑定；规则：G-D2 边界规则、过期指令规则；页面：`DispatchQueue` / `DispatchDetail` / `DispatchTimeline`；工作流：定义 → 签发 → 接受 / 拒绝 → 执行 → 反馈 → 确认 |
| required Core Features | V1.1：F05–F08（DDG-03 `#2479`）；V1.2：`#2495`–`#2503`（执行绑定与许可联动）；V1.3：`#2515`（中心协同指令） |
| dependencies | `DutyAndHandoverKit`（签发责任）、`ProfessionalFactCollaborationKit`、`DynamicOperatingContextKit`（V1.2 起） |
| Designer install / config flow | 安装 → 定义 Dispatch 字典（行业 Template 注入）→ 配置执行映射与 G-D2 边界校验 |
| Runtime behavior | 指令生命周期状态机；过期指令不可执行；执行映射不得越 G-D2 边界 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 行业 Dispatch 字典、指令模板、执行映射（行业 Template / Adapter 注入） |
| acceptance fixtures | A1 DDG §9 步骤 3–4、A2 步骤 3、A3 步骤 4 |
| promotion level | `reference`（V1.1 冻结） |

#### 2.1.4 `OperationalCaseKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 承载 Case 核心 / 生命周期 / ResponsePlan / 关系 / 验证 / 模板；不进入控制链 |
| included | 对象：Case、ResponsePlan、CaseTask/Resource 关联、验证记录；关系：Case ↔ 事件源 ↔ 责任 ↔ 任务；规则：缓解 ≠ 关闭、验证留痕、升级时限；页面：`CaseQueue` / `CaseWorkspace` / `CaseTimeline`；工作流：创建 → 分诊认领 → 响应计划 → 缓解 → 验证 → 关闭复盘 |
| required Core Features | V1.1：F13–F18（DDG-05 `#2481`） |
| dependencies | `DutyAndHandoverKit`（责任路由）、`DispatchOperationsKit`（任务关联）、`ProfessionalFactCollaborationKit`（事件源引用） |
| Designer install / config flow | 安装 → 装配行业 Case 模板 → 配置分级 / 路由 / 升级时限 |
| Runtime behavior | Case 状态机；缓解 ≠ 关闭；验证记录验证者 / 依据 / 时间 / 残余风险 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 10 类公共 Case 模板（§4.2）的行业字段 / 流程 / 风险分级 |
| acceptance fixtures | DDG-05 夹具（`#2481`）、A1/A2/A3 DDG §9 Case 相关步骤 |
| promotion level | `reference`（V1.1 冻结） |

#### 2.1.5 `OperationsLogLedgerKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 承载自动日志投影 / 人工记录 / 班次台账与溯源；不做 BI 报表 |
| included | 对象：运行日志事实、人工记录、签认、班次台账；关系：日志 ↔ 运行事实 ↔ 班次；规则：自动投影规则、人工修订不可无痕覆盖；页面：OperationsLog / `OperationsLogTimeline` / `ShiftLedgerView`；工作流：投影 → 补录 → 签认 → 台账 |
| required Core Features | V1.1：F09–F12（DDG-04 `#2480`） |
| dependencies | `ProfessionalFactCollaborationKit`、`DutyAndHandoverKit`（班次归属） |
| Designer install / config flow | 安装 → 配置投影规则 → 配置台账口径 |
| Runtime behavior | 运行事实自动投影；人工记录可修订不可无痕覆盖；台账可溯源 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 投影规则、台账口径、行业日志字段 |
| acceptance fixtures | A1/A2/A3 DDG §9 步骤 7 |
| promotion level | `reference`（V1.1 冻结） |

#### 2.1.6 `ProfessionalFactCollaborationKit`

| 定义项 | 实例化 |
|---|---|
| purpose | G-D3 最小能力：专业事实引用 / 展示 / 外部请求与结果关联；不复制专业事实为 Huayan 自有事实 |
| included | 对象：`SourceReference`、`ExternalResult`、外部请求实例；关系：结果 ↔ 请求 ↔ 运行对象；规则：七要素完整性与新鲜度规则；页面：`SourceAuthorityBadge`、`FreshnessQualityIndicator`、Professional Result Context Panel；工作流：引用 → 展示 → 请求 → 关联 |
| required Core Features | V1.1：G-D3 最小能力（DDG-00 `#2476`）；V1.3：`#2523`–`#2527`（完整协同契约载体） |
| dependencies | `DynamicOperatingContextKit`（引用锚定上下文） |
| Designer install / config flow | 安装 → 绑定 Adapter 契约 → 配置权威 / 新鲜度展示规则 |
| Runtime behavior | 七要素缺失 fail-closed；`Stale` 标记不可作执行依据；结果只引用不拥有 |
| version / compatibility | 兼容 V1.1.0.0+（V1.1 最小能力，V1.3 扩展不破坏最小能力） |
| industry extension points | 权威源映射、新鲜度阈值、结果上下文面板组合 |
| acceptance fixtures | A2 DDG §9 步骤 4（七要素与跳回源事实） |
| promotion level | `reference`（V1.1 冻结，最小能力范围） |

#### 2.1.7 `ContinuousChainKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 连续链式工艺与长距离输送链的运行表达；不做流程优化算法 |
| included | 对象：链段、输送路径、流程；关系：链段顺序与联动（动态成员 G-D1）；规则：链路均衡与联锁联动规则；页面：连续链 / 流程运行视图；工作流：链路状态投影与切换事实 |
| required Core Features | V1.1：对象 / 拓扑与运行事实（DDG-00）；V1.2：`#2495`–`#2498`（流程受控执行） |
| dependencies | `DynamicOperatingContextKit`（必需） |
| Designer install / config flow | 安装 → 建模链段 / 路径 → 配置联动规则 |
| Runtime behavior | 链路状态作为运行事实进入调度与 Case 链；流程切换留痕 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 链段类型、行业流程字典（A3 / B2 / 离散输送） |
| acceptance fixtures | A3 DDG §9 步骤 2（流程切换作为正式运行事实） |
| promotion level | `candidate`（跨 A3 / B2 / #11 复用后可晋升） |

#### 2.1.8 `FluidNetworkKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 管网 / 厂站网流体网络运行表达；不做水力计算 |
| included | 对象：管网、厂站、分区（DMA）、水源 / 受水区；关系：网络拓扑与供需关联（动态成员 G-D1）；规则：压力 / 液位 / 水量联动规则；页面：管网与厂站网视图；工作流：网络状态投影与调度联动 |
| required Core Features | V1.1：对象 / 拓扑与运行事实；V1.2：`#2495`–`#2498`；V1.3：`#2510`–`#2513`（区域网络） |
| dependencies | `DynamicOperatingContextKit`（必需） |
| Designer install / config flow | 安装 → 建模厂站网 → 配置分区与联动规则 |
| Runtime behavior | 网络状态事实进入调度与 Case；专业模型结果只引用（经 `ProfessionalFactCollaborationKit`） |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 网络对象类型、分区模型（A2 / B3 / #9 燃气供热） |
| acceptance fixtures | A2 DDG §9 步骤 3、6 |
| promotion level | `candidate` |

#### 2.1.9 `MobileOperationsKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 移动资源、动态区域与时空任务调度；不做路径规划 / 导航算法 |
| included | 对象：移动资源、时空任务、区域；关系：资源 ↔ 区域 ↔ 任务（动态成员 G-D1）；规则：区域冲突与时段限制规则；页面：DynamicAreaRoute / Resource Board；工作流：移动资源任务生命周期 |
| required Core Features | V1.1：任务与上下文（DDG-00/03）；V1.2：`#2495`–`#2498`；V1.3：`#2514`–`#2517`（跨站任务） |
| dependencies | `DynamicOperatingContextKit`（必需）、`DispatchOperationsKit`（任务承载） |
| Designer install / config flow | 安装 → 绑定定位 / 车辆系统 → 配置区域与时段规则 |
| Runtime behavior | 时空占用作为运行事实；区域冲突触发协调 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 移动资源类型、区域模型（B1 / B5 / #10） |
| acceptance fixtures | Track-B `NonCoalMineOperationsTemplate` 夹具（混行运输） |
| promotion level | `candidate` |

#### 2.1.10 `UtilitiesOperationsKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 多能流公辅供给与需求协同；不做能流优化算法 |
| included | 对象：能源站、机组、能流网络、负荷；关系：供需关联（动态成员 G-D1）；规则：供给保障与互济规则；页面：能源总览与站所视图；工作流：供需协同与异常处置 |
| required Core Features | V1.1：F01–F18 承载 + 对象 / 拓扑；V1.2：`#2504`–`#2508`（互济降级） |
| dependencies | `DynamicOperatingContextKit`（必需） |
| Designer install / config flow | 安装 → 建模能流网络 → 配置供给 / 互济规则 |
| Runtime behavior | 能流事实进入调度与 Case；优化建议只引用 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 能流类型（电 / 汽 / 风 / 水 / 气）、站所模型（B3 / A1 公辅 / #12） |
| acceptance fixtures | A1 DDG §9 步骤 3（公辅场景）、Track-B `IntegratedUtilitiesOperationsTemplate` 夹具 |
| promotion level | `candidate` |

#### 2.1.11 `DiscreteOperationsCoordinationKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 离散工位 / 产线 / 线边物流协同；不做排产与调度核心 |
| included | 对象：工位、产线、工单 / 序列、线边库位；关系：工序流转与物流关联（动态成员 G-D1）；规则：节拍与补给触发规则；页面：产线 / 工位视图；工作流：序列执行协同与扰动处置 |
| required Core Features | V1.1：F01–F18 承载；V1.2：`#2495`–`#2498`；V1.3：`#2528`–`#2532`（工单计划桥） |
| dependencies | `DynamicOperatingContextKit`（必需）、`DispatchOperationsKit`、`PlanExecutionBridgeKit`（V1.3 起可选） |
| Designer install / config flow | 安装 → 建模工位 / 产线 / 线边 → 配置节拍与补给规则 |
| Runtime behavior | 工序与补给事实进入调度与 Case；MES/APS 结果只引用 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 工位 / 工序模型、序列与批次语义（B5 / #11 / #12） |
| acceptance fixtures | Track-B `DiscreteOperationsCoordinationTemplate` 夹具 |
| promotion level | `candidate` |

#### 2.1.12 `MultiSiteOperationsKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 多站点 / 多码头 / 多基地中心级运行聚合；不拥有站点本地事实 |
| included | 对象：运行域、站点、中心业务视图；关系：中心 ↔ 站点成员关系（动态成员 G-D1）；规则：中心 / 本地责任边界规则；页面：站点群 / 多码头运行视图；工作流：中心协同指令与多站反馈聚合 |
| required Core Features | V1.3：`#2510`–`#2522`（运行域 / 协同 / 断链自治） |
| dependencies | `OperationsCenterKit`（组合）、`DispatchOperationsKit`、`ProfessionalFactCollaborationKit` |
| Designer install / config flow | 安装 → 配置站点成员 → 配置中心 / 本地责任边界 |
| Runtime behavior | 中心只引用站点事实；断链时按本地自治策略降级并留恢复时间线 |
| version / compatibility | 兼容 V1.3.0.0+（V1.1 不进入强制交付） |
| industry extension points | 站点类型、中心 / 本地责任模板（A2 / A3 / B3 / #12） |
| acceptance fixtures | A2 DDG §9 步骤 6、A3 DDG §9 步骤 6 |
| promotion level | `candidate`（V1.3 交付批次） |

#### 2.1.13 `PlanExecutionBridgeKit`

| 定义项 | 实例化 |
|---|---|
| purpose | 计划系统与现场执行之间的桥接与实绩回传；不替代计划核心 |
| included | 对象：外部计划引用、计划项、实绩、偏差；关系：计划项 ↔ 任务 / 指令 ↔ 实绩；规则：受控分解与对账规则；页面：Plan-vs-Actual / Deviation View；工作流：计划引用 → 受控分解 → 对账 → 回传 |
| required Core Features | V1.3：`#2528`–`#2532` |
| dependencies | `DispatchOperationsKit`（任务承载）、`ProfessionalFactCollaborationKit`（计划事实引用） |
| Designer install / config flow | 安装 → 绑定计划系统 Adapter → 配置分解与对账规则 |
| Runtime behavior | 计划变更 / 取消的影响对账；实绩回传保留来源 |
| version / compatibility | 兼容 V1.3.0.0+（V1.1 不进入强制交付） |
| industry extension points | 计划对象模型（TOS / MES / 生产计划 / 销售发运计划） |
| acceptance fixtures | A3 DDG §9 步骤 6 |
| promotion level | `candidate`（V1.3 交付批次） |

#### 2.1.14 `DynamicOperatingContextKit`

| 定义项 | 实例化 |
|---|---|
| purpose | G-D1 动态运行上下文的资产化沉淀：运行域 / 区域 / 路径 / 资源成员关系动态变化；不改变 G-D1 语义 |
| included | 对象：运行域、区域、路径、资源及其成员关系；关系：动态成员关系（G-D1 本体）；规则：成员关系变更作为运行事实的规则；页面：DynamicAreaRoute / Resource Board 底座；工作流：成员关系变更投影 |
| required Core Features | G-D1 约束下的对象 / 关系 / 上下文语义（DDG-00/06）；V1.2：`#2495`–`#2498`（执行上下文快照） |
| dependencies | 无（底层，被全部 Kit 引用，不反向依赖） |
| Designer install / config flow | 安装 → 无行业配置（由上层 Kit 消费） |
| Runtime behavior | 成员关系动态变化留痕并作为运行事实；跨 Kit 上下文一致性由 G-D1 保证 |
| version / compatibility | 兼容 V1.1.0.0+ |
| industry extension points | 行业成员关系类型（由行业 Template 扩展） |
| acceptance fixtures | DDG-06 跨 Feature 一致性验证（`#2482`）、A3 DDG §9 步骤 2 |
| promotion level | `candidate`（V1.2 批次沉淀，`#2413`） |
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
| 0.2 | 2026-09-04 | `#2652` C2 修正：新增 §2.1，14 个 Kit 按第 6.1 节 10 项强制定义逐项实例化（purpose / 包含内容 / Core Feature / dependencies / Designer / Runtime / 兼容 / 扩展点 / 夹具 / 晋升级别）；Core Feature 引用全部指向既有 Feature 实体。Authority 溯源 `#2652`、`#2539`。 | 产品负责人 |
