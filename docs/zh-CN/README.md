---
doc_id: HY-DOC-INDEX-ZH-001
title: Huayan 中文文档中心
locale: zh-CN
document_type: documentation-index
source_role: canonical
normative_level: informative
generation_mode: manual
lifecycle_code: effective
lifecycle: 已生效
implementation_scope: current-and-target
document_revision: "0.5"
product_baseline: all
owner: documentation-governance-owner
reviewers: []
approver: project-owner
approved_on: 2026-07-29
effective_on: 2026-07-29
last_reviewed: 2026-08-06
review_due: 2027-02-06
classification: internal
retention_class: product-lifecycle
source_doc_id: null
source_commit: null
supersedes: []
trace_links:
  - "#932"
  - "#965"
  - "#1209"
  - "#1212"
  - "#1282"
generated_from: null
---

# Huayan 中文文档中心

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| HY-DOC-INDEX-ZH-001 | 0.5 | 已生效 | Huayan 全生命周期 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 文档治理负责人 | 项目负责人 | 2026-07-29 | 2026-08-06 |
<!-- DOC-CONTROL:END -->

## 目的

提供 Huayan 中文正式文档的唯一 canonical 入口，并明确人类可读事实、机器事实与动态协作记录的边界。

## 适用范围

适用于产品、需求、架构、设计、开发、交付、测试、发布和用户信息。

## 目标读者

项目负责人、产品与架构负责人、开发、测试、交付、运维、用户和 AI Agent。

## 阅读路径

| 角色 | 建议入口 |
|---|---|
| 项目负责人 | [01-工程管理](01-工程管理/README.md) → [02-产品定义](02-产品定义/README.md) → [HY-OD-002 总体设计](04-系统架构/Huayan产品总体设计与系统架构设计文档.md) → [03-需求规格](03-需求规格/README.md) → [10-测试验收](10-测试验收/README.md) → [11-版本发布](11-版本发布/README.md) |
| 产品与业务 | [02-产品定义](02-产品定义/README.md) → [HY-OD-002 总体设计](04-系统架构/Huayan产品总体设计与系统架构设计文档.md) → [03-需求规格](03-需求规格/README.md) |
| 架构与开发 | [02-产品定义](02-产品定义/README.md) → [03-需求规格](03-需求规格/README.md) → [HY-OD-002 总体设计](04-系统架构/Huayan产品总体设计与系统架构设计文档.md) → [04-系统架构](04-系统架构/README.md) → [05-软件设计](05-软件设计/README.md) → [07-开发指南](07-开发指南/README.md) |
| 设计与体验 | [02-产品定义](02-产品定义/README.md) → [03-需求规格](03-需求规格/README.md) → [HY-OD-002 总体设计](04-系统架构/Huayan产品总体设计与系统架构设计文档.md) → [06-体验设计](06-体验设计/README.md)；涉及模型、工程或 Designer/Runtime 边界时再读[统一模型规范](04-系统架构/Huayan模型体系设计.md)和对应系统架构 |
| 安全与审计 | [02-产品定义](02-产品定义/README.md) → [03-需求规格](03-需求规格/README.md) → [HY-OD-002 总体设计](04-系统架构/Huayan产品总体设计与系统架构设计文档.md) → [08-安全合规](08-安全合规/README.md) → [04-系统架构](04-系统架构/README.md) → [10-测试验收](10-测试验收/README.md) |
| 交付与运维 | [02-产品定义](02-产品定义/README.md) → [HY-OD-002 总体设计](04-系统架构/Huayan产品总体设计与系统架构设计文档.md) → [09-部署运维](09-部署运维/README.md) → [12-用户文档](12-用户文档/README.md) |
| 测试与发布 | [02-产品定义](02-产品定义/README.md) → [03-需求规格](03-需求规格/README.md) → [HY-OD-002 总体设计](04-系统架构/Huayan产品总体设计与系统架构设计文档.md) → [10-测试验收](10-测试验收/README.md) → [11-版本发布](11-版本发布/README.md) |
| AI Agent | [根 AGENTS.md](../../AGENTS.md) → `.agents/` → 当前 Atomic Task → 本表对应的产品、需求、总体设计、模型和下位设计入口 |
| 治理与审计 | [00-文档治理](00-文档治理/README.md) → [01-工程管理](01-工程管理/README.md) → [08-安全合规](08-安全合规/README.md) |

## 专业设计前置规则

产品、架构、子系统、体验或跨域设计必须先建立任务所需的上位语义上下文，不得从局部代码或单份下位文档反向推导产品：

```text
产品定义与边界
→ 正式需求
→ HY-OD-002 产品总体设计与系统架构
→ 《Huayan 模型体系设计》（任务涉及模型、工程、数据、页面、行为、发布、Runtime 或资产时）
→ 对应系统架构与体验设计
→ 软件设计与开发指南
→ 代码、Schema、构建、部署与测试证据
```

HY-OD-002 用于建立综合上下文，不取代产品、需求、模型、ADR、专题架构、软件设计或机器事实源。局部实现和缺陷修复继续遵循最小必要阅读原则；一旦涉及产品定位、用户流程、模型语义、工程格式、跨模块契约或职责边界，必须回到上述链路。AI Agent 的执行指令优先级由根 `AGENTS.md` 和 `.agents/` 规定，不能替代产品事实源优先级。

## 事实源说明

- 本目录是当前唯一中文 canonical 文档树。
- 只有 `lifecycle_code: effective` 且 `source_role: canonical` 的文档可以作为当前正式人类可读事实源。
- 字段级契约以 `schemas/`、代码、构建配置和测试为优先事实源。
- 动态任务、进度、交接与验证证据进入 GitHub Issue/PR。
- 已下线路径由 `tools/docs/rules.json` 阻止回流。

## 约束与限制

本索引不得把草稿或评审中文档描述为已经生效；不得复制机器契约字段表。角色入口只规定阅读顺序，不取代各文档的适用范围、状态和权威关系。

## 相关文档与追踪

- [文档信息架构](00-文档治理/文档信息架构.md)
- [项目术语表](00-文档治理/项目术语表.md)
- [Huayan 产品定义](02-产品定义/Huayan产品定义.md)
- [HY-OD-002 产品总体设计与系统架构](04-系统架构/Huayan产品总体设计与系统架构设计文档.md)
- [Huayan 模型体系设计](04-系统架构/Huayan模型体系设计.md)
- `docs/manifest.yaml`
- `tools/docs/rules.json`
- GitHub Issue #932、#1209、#1212、#1282

## 修订记录

| 版本 | 日期 | 变更说明 | 编制/修改 | 审核 |
|---|---|---|---|---|
| 0.5 | 2026-08-06 | 将已生效 HY-OD-002 V2.1 纳入项目负责人、产品、架构、体验、安全、交付、测试和 AI Agent 阅读链 | 文档治理负责人 | 项目负责人（已批准） |
| 0.4 | 2026-08-03 | 统一专业读者与 AI Agent 的产品、需求、模型和下位设计前置阅读链 | 文档治理负责人 | 项目负责人 |
| 0.3 | 2026-07-30 | 完成 F4 入口切换，移除迁移态与旧路径依赖 | 文档治理负责人 | 项目负责人（已通过） |
| 0.2 | 2026-07-29 | 补齐项目负责人、安全审计和治理角色阅读路径 | 文档治理负责人 | 项目负责人（已通过） |
| 0.1 | 2026-07-28 | 建立 V7.1 中文目标入口 | 文档治理负责人 | 项目负责人（已通过） |
