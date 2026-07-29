---
doc_id: HY-DOC-CAT-05
title: 软件设计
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
owner: software-design-owner
reviewers: []
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-07-29
review_due: 2027-01-29
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#932"
  - "#948"
generated_from: null
---

# 软件设计

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-05 | 0.2 | 草稿 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 软件设计负责人 | 项目负责人 | — | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

说明组件内部职责、状态、数据、契约、异常和可测试性。

## 适用范围

覆盖工程文档模型、模型资产、运行闭环、存储迁移、服务、Designer、Runtime、Adapter 和构建系统详细设计。

## 目标读者

架构师、开发工程师、测试工程师和维护者。

## 本类别内容

- [Huayan 构建系统设计](构建系统设计.md)（评审中）
- 软件设计总览、核心领域设计、服务详细设计及应用详细设计将在迁移任务中逐项登记。

## 约束与限制

字段级契约必须引用 `schemas/`，不得在文档中维护第二份字段事实。

## 相关文档与追踪

- [系统架构](../04-系统架构/README.md)
- `schemas/`
- GitHub Issue #932
- GitHub Issue #948

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.1 | 2026-07-28 | 建立软件设计类别入口 | 文档治理负责人 | 待审核 |
| 0.2 | 2026-07-29 | 登记构建系统设计 | 文档治理负责人 | 待审核 |

