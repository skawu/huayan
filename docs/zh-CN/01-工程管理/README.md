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
document_revision: "1.1"
product_baseline: all
owner: engineering-management-owner
reviewers:
  - documentation-governance-owner
approver: project-owner
approved_on: 2026-07-29
effective_on: 2026-07-29
last_reviewed: 2026-09-09
review_due: 2027-03-09
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#932"
  - "#969"
  - "#2434"
  - "#2435"
generated_from: null
---

# 工程管理

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-CAT-01 | 1.1 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 工程管理负责人 | 项目负责人 | 2026-07-29 | 2026-09-09 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 项目组织、工程生命周期、配置、质量和风险管理的唯一正式入口。

## 适用范围

适用于跨版本长期有效的项目组织与工程管理规则。周报、任务状态、个人交接、单次验证日志和动态风险项由 GitHub Issue/PR、工作流和发布记录管理，不进入本目录。

## 目标读者

项目总负责人、HR-01～HR-06 AI Owner、开发、QA、发布、文档治理人员和执行 Agent。

## 当前基线

| 主题 | 当前事实源 | 主要边界 |
|---|---|---|
| **项目组织与角色职责** | [项目组织与角色职责](项目组织与角色职责.md) | **HR-00～HR-06、HR-DEV-01、专业 Owner 映射、Authority、ownership 与 handoff** |
| 生命周期裁剪 | [生命周期裁剪规范](生命周期裁剪规范.md) | 阶段、裁剪、分级、退出条件与追踪 |
| 配置管理 | [配置管理规范](配置管理规范.md) | 配置项、分支、变更、基线与审计 |
| 质量保证 | [软件质量保证规范](软件质量保证规范.md) | 质量活动、合并门禁、不符合项与证据 |
| 风险管理 | [风险管理规范](风险管理规范.md) | 风险方法、分级、处置、升级与关闭 |

后四份规范共同构成 P0-ENG 工程管理规则基线；《项目组织与角色职责》是独立的**项目组织 Authority 落库**，上溯 GitHub #2434，不构成第五份 P0-ENG 技术规范，也不建立第二组织事实源。

## 当前态与目标态

- 当前态：稳定工程规则与项目角色入口已收敛到本目录；实际任务、检查、构建和发布证据仍由对应机器源与 GitHub 记录提供。
- 目标态：后续需求、架构、体验、测试、发布和安全基线持续消费统一 Role Registry，本目录只维护稳定项目组织入口和工程规则，不复制领域正文或易漂移数据。

## 职责边界

- 项目角色与 Authority 以[项目组织与角色职责](项目组织与角色职责.md)及上位 GitHub #2434 为准。
- 产品定位、产品边界与路线图属于“02-产品定义”，核心 HR Role 为 HR-01。
- 需求、架构和详细设计分别属于“03-需求规格”“04-系统架构”“05-软件设计”，需求映射 HR-01，架构/软件设计映射 HR-02。
- UX/UI、原型、设计系统、图标/图元与体验验收属于“06-体验设计”，核心 HR Role 为 HR-06。
- 具体测试规格和验收结果属于“10-测试验收”，核心 HR Role 为 HR-05。
- 版本策略、发布门禁和发布记录属于“11-版本发布”，核心 HR Role 为 HR-05。
- 安全开发生命周期、威胁模型、依赖与许可证基线属于“08-安全合规”；安全架构由 HR-02 主责，验证/发布合规由 HR-05 主责。
- 部署运维工程属于“09-部署运维”，工程机制映射 HR-04，发布放行仍归 HR-05。
- AI Agent 专属执行规则只存在于 `AGENTS.md` 与 `.agents/`，并必须机械识别 HR-01～HR-06。

## 约束与限制

本目录不得固化当前测试数量、CI job 清单、具体构建参数、运行配置值、动态风险表或版本任务队列。机器事实必须链接当前代码、Schema、CMake、工作流和测试。

## 相关文档与追踪

- [中文文档中心](../README.md)
- [项目组织与角色职责](项目组织与角色职责.md)
- [体验设计](../06-体验设计/README.md)
- [事实源与基线管理规范](../00-文档治理/事实源与基线管理规范.md)
- `docs/manifest.yaml`
- `.github/documentation-restructuring/p0-coverage.yaml`
- GitHub Issue #969、#2434、#2435

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 1.1 | 2026-09-09 | 增加项目组织与角色职责正式入口；纳入 HR-06 体验设计负责人和专业 Owner 映射 | 项目交付/文档治理负责人 | 项目总负责人（已批准 #2434） |
| 1.0 | 2026-07-29 | 收敛 P0-ENG 四项正式基线并明确领域边界 | 工程管理负责人 | 项目负责人 |
| 0.1 | 2026-07-28 | 建立工程管理类别入口 | 文档治理负责人 | 待审核 |
