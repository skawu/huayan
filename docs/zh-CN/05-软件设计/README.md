---
doc_id: HY-DOC-CAT-05
title: 软件设计
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "1.4"
product_baseline: all
owner: software-design-owner
reviewers: [architecture-owner, requirements-owner, qa-owner]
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
  - "#948"
  - "#998"
  - "#1000"
  - "#1003"
  - "#1005"
  - "#1015"
generated_from: null
---

# 软件设计

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-05 | 1.4 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 软件设计负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

说明组件内部职责、状态、数据、契约、异常和可测试性。

## 适用范围

覆盖工程文档模型、模型资产、运行闭环、存储迁移、服务、Designer、Runtime、Adapter 和构建系统详细设计。

## 目标读者

架构师、开发工程师、测试工程师和维护者。

## 本类别内容

- [工程文档模型详细设计](工程文档模型详细设计.md)（已生效）
- [模型与资产详细设计](模型与资产详细设计.md)（已生效）
- [Designer 核心详细设计](Designer核心详细设计.md)（已生效）
- [Runtime 核心详细设计](Runtime核心详细设计.md)（已生效）
- [Huayan 构建系统设计](构建系统设计.md)（已生效，目标设计基线）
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
| 1.4 | 2026-07-29 | 根据 D6-1 将构建系统设计登记为已生效目标基线 | 软件设计负责人 | 项目负责人 |
| 1.3 | 2026-07-29 | 登记 C11 Runtime 核心详细设计并关闭 P0-SWD | 软件设计负责人 | 项目负责人 |
| 1.2 | 2026-07-29 | 登记 C10 Designer 核心详细设计 | 软件设计负责人 | 项目负责人 |
| 1.1 | 2026-07-29 | 登记 C9 模型与资产详细设计 | 软件设计负责人 | 项目负责人 |
| 1.0 | 2026-07-29 | 建立 C8 工程文档模型详细设计入口 | 软件设计负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立软件设计类别入口 | 文档治理负责人 | 待审核 |
| 0.2 | 2026-07-29 | 登记构建系统设计 | 文档治理负责人 | 待审核 |

