---
doc_id: HY-UX-RT-001
title: Huayan Runtime 交互设计入口
locale: zh-CN
document_type: runtime-interaction-design
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.0"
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
last_reviewed: 2026-07-29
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

# Huayan Runtime 交互设计入口

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-UX-RT-001 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

规定 Runtime 装载、运行状态、数据质量、告警趋势、受控动作、诊断和恢复的稳定交互职责，不把当前 QML 布局固化为目标产品。

## 适用范围

覆盖启动/装载、运行就绪、连接与数据质量、Binding/规则/告警/趋势、动作确认、诊断、降级、恢复、退出和版本切换。

## 目标读者

产品、体验设计、Qt/QML 开发、Runtime/Backend 开发、QA、运维、用户文档和验收人员。

## 交互目标

操作员应能持续回答：正在运行哪个版本/工程、系统是否就绪、数据是否可信、什么发生了变化、哪些动作被允许、动作结果是什么、异常如何定位与恢复。

## 启动与装载

启动过程展示版本、工程/配置修订和装载阶段。Schema、引用、资产、依赖或兼容失败时失败关闭，保留可定位诊断；窗口出现或进程存在不等于运行就绪。

## 状态与数据质量

连接、数据时间/质量、绑定、规则、告警、趋势、动作和系统健康必须可区分。未知、不确定、坏质量、陈旧、模拟、离线、降级和 blocked 不能用默认值隐藏。状态使用文字/图标/形状等多通道表达。

## 告警、趋势与诊断

告警呈现来源、时间、级别、状态和确认边界；确认不改变外部安全状态。趋势/历史说明数据质量与可用区间。问题和诊断从全局状态下钻到工程、配置、数据、集成、部署或运行边界，并避免泄露秘密。

## 受控动作

动作交互按顺序呈现用户/权限、对象、目标值/影响、确认、Runtime/Backend 判定、外部联锁结果、执行结果和审计。危险动作不得依赖悬停或隐式手势，不允许无限重试或从 QML 直连设备/协议。界面确认不是功能安全保护层。

## 降级与恢复

依赖失效时明确显示不可用范围和保留能力。恢复、回滚或切换版本前呈现影响和结果；Runtime 不把运行状态直接保存回 ProjectDocument，变更回流形成 ChangeSet 供 Designer 评审。

## 当前、目标与版本限定

- current：main 上可证明的 Runtime 入口、工程读取和局部状态交互。
- target：只读装载、状态/质量、动作/规则/告警/趋势协作、诊断和恢复的完整交互。
- transition：嵌入示例数据、历史类名、单进程路径和临时 QML 布局。
- version-bound：页面、控件、刷新/采样、告警优先级、热更新、协议和性能。

## 约束与限制

本文不新增 Runtime 页面，不承诺热更新、HA、数据库、协议或性能，不授权生产写入；外部 PLC/DCS/SIS 继续承担实时控制、联锁与功能安全。

## 相关文档与追踪

- [体验设计原则](体验设计原则.md)
- [设计系统](设计系统.md)
- [Runtime 架构](../04-系统架构/Runtime架构.md)
- [Runtime 核心详细设计](../05-软件设计/Runtime核心详细设计.md)
- [Runtime 操作指南](../12-用户文档/Runtime操作指南.md)
- GitHub Issue #1041

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 建立 Runtime 状态、动作与诊断交互入口 | 体验设计负责人 | 项目负责人 |
