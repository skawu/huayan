---
doc_id: HY-DOC-CAT-04
title: 系统架构
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: draft
lifecycle: 草稿
implementation_scope: current-and-target
document_revision: "0.2"
product_baseline: all
owner: architecture-owner
reviewers: []
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-07-29
review_due: 2027-01-28
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#932", "#942"]
generated_from: null
---

# 系统架构

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-04 | 0.2 | 草稿 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | — | 2026-07-28 |
<!-- DOC-CONTROL:END -->

## 目的

通过受控视角、视图、模型和决策说明 Huayan 如何满足系统需求。

## 适用范围

覆盖上下文、逻辑、进程、数据、集成、部署、模型驱动核心、Designer、Runtime 和服务架构。

## 目标读者

架构负责人、技术负责人、开发、测试、交付和运维人员。

## 本类别内容

架构总览、原则与约束、主要架构视图、服务目录、质量属性评估和 ADR。

阶段 B 已生效的事实基线：

- [ADR-HY-005：C++20、Qt 6.8 与后台无 Qt 技术基线](ADR/ADR-HY-005-C++20与Qt技术基线.md)
- [ADR-HY-006：源码目录、复用代码与进程装配边界](ADR/ADR-HY-006-源码目录与进程边界.md)
- [ADR-HY-007：服务能力、部署单元与成熟度目录](ADR/ADR-HY-007-服务能力与成熟度目录.md)
- [ADR-HY-008：ProjectDocument 持久化契约与旧工程格式](ADR/ADR-HY-008-ProjectDocument持久化契约.md)

## 约束与限制

本目录不得接收单服务类级设计、构建命令或操作手册。

## 相关文档与追踪

- [需求规格](../03-需求规格/README.md)
- [软件设计](../05-软件设计/README.md)
- GitHub Issue #932
- GitHub Issue #942

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.2 | 2026-07-29 | 登记阶段 B 已生效 ADR 入口 | 架构负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立系统架构类别入口 | 文档治理负责人 | 待审核 |
