---
doc_id: HY-DOC-CAT-06
title: 体验设计
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: approved
lifecycle: 已批准
implementation_scope: current-and-target
document_revision: "1.3"
product_baseline: all
owner: ux-owner
reviewers: [product-owner, architecture-owner, software-design-owner, qa-owner]
approver: project-owner
approved_on: 2026-12-29
effective_on: null
last_reviewed: 2026-12-29
review_due: 2027-06-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#930", "#932", "#1041"]
generated_from: null
---

# 体验设计

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-06 | 1.3 | 已批准 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 体验设计负责人 | 项目负责人 | — | 2026-12-29 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 体验原则、设计系统及 Designer/Runtime 交互职责的唯一中央入口。

## 适用范围

覆盖信息架构、应用壳、工作区、状态、工业可用性、受控动作、图标/图元、Qt/QML 实现与视觉验收。

## 目标读者

产品、体验/视觉设计、Qt/QML 开发、架构、QA、用户文档和验收人员。

## 本类别内容

- [体验设计原则](体验设计原则.md)（修订已批准、待生效）
- [设计系统](设计系统.md)（修订已批准、待生效）
- [Designer 交互设计入口](Designer交互设计入口.md)（修订已批准、待生效）
- [Designer 信息架构与页面基线](Designer信息架构与页面基线.md)（v1.3 于 2026-12-30 已生效，仅信息架构）
- [Designer 桌面体验审查标准](Designer桌面体验审查标准.md)（已批准、待生效；原批准源 74eb78d8165419638b431dd92e3b6f0454763ca1）

HY-UX-DES-002 v1.3 已获单独生效批准；其余旧 `main` 各已生效修订在正式替换之前继续有效。批准设计目标或信息架构生效均不代表产品实现、体验验收或发布。
- [Runtime 交互设计入口](Runtime交互设计入口.md)（已生效）

## 已生效 V1.1 工作流与页面架构事实

- [V1.1 Designer/Runtime 产品工作流与页面架构](V1.1产品工作流与页面架构.md)（已生效，适用基线 V1.1.0.0）：Designer「运行设计」域、Runtime Role-aware Operations Workspace、五个跨 Feature 用户旅程、失败与降级 UX、行业模板差异与原型验收清单。

本文件是 V1.1 体验侧的产品级入口，语义来自 GitHub Issue `#2484`，其上溯 `#2457`–`#2474` 与 `#2475`。产品语义以《V1.1 产品详细设计基线》（HY-PROD-DESIGN-001）为准；本文件只定义工作流与页面架构，不新增产品语义，也不覆盖《Designer 信息架构与页面基线》已冻结的七工作区与 23 页面事实。

## 事实源边界

《Designer 信息架构与页面基线》承载已批准的七工作区、23 页面和稳定导航事实；合入 main 的 token/控件代码是当前精确机器事实；动态任务、Draft PR、原型和截图只作为范围、评审或验证输入。正式文档不复制具体 token 数值或 ProjectDocument 实例。

## 约束与限制

本类别不重新设计已冻结流程，不声明 #1018 Draft 已实现；Designer 多主题目标已批准，实际实现与生效仍按生命周期和真实证据处理。不授权新品牌、新 Runtime 主题/页面或真实现场写入。

## 相关文档与追踪

- [产品定义](../02-产品定义/README.md)
- [软件设计](../05-软件设计/README.md)
- [用户文档](../12-用户文档/README.md)
- GitHub Issue #930、#1041

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.3 | 2026-12-29 | 同步Designer已批准多主题体验原则及审查标准入口，未宣告生效 | 体验设计负责人 | 项目负责人批准设计原则及Checklist |
| 1.2 | 2026-08-31 | 增加 V1.1 Designer/Runtime 产品工作流与页面架构入口（HY-UX-WORKFLOW-001）并说明其与既有页面基线的关系 | 体验设计负责人 | 项目负责人 |
| 1.1 | 2026-07-30 | 登记 Designer 七工作区与 23 页面 canonical 基线 | 体验设计负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 收敛 P0-UX 四项体验事实源 | 体验设计负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立体验设计类别入口 | 文档治理负责人 | 项目负责人 |
