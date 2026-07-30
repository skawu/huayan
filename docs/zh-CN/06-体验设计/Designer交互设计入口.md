---
doc_id: HY-UX-DES-001
title: Huayan Designer 交互设计入口
locale: zh-CN
document_type: designer-interaction-design
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: ux-owner
reviewers:
  - product-owner
  - architecture-owner
  - software-design-owner
  - qa-owner
approver: project-owner
approved_on: 2026-07-29
effective_on: 2026-07-29
last_reviewed: 2026-07-30
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#930"
  - "#1041"
generated_from: null
---

# Huayan Designer 交互设计入口

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-DES-001 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | 2026-07-29 | 2026-07-30 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Designer 已批准产品流程、应用壳、工作区、编辑与状态交互的唯一体验入口，并把实现细节留给软件设计和版本代码。

## 适用范围

覆盖启动/工程选择、项目驾驶舱、七工作区、资源树、编辑器、检查器、问题面板、状态栏、向导、校验、预览、在线只读与发布。

## 目标读者

产品、体验设计、Qt/QML 开发、QA、用户文档和验收人员。

## 冻结信息架构

G2 冻结“工作区活动栏 → 上下文资源树 → 编辑器页签”三层导航；面板可折叠、可调整，不自由漂浮。新建工程先进入项目驾驶舱；继续开发恢复上下文；驾驶舱始终可访问。局部属性、Binding 和状态进入右侧检查器，复杂全局逻辑进入逻辑工作区。

七个一级工作区承载九个功能域；工作区名称、P01–P23 页面身份、主要任务和稳定实现投影以[Designer 信息架构与页面基线](Designer信息架构与页面基线.md)为唯一正式清单。版本实现状态仍由当前代码、测试及对应 Issue/PR 证据证明。

## 主流程

启动与项目选择 → 工程骨架/驾驶舱 → 模型与页面双轨 → 数据与点位 → Binding/Action → Alarm/History/Trend → 校验/仿真/问题定位 → 在线只读/受控发布 → RuntimePackage。

G3 冻结八阶段流程只用于首次配置和缺口修复，完成后回归七工作区，不把 Designer 永久变成线性向导。

## 编辑与状态

编辑通过命令/事务，支持撤销重做、脏状态、冲突、只读和恢复。校验分为阻断、警告、提示、通过四级；阻断必须修复，警告需确认留证。对象选择在编辑器、资源树、检查器和问题中心间保持一致上下文。

## 在线与动作

离线工程是基线。在线模式先满足只读诊断与受控发布，不允许任意热修改。Action 配置显式呈现参数、互锁、权限、协议写入、结果和审计；按钮不得直连协议客户端。ChangeSet 回流由用户显式比较、评审和应用。

## 资产与扩展

产品图标/工业图元分库，资产从版本化包消费并显式实例化。Extension Workspace 独立；Alpha 不内置完整 C++/QML 代码编辑器。资产、模型与画面在发布前完成语义收敛。

## 状态分层

- current：main 上可证明的 Designer 入口与交互；#1018 Draft 不计入 current。
- target：#930 G1-G7 冻结的信息架构、主流程、设计系统和交互。
- transition：旧 QML/JS、直连控制器、字段镜像和阶段性在线桥接。
- version-bound：页面完成度、控件 API、快捷键、分辨率适配和视觉证据。

## 约束与限制

本文不授权重新设计 G1-G7，不声明目标界面已完成，不复制 ProjectDocument 字段或实例，也不授权真实现场写入。

## 相关文档与追踪

- [体验设计原则](体验设计原则.md)
- [设计系统](设计系统.md)
- [Designer 信息架构与页面基线](Designer信息架构与页面基线.md)
- [Designer 架构](../04-系统架构/Designer架构.md)
- [Designer 核心详细设计](../05-软件设计/Designer核心详细设计.md)
- GitHub Issue #930、#1041

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-07-30 | 将七工作区和 P01–P23 页面清单切换到正式 canonical 基线 | 体验设计负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 G1-G7 Designer 交互唯一入口 | 体验设计负责人 | 项目负责人 |
