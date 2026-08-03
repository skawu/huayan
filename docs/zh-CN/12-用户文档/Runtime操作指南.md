---
doc_id: HY-USER-RT-001
title: Huayan Runtime 操作指南
locale: zh-CN
document_type: runtime-operations-guide
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.1"
product_baseline: all
owner: user-documentation-owner
reviewers:
  - product-owner
  - architecture-owner
  - qa-owner
  - operations-owner
approver: project-owner
approved_on: 2026-08-03
effective_on: 2026-08-03
last_reviewed: 2026-08-03
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#1209"
  - "#1214"
  - "#930"
  - "#1039"
generated_from: null
---

# Huayan Runtime 操作指南

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-USER-RT-001 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 用户文档负责人 | 项目负责人 | 2026-08-03 | 2026-08-03 |
<!-- DOC-CONTROL:END -->

## 目的

指导运行操作员在批准版本和部署边界内装载已接纳 RuntimePackage、观察状态、诊断异常并执行获授权 Action/Command。

## 适用范围

覆盖 Runtime 启动前检查、RuntimePackage 装载与接纳、运行状态、数据/Binding/Action/Command/规则/告警/趋势协作、诊断、恢复和退出。

## 目标读者

运行操作员、交付/运维人员、系统集成人员、技术支持、安全和验收人员。

## 使用前准备

确认版本、RuntimePackage 摘要、RuntimeSnapshot/Release Baseline 追踪、支持环境、部署配置、权限、外部连接责任、已知限制和回滚入口。仅使用经发布链构建并通过接纳校验的 RuntimePackage；不要直接编辑运行包或把未验证样例用于生产。

## 启动与装载

1. 按版本化安装/启动入口运行 Runtime。
2. 核对产品版本、RuntimePackage、RuntimeSnapshot、Release Baseline/工程修订追踪、配置修订和环境标识。
3. Runtime 以只读方式装载 RuntimePackage 并执行完整性、引用、资产/依赖和兼容校验，不直接装载可变 ProjectDocument。
4. 校验失败、版本未知、资源缺失或工程被篡改时失败关闭并保留最后已知可用状态。
5. 健康检查通过后才进入运行就绪；窗口可见或进程存在不等于就绪。

## 观察运行状态

用户应能从版本批准界面识别连接、数据质量/时间、绑定状态、规则/告警、趋势、动作结果和系统诊断。不可用、陈旧、降级和 blocked 状态必须可区分，不能用默认值伪装真实数据。

具体页面、控件、刷新周期和告警方式由版本说明给出；本指南不将当前 QML 布局固化为跨版本界面。

## 受控动作

任何可能影响外部系统的动作都必须：

1. 识别当前用户与权限。
2. 显示对象、目标、影响和当前状态。
3. 在需要时取得用户确认。
4. 通过 Runtime/Backend 提交 Action Request；Invoke Command Action 形成 Command Request，受控属性写入进入独立写入生命周期。
5. Adapter 映射已解析的 Command 或写入，并接受外部 PLC/DCS/SIS 的许可、联锁和保护结果。
6. 分别记录 Action、Command/写入、外部判定、执行结果和失败原因。

界面确认不是功能安全保护层。不得重放危险动作、无限重试、绕过权限或从 QML 直接写设备/协议。

## 规则、告警与趋势

规则/告警/趋势消费已验证运行数据与工程配置。用户确认告警只记录确认，不改变外部安全状态；趋势与历史只反映其数据质量和保留边界。具体优先级、保留期、采样与性能由版本基线声明。

## 诊断与恢复

异常时先保护现场和外部控制安全，再记录版本、工程/配置修订、时间、症状与最近变更。核验健康、权限、依赖、连接和日志；避免重复写入或破坏性清理。必要时隔离、重启、回滚或升级处理，并按故障诊断指南保存脱敏证据。

## 退出与切换

退出前确认未完成受控动作、诊断采集和运行状态。切换工程或版本必须走批准装载/升级流程；Runtime 不将运行状态直接保存回 ProjectDocument。需回流的变更形成 ChangeSet，由 Designer 显式评审应用。

## 当前、目标与版本限定

- current：Runtime 应用、工程读取和部分数据/界面路径存在；完整闭环与服务成熟度以版本证据为准。
- target：只读装载、运行实例、数据/绑定/动作/规则/告警/趋势协作、诊断、恢复和兼容边界。
- transition：嵌入示例数据、历史类名、单进程实现和 skeleton 服务逐步迁移。
- version-bound：启动命令、页面、协议/连接、数据库、热更新、资源、性能与支持平台。

## 约束与限制

本指南不授权生产控制、不提供连接参数、账号、秘密或工程实例，不承诺热更新、HA、数据库、协议或具体性能。Huayan 不替代 PLC/DCS/SIS 的实时控制与功能安全责任。

## 相关文档与追踪

- [用户文档总览](用户文档总览.md)
- [Runtime 架构](../04-系统架构/Runtime架构.md)
- [Runtime 核心详细设计](../05-软件设计/Runtime核心详细设计.md)
- [故障诊断指南](../09-部署运维/故障诊断指南.md)
- GitHub Issue #1039

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-08-03 | 统一 RuntimePackage 装载和受控 Command 操作说明 | 用户文档负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 Runtime 装载、观察、受控动作与恢复指南 | 用户文档负责人 | 项目负责人 |
