---
doc_id: HY-DOC-ADR-INDEX
title: Huayan 架构决策记录索引
locale: zh-CN
document_type: index
source_role: canonical
normative_level: informative
generation_mode: generated
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current
document_revision: "1.0"
product_baseline: all
owner: architecture-owner
approver: project-owner
approved_on: 2026-08-04
effective_on: 2026-08-04
last_reviewed: 2026-08-04
review_due: 2027-02-03
classification: internal
retention_class: product-lifecycle
trace_links: ["#1167"]
---

# Huayan 架构决策记录索引

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-ADR-INDEX | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 | 项目负责人 | 2026-08-04 | 2026-08-04 |
<!-- DOC-CONTROL:END -->

## 目的

汇总已生效与已保留的架构决策记录（ADR），并维护编号、占用状态与责任追踪的统一入口。

## 适用范围

覆盖 Huayan 架构决策记录的导航、编号分配状态与生效/保留分类。

## 目标读者

架构、软件设计、开发、测试、交付与运维人员。

## 已生效架构决策

| ADR | 标题 | 关联 Issue / PR |
|---|---|---|
| [ADR-HY-005](ADR-HY-005-C++20与Qt技术基线.md) | C++20、Qt 6.8 与后台无 Qt 技术基线 | #942 /  |
| [ADR-HY-006](ADR-HY-006-源码目录与进程边界.md) | 源码目录、复用代码与进程装配边界 | #942 /  |
| [ADR-HY-007](ADR-HY-007-服务能力与成熟度目录.md) | 服务能力、部署单元与成熟度目录 | #942 /  |
| [ADR-HY-008](ADR-HY-008-ProjectDocument持久化契约.md) | ProjectDocument 持久化契约与旧工程格式 | #942 /  |
| [ADR-HY-009](ADR-HY-009-模型体系总体设计基线.md) | 采用 Huayan 模型体系 V1.1 作为总体设计基线 | #1149 / #1150 |
| [ADR-HY-010](ADR-HY-010-IEC61499控制扩展边界与4diacFORTE采用策略.md) | IEC 61499 控制扩展边界与 4diac FORTE 采用策略 | #1148 / #1163 |
| [ADR-HY-011](ADR-HY-011-业务逻辑引擎定位与架构边界.md) | 业务逻辑引擎定位与架构边界 | #1148 / #1163 |
| [ADR-HY-012](ADR-HY-012-Kit契约与内置资产唯一表示.md) | Kit 契约与内置资产唯一表示 | #1155 / #1166 |
| [ADR-HY-013](ADR-HY-013-架构内核定义与边界.md) | Huayan 架构内核定义与边界 | #1289 / #1290 |
| [ADR-HY-014](ADR-HY-014-能力引擎体系与准入标准.md) | Huayan 能力引擎体系与准入标准 | #1305 / #1306 |
| [ADR-HY-015](ADR-HY-015-统一身份版本与迁移兼容机制.md) | 统一身份、版本与迁移兼容机制 | #1315 / #2198 |
| [ADR-HY-016](ADR-HY-016-产品侧Agent语义接口面与只读边界.md) | 产品侧 Agent 语义接口面与只读边界 | #2798 / #2800 |

## 已保留编号

| ADR | 标题 | 关联 Issue / PR |
|---|---|---|


## 约束与限制

本索引由 `tools/docs/validate_adr_registry.py --write-index` 从 `.github/architecture/adr-registry.json` 生成，不得手工编辑正文表格。
只有已生效 ADR 才属于当前架构约束；已保留编号不得展开为已生效事实。

## 相关文档与追踪

- [架构决策记录管理规范](../../00-文档治理/架构决策记录管理规范.md)
- [ADR 注册表](../../../../.github/architecture/adr-registry.json)
- GitHub Issue #1167

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-08-04 | 由注册表生成初始索引 | 架构负责人 | 项目负责人 |

当前最大已分配编号：15，下一未分配编号：16。
