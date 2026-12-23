---
doc_id: HY-UX-DES-002
title: Huayan Designer 信息架构与页面基线
locale: zh-CN
document_type: designer-information-architecture
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: target
document_revision: "1.2"
product_baseline: all
owner: ux-owner
reviewers: [product-owner, architecture-owner, software-design-owner, qa-owner]
approver: project-owner
approved_on: 2026-08-04
effective_on: 2026-08-04
last_reviewed: 2026-08-04
review_due: 2027-02-04
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#930", "#1151", "#1209"]
generated_from: null
---

# Huayan Designer 信息架构与页面基线

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-DES-002 | 1.2 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | 2026-08-04 | 2026-08-04 |
<!-- DOC-CONTROL:END -->

## 目的

完整登记 Designer 已批准的应用壳、七个一级工作区和二十三个主页面，避免正式文档只保留数量、却要求开发人员从历史 Issue、原型或当前 QML 猜测冻结产品设计。

## 适用范围

本文规定 Designer 的稳定信息架构、页面身份、主要任务和实现投影边界。动态 Atomic Task 的分支、改动范围、提交与验收状态进入 GitHub Issue/PR；本文不复制 ProjectDocument 实例、视觉 token 数值或阶段进度。

## 目标读者

产品、体验设计、Qt/QML 开发、软件设计、QA、用户文档和执行 Designer 任务的 AI Agent。

## 应用壳

应用壳采用“一级工作区活动栏 → 上下文资源树 → 编辑器页签”三层导航，并协调检查器、问题面板和状态栏。面板可折叠和调整，不允许自由漂浮形成另一套工作方式。

新建工程先进入项目驾驶舱；继续开发恢复上次有效上下文；项目驾驶舱始终可达。工作区切换只改变视图上下文，不创建独立工程副本。对象在资源树、编辑器、检查器和问题中心之间保持同一稳定身份与选择上下文。

## 七个一级工作区

| 顺序 | 工作区 | 职责 | 主页面 |
|---:|---|---|---|
| 1 | 项目 | 工程入口、创建、导入、驾驶舱、结构导航与设置 | welcome–projectSettings |
| 2 | 模型 | 模型浏览、定义与实例配置 | modelBrowser–modelInstances |
| 3 | 画面 | 页面、画布及组件/图元资产编排 | pageManager–library |
| 4 | 数据 | 数据源、Tag/点位导入、映射和质量 | dataSources–tags |
| 5 | 逻辑 | Binding、Action、事件、条件与规则编排 | bindings–actionEditor |
| 6 | 运行配置 | 告警、历史、趋势、校验、问题定位、预览仿真与在线诊断 | alarmRules–diagnostics |
| 7 | 发布 | 部署目标、发布配置、构建与证据 | deployTarget–publish |

七个工作区承载九个功能域，不要求功能域与工作区一一对应。Binding 与 Action 共享对象选择、调试和受控写入上下文，因此进入“逻辑”工作区；Alarm、History 与 Trend 共享运行规则和时间语义，因此进入“运行配置”工作区。首次配置和缺口修复可以使用八阶段引导；引导完成后必须回归七工作区，不得把 Designer 永久实现为线性向导。

## 二十三个主页面

| 页面 | 名称 | 主要任务 |
|---|---|---|
| welcome | 启动与项目选择 | 选择新建、继续、导入或示例入口；不自动打开最近工程 |
| projectNew | 新建工程向导 | 从空白、模板或批准输入创建新的用户工程身份 |
| projectImport | 工程导入与迁移 | 检查兼容性、迁移问题与恢复策略后导入工程 |
| projectOverview | 项目驾驶舱 | 汇总工程状态、未完成工作、问题、最近上下文与主要入口 |
| projectStructure | 工程结构与导航配置 | 管理工程结构和导航关系，不建立第二工程事实源 |
| projectSettings | 项目设置 | 编辑工程级设置，并通过正常工程命令形成新修订 |
| modelBrowser | 模型浏览器 | 浏览、搜索、选择模型定义与实例并保持上下文 |
| modelDefinition | 模型定义编辑器 | 编辑工业对象的结构、属性、行为、能力和约束定义 |
| modelInstances | 模型实例配置 | 创建并配置具体对象实例及允许覆盖的参数 |
| pageManager | 页面管理 | 创建、组织和选择页面及其导航关系 |
| canvas | 画面画布编辑器 | 编排页面、组件和图元，并维护与模型对象的稳定引用 |
| library | 组件与图元资产浏览 | 浏览、预览并受控实例化版本化组件和图元资产 |
| dataSources | 数据源管理 | 配置外部数据源连接定义，不让 Designer 直接控制现场设备 |
| tags | Tag 与点位映射 | 将协议点位映射到统一数据与对象语义 |
| bindings | Binding 编辑器 | 显式配置来源、目标、方向、转换、质量和错误传播 |
| actionEditor | 逻辑与动作编辑器 | 编排事件/条件、规则与受控动作，不在 QML 中执行业务逻辑 |
| alarmRules | 告警规则编辑器 | 配置告警条件、级别、确认和恢复语义 |
| historyTrend | 历史策略与趋势编辑器 | 配置采样、历史保留和趋势展示要求 |
| validation | 校验与问题中心 | 聚合 Schema、引用、能力、资产和发布问题，并定位到对象与工作区 |
| preview | 预览与仿真 | 从固定、已验证的工程修订投影启动隔离预览或仿真；该投影不是生产 RuntimeSnapshot |
| diagnostics | 在线诊断 | 通过 Runtime Backend 执行只读诊断、差异查看和受控操作 |
| deployTarget | 部署目标与发布配置 | 选择部署目标、锁定依赖并配置发布参数 |
| publish | 构建、发布与证据 | 发起 Release Baseline、RuntimeSnapshot、RuntimePackage 构建任务并呈现校验、制品、失败、部署准备和审计证据 |

