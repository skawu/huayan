---
doc_id: HY-DOC-CAT-00
title: 文档治理
locale: zh-CN
document_type: category-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: current-and-target
document_revision: "0.4"
product_baseline: all
owner: documentation-governance-owner
reviewers: []
approver: project-owner
approved_on: null
effective_on: null
last_reviewed: 2026-09-15
review_due: null
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links: ["#932", "#965", "#1167"]
generated_from: null
---

# 文档治理

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-00 | 0.4 | 评审中 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 文档治理负责人 | 项目负责人 | 待批准 | 2026-09-15 |
<!-- DOC-CONTROL:END -->

## 目的

规定文档如何分类、编写、批准、变更、替代和保留。

## 适用范围

适用于中央正式文档、代码旁文档、机器事实源、译文和历史材料。

## 目标读者

所有文档责任人、评审人、维护者和自动化工具维护者。

## 规范与职责

| 文档 | 唯一职责 |
|---|---|
| [文档治理标准](文档治理标准.md) | 最高治理原则、不变量、责任和门禁 |
| [文档信息架构](文档信息架构.md) | L0～L6、十三类目录、角色路径和导航 |
| [文档分类与存放规则](文档分类与存放规则.md) | 中央文档、代码旁、机器源、协作和交付载体裁决 |
| [文档编号与元数据规范](文档编号与元数据规范.md) | 通用编号、字段和稳定枚举 |
| [文档状态与评审规范](文档状态与评审规范.md) | 生命周期、批准、替代、撤销、修订继承和复审 |
| [架构决策记录管理规范](架构决策记录管理规范.md) | ADR 注册、编号保留、并行冲突、决策生效和传播 |
| [文档编写规范](文档编写规范.md) | 文档外壳、正文、图表、引用和规范措辞 |
| [文档体系审查标准](文档体系审查标准.md) | 审查对象、十维度判据、严重度分级、证据要求、结论判定、路由闭环与审查周期 |
| [事实源与基线管理规范](事实源与基线管理规范.md) | 事实源登记、冲突裁决和基线冻结 |
| [多语言内容管理规范](多语言内容管理规范.md) | 中文源、受控译文、覆盖和陈旧管理 |
| [项目术语表](项目术语表.md) | 已批准术语的统一定义和来源 |
| [正式文档模板](模板/通用正式文档模板.md) | 统一外壳与专用正文骨架 |

## 约束与限制

本目录不得存放实际 ADR、动态任务、单次评审意见或项目进度。ADR 管理规范存放治理规则，具体 ADR 正文统一位于 `04-系统架构/ADR/`。

## 相关文档与追踪

- [中文文档中心](../README.md)
- `docs/manifest.yaml`
- `.github/architecture/adr-registry.json`
- GitHub Issue #932、#1167

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.4 | 2026-09-15 | 增加文档体系审查标准入口 | 文档治理负责人 | 评审中 |
| 0.3 | 2026-07-31 | 增加 ADR 注册、编号与并行变更治理入口 | 文档治理负责人 | 评审中 |
| 0.2 | 2026-07-29 | 建立九份治理规范职责导航 | 文档治理负责人 | 项目负责人（已通过） |
| 0.1 | 2026-07-28 | 建立文档治理类别入口 | 文档治理负责人 | 项目负责人（已通过） |
