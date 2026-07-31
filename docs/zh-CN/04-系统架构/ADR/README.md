---
doc_id: HY-ARCH-ADR-INDEX-001
title: Huayan 架构决策记录索引
locale: zh-CN
document_type: architecture-decision-index
source_role: derived
normative_level: informative
generation_mode: generated
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: current-and-target
document_revision: "1.0"
product_baseline: all
owner: architecture-owner
reviewers:
  - documentation-governance-owner
  - software-design-owner
  - qa-owner
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-07-31
review_due: null
classification: internal
retention_class: product-lifecycle
source_doc_id: HY-DOC-ADR-001
source_commit: null
supersedes: []
trace_links:
  - "#1167"
generated_from: .github/architecture/adr-registry.json
---

# Huayan 架构决策记录索引

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-ARCH-ADR-INDEX-001 | 1.0 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 待批准 | 2026-07-31 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 架构决策记录的统一阅读入口，展示已生效决策和已保留编号。编号分配与占用状态以 `.github/architecture/adr-registry.json` 为唯一机器事实源，本文不得独立分配编号。

<!-- ADR-REGISTRY:BEGIN -->

## 已生效架构决策

| 编号 | 决策 | 状态 | 责任追踪 |
|---|---|---|---|
| [ADR-HY-005](ADR-HY-005-C++20与Qt技术基线.md) | C++20、Qt 6.8 与后台无 Qt 技术基线 | 已生效 | #942 |
| [ADR-HY-006](ADR-HY-006-源码目录与进程边界.md) | 源码目录、复用代码与进程装配边界 | 已生效 | #942 |
| [ADR-HY-007](ADR-HY-007-服务能力与成熟度目录.md) | 服务能力、部署单元与成熟度目录 | 已生效 | #942 |
| [ADR-HY-008](ADR-HY-008-ProjectDocument持久化契约.md) | ProjectDocument 持久化契约与旧工程格式 | 已生效 | #942 |
| [ADR-HY-009](ADR-HY-009-模型体系总体设计基线.md) | 采用 Huayan 模型体系 V1.1 作为总体设计基线 | 已生效 | #1149 / #1150 |

## 已保留编号

已保留编号表示编号已经分配，不表示决策已批准或已生效。评审中 ADR 不进入“已生效架构决策”入口。

| 编号 | 目标决策 | 分配状态 | 文档状态 | 责任追踪 |
|---|---|---|---|---|
| ADR-HY-010 | IEC 61499 控制扩展边界与 4diac FORTE 采用策略 | 已保留 | 评审中 | #1148 / #1163 |
| ADR-HY-011 | 业务逻辑引擎定位与架构边界 | 已保留 | 评审中 | #1148 / #1163 |
| ADR-HY-012 | Kit 契约与内置资产唯一表示 | 已保留 | 评审中 | #1155 / #1166 |

<!-- ADR-REGISTRY:END -->

## 使用规则

1. 新 ADR 必须先按照《Huayan 架构决策记录管理规范》完成编号保留。
2. 不得根据目录中最大编号自行创建新 ADR。
3. 已保留编号不得被其他 Issue、分支或 PR 使用。
4. 只有已生效 ADR 才能进入系统架构当前决策入口。
5. 被替代或撤销 ADR 继续保留编号和历史入口，但退出当前决策清单。
6. 本索引由注册表派生，不得手工建立与注册表不一致的记录。

## 相关文档与追踪

- [系统架构](../README.md)
- [Huayan 架构决策记录管理规范](../../00-文档治理/架构决策记录管理规范.md)
- `.github/architecture/adr-registry.json`
- GitHub Issue #1167

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-31 | 建立已生效 ADR 与已保留编号的统一索引 | 架构负责人 | 评审中 |