## 页面、用例与实现映射

- 页面是应用用例与状态投影，不拥有领域事实；QML 只呈现状态并发送用户意图。
- 应用壳及通用页面容器投影到 `apps/designer/qml/shell`。
- 七个一级工作区及页面路由投影到 `apps/designer/qml/workspaces`。
- 可复用业务逻辑进入 `src/application`、`src/domain` 等明确层；不得为了完成页面骨架把业务规则写入 QML。
- 具体 Atomic Task 必须逐项声明允许目录、禁止边界、单一交付和验收证据；缺少任务规格时不得按页面编号猜测实现范围。
- 23 个页面必须能够追踪到应用用例、状态、QML 入口和自动化验收；尚未实现的页面使用明确占位状态，不伪造业务数据或已交付能力。

## 批准原型与静态视觉证据

G2/G3 Owner Gate 已通过的交互原型是 Designer 应用壳和连续工程流程的视觉/交互验收输入：

- 固定版本：Sites v2；
- 源状态：`438a1d3ce3a294f928d1290ad1a8a6fb36758d67`；
- 交互入口：<https://huayan-designer-g2.maoxudong0813.chatgpt.site>；
- 设计基准：1920×1080、浅色现代工业工程 IDE；
- Owner 通过记录：GitHub Issue #930 的 G2/G3 Gate。

为避免站点、权限或网络不可用时失去验收锚点，仓库保留 G2 评审包中的三张静态参考。它们是按文档版面缩放后的评审截图，用于核对稳定壳层、区域、层级、相对尺寸、色彩和状态，不把截图中的虚构泵站数据提升为产品或工程事实，也不以截图像素尺寸替代 1920×1080 运行验收：

- [应用壳与画布参考](assets/designer-g2/designer-shell-canvas-review.svg)
- [项目驾驶舱参考](assets/designer-g2/designer-project-dashboard-review.svg)
- [设计系统叠层参考](assets/designer-g2/designer-design-system-review.svg)

若交互站点与静态截图不一致，稳定产品结构服从本文与已通过的 R1–R30；视觉细节按固定版本原型和设计系统共同验收，不得用当前 QML 反向改写批准设计。

## 核心验收基线

1. 1920×1080 基准下，应用壳、七工作区、三层导航和 23 个页面路由与批准原型保持一致。
2. 工作区和页面切换保持工程、对象、编辑器与问题定位上下文。
3. 页面骨架覆盖 loading、empty、error、read-only、disabled 或 blocked 等必要状态，不用空白页或假数据掩盖缺失能力。
4. 页面入口不得突破 Designer/Runtime/Backend、ProjectDocument、Qt 与源码目录边界。
5. 实现状态必须区分 current、target、transition 与 blocked；页面可达不等于业务能力完成。

## 约束与限制

本文不授权修改 G1–G7、R1–R30、产品流程、架构边界、ProjectDocument 契约或真实现场写入；不定义 Atomic Task 编号、分支和进度；不允许当前 QML 文件名或截图反向修改本基线。

## 相关文档与追踪

- [Designer 交互设计入口](Designer交互设计入口.md)
- [设计系统](设计系统.md)
- [Designer 架构](../04-系统架构/Designer架构.md)
- [Designer 核心详细设计](../05-软件设计/Designer核心详细设计.md)
- GitHub Issue #930、#1151、#1209、#1216

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.2 | 2026-08-04 | 按 G1–G6 冻结基线恢复 Binding/Action 与 Alarm/History/Trend 的工作区归属，并区分预览工程修订投影与生产 RuntimeSnapshot/RuntimePackage | 体验设计负责人 | 项目负责人 |
| 1.1 | 2026-07-30 | 登记 G2/G3 固定原型版本与三张持久静态验收参考 | 体验设计负责人 | 项目负责人 |
| 1.0 | 2026-07-30 | 将已批准的七工作区、23 页面及其稳定实现投影恢复为正式 canonical 基线 | 体验设计负责人 | 项目负责人 |
