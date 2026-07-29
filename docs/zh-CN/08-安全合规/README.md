---
doc_id: HY-DOC-CAT-08
title: 安全合规
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.0"
product_baseline: all
owner: security-compliance-owner
reviewers:
  - requirements-owner
  - architecture-owner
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
  - "#932"
  - "#991"
  - "#1026"
generated_from: null
---

# 安全合规

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-08 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 安全合规负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 产品安全、软件生命周期、威胁与供应链治理的唯一中央入口，并明确安全要求、仓库策略和版本证据之间的职责。

## 适用范围

覆盖 Designer、Runtime、平台服务、工程与资产、外部连接、扩展、AI、依赖、构建、发布、部署和漏洞响应。

## 目标读者

项目负责人、安全、产品、需求、架构、开发、测试、发布、交付、运维、法务和审计人员。

## 本类别内容

- [安全与合规适用性](安全与合规适用性.md)（已生效）
- [安全开发生命周期规范](安全开发生命周期规范.md)（已生效）
- [Huayan 威胁模型](Huayan威胁模型.md)（已生效）
- [依赖与许可证基线](依赖与许可证基线.md)（已生效）
- [安全需求](../03-需求规格/安全需求.md)规定“必须满足什么”。
- 根 `SECURITY.md` 规定漏洞披露与仓库级响应策略。

## 阅读顺序

1. 先用安全与合规适用性确认责任和声明边界。
2. 用威胁模型识别资产、信任边界和威胁。
3. 用安全开发生命周期把要求、控制和验证连接起来。
4. 涉及第三方内容时同时执行依赖与许可证基线。
5. 版本发布只引用实际产生的 L6 证据，不用目标规范冒充通过。

## 约束与限制

本类别不构成安全认证或法规符合性声明，不指定具体算法、扫描器、签名服务、漏洞平台或私密披露渠道。

## 相关文档与追踪

- [安全需求](../03-需求规格/安全需求.md)
- [系统架构](../04-系统架构/README.md)
- [测试验收](../10-测试验收/README.md)
- [版本发布](../11-版本发布/README.md)
- GitHub Issue #1026

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 建立 C13 安全合规入口并关闭 P0-SEC | 安全合规负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立安全合规类别入口 | 文档治理负责人 | 项目负责人 |
