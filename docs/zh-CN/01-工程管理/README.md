---
doc_id: HY-DOC-CAT-01
title: 工程管理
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
owner: engineering-management-owner
reviewers:
  - documentation-governance-owner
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
  - "#969"
generated_from: null
---

# 工程管理

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-01 | 1.0 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 工程管理负责人 | 项目负责人 | 2026-07-29 | 2026-07-29 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 工程生命周期、配置、质量和风险管理的唯一正式入口。

## 适用范围

适用于跨版本长期有效的工程管理规则。周报、任务状态、个人交接、单次验证日志和动态风险项由 GitHub Issue/PR、工作流和发布记录管理，不进入本目录。

## 目标读者

项目负责人、工程负责人、产品与架构负责人、开发、QA、发布、文档治理人员和执行 Agent。

## 当前基线

| 主题 | 当前事实源 | 主要边界 |
|---|---|---|
| 生命周期裁剪 | [生命周期裁剪规范](生命周期裁剪规范.md) | 阶段、裁剪、分级、退出条件与追踪 |
| 配置管理 | [配置管理规范](配置管理规范.md) | 配置项、分支、变更、基线与审计 |
| 质量保证 | [软件质量保证规范](软件质量保证规范.md) | 质量活动、合并门禁、不符合项与证据 |
| 风险管理 | [风险管理规范](风险管理规范.md) | 风险方法、分级、处置、升级与关闭 |

四份规范共同构成 P0-ENG 工程管理基线；同名旧文档和 AI 治理文档只作为迁移输入，不得形成第二事实源。

## 当前态与目标态

- 当前态：稳定工程规则已收敛到本目录；实际任务、检查、构建和发布证据仍由对应机器源与 GitHub 记录提供。
- 目标态：后续需求、架构、测试、发布和安全基线完成后，本目录仅引用其正式入口，不复制领域规则或易漂移数据。

## 职责边界

- 产品定位、产品边界与路线图属于“02-产品定义”。
- 需求、架构和详细设计分别属于“03-需求规格”“04-系统架构”“05-软件设计”。
- 具体测试规格和验收结果属于“10-测试验收”。
- 版本策略、发布门禁和发布记录属于“11-版本发布”。
- 安全开发生命周期、威胁模型、依赖与许可证基线属于“08-安全合规”。
- AI Agent 专属执行规则只存在于 `AGENTS.md` 与 `.agents/`。
- 供应链专项治理归“08-安全合规”和“11-版本发布”后续基线，本批不建立第五份工程管理事实源。

## 约束与限制

本目录不得固化当前测试数量、CI job 清单、具体构建参数、运行配置值、动态风险表或版本任务队列。机器事实必须链接当前代码、Schema、CMake、工作流和测试。

## 相关文档与追踪

- [中文文档中心](../README.md)
- [事实源与基线管理规范](../00-文档治理/事实源与基线管理规范.md)
- `docs/manifest.yaml`
- `.github/documentation-restructuring/p0-coverage.yaml`
- GitHub Issue #969

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.0 | 2026-07-29 | 收敛 P0-ENG 四项正式基线并明确领域边界 | 工程管理负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立工程管理类别入口 | 文档治理负责人 | 待审核 |
