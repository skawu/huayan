# Huayan 文档盘点清单（Phase B�?

> Status: active
> Maintainer: Codex Worker
> Last updated: 2026-05-21
> Source Issue: #446

## 说明

本清单服务于 `#446` �?Phase B 盘点，只记录当前文档分类、入口、目录适配度、CN/EN Pair 状态和建议后续动作�?

本清单不执行迁移、删除、重命名或正文翻译�?

覆盖策略�?

- 覆盖 `README.md`、`README_CN.md`、`AGENTS.md`�?
- 覆盖 `docs/` 根入口、全部一级目�?README，以及一级目录关键文档�?
- 对未完全确认的条目标�?`unknown`，不猜测�?completed�?

## Inventory

| Current path | Title | Status | Language | Pair status | Document class | Primary audience | Target directory | Current directory valid | Entry reachable | Coupling risk | Recommended action | Notes |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `README.md` | Huayan Software | active | EN | paired | Project | 外部访客、贡献�?| `repo-root` | yes | root README | low | keep | GitHub 默认英文入口特例�?|
| `README_CN.md` | 华颜软件 | active | CN | paired | Project | 中文读者、贡献�?| `repo-root` | yes | root README | low | keep | �?`README.md` 成对�?|
| `AGENTS.md` | Huayan Agent Entry | canonical | CN | no-pair-required | AI Project OS | AI worker、PO 代理 | `repo-root` | yes | root README | low | keep | 仓库统一 AI 接手入口；中文优先，无需英文配对。 |
| `docs/README.md` | Huayan Documentation Center | canonical-draft | EN | paired | Project | 贡献者、worker | `docs/` | yes | root README | low | keep | 当前英文文档中心入口；与 `docs/README_CN.md` 成对�?|
| `docs/README_CN.md` | Huayan 文档中心 | canonical-draft | CN | paired | Project | 中文贡献者、worker | `docs/` | yes | root README | low | keep | 当前中文文档中心入口；与 `docs/README.md` 成对�?|
| ~~`docs/documentation-map.md`~~ | 文档导航 | archived | CN | missing-EN | �?| �?| `archive/documentation-map.md` | �?| �?| low | archived (moved) | 已归档至 `archive/documentation-map.md`�?612）。Docs 入口�?`docs/README.md` �?`documentation-index.md` 为准�?|
| `docs/00-project/README.md` | 00-project | active | CN | missing-EN | Project | 新接手贡献者、worker | `docs/00-project/` | yes | category README | low | update | 目录级入口有效，但未见成对英文版本�?|
| `docs/00-project/documentation-index.md` | Huayan Documentation Index | canonical-draft | EN | missing-CN | Project | PO、worker、贡献�?| `docs/00-project/` | yes | docs README | low | update | 当前为英文索引；与中文主文档体系存在语言不对称�?|
| `docs/00-project/documentation-information-architecture_CN.md` | Huayan 文档信息架构与双语规�?| canonical-draft | CN | paired | Project | PO、治�?worker、贡献�?| `docs/00-project/` | yes | docs README | medium | keep | 当前中文分类与双语规则来源；与英文版成对�?|
| `docs/00-project/documentation-information-architecture_EN.md` | Huayan Documentation Information Architecture and Bilingual Standard | canonical-draft | EN | paired | Project | PO、治�?worker、贡献�?| `docs/00-project/` | yes | docs README | medium | keep | 当前英文分类与双语规则来源；与中文版成对�?|
| `docs/00-project/documentation-governance-standard.md` | Huayan 文档治理标准 | canonical-draft | CN | missing-EN | Project | PO、治�?worker | `docs/00-project/` | yes | docs README | medium | keep | 当前文档治理基线�?|
| `docs/00-project/documentation-target-tree.md` | Huayan 文档目标目录结构 | canonical-draft | CN | missing-EN | Project | PO、治�?worker | `docs/00-project/` | yes | docs README | medium | keep | 定义目标树与目录职责�?|
| `docs/00-project/documentation-migration-plan.md` | Huayan 文档迁移、归档与删除计划 | canonical-draft | CN | missing-EN | Project | PO、治�?worker | `docs/00-project/` | yes | docs README | medium | keep | 定义 Phase 迁移与清理计划�?|
| `docs/00-project/current-state.md` | Huayan 当前状�?| historical-reference | CN | missing-EN | Project | 历史读者、PO | `docs/00-project/` | yes | category README | low | keep | 已声明只作历史参考�?|
| `docs/01-product/README.md` | 01-product | active | CN | missing-EN | Product | 产品、架构、贡献�?| `docs/01-product/` | yes | category README | low | update | 目录级说明有效�?|
| `docs/01-product/product-definition.md` | Huayan 产品定义 | canonical | CN | missing-EN | Product | PO、产品、架�?| `docs/01-product/` | yes | docs README | low | keep | 当前产品定义事实源�?|
| `docs/01-product/product-rebaseline.md` | Huayan Product Re-baseline | canonical-draft | EN | missing-CN | Product | PO、产品、架�?| `docs/01-product/` | yes | docs README | medium | translate-pair | 与中文主文档体系语言边界不一致�?|
| `docs/01-product/business-architecture.md` | Huayan Business Architecture | canonical | EN | missing-CN | Product | PO、架构、开�?| `docs/01-product/` | yes | docs README | medium | translate-pair | 当前 canonical，但缺中文配对�?|
| `docs/02-roadmap/v0.1-runtime-release-gate.md` | V0.1.0.0 Runtime 最小可信闭环发布门�?| canonical | CN | missing-EN | Roadmap | PO、发布负责人 | `docs/02-roadmap/` | yes | docs README | medium | keep | 当前 roadmap/release gate 核心文档；目录缺 README�?|
| `docs/03-architecture/technical-architecture.md` | Huayan Technical Architecture | canonical-draft | EN | missing-CN | Architecture | 架构师、开�?| `docs/03-architecture/` | yes | docs README | medium | translate-pair | 关键架构文档，语言配对缺失�?|
| `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` | Runtime Frontend / Backend / Communication Architecture | canonical | EN | missing-CN | Architecture | 架构师、开�?| `docs/03-architecture/` | yes | docs README | medium | translate-pair | 关键 runtime 架构文档，语言配对缺失�?|
| `docs/03-architecture/project-document-model.md` | ProjectDocument 顶层模型规范 | canonical | CN | missing-EN | Architecture | 架构师、开�?| `docs/03-architecture/` | yes | category README | medium | keep | 核心工程事实源模型文档�?|
| `docs/04-development/README.md` | 04-development | active | CN | missing-EN | Development | 开发者、审计�?| `docs/04-development/` | yes | category README | low | update | 目录级入口有效�?|
| `docs/04-development/local-build-test-baseline.md` | 本地构建�?CTest 最小验证基�?| canonical | CN | missing-EN | Development | 开发者、worker | `docs/04-development/` | yes | docs README | low | keep | 本地验证核心入口�?|
| `docs/04-development/ci-cost-and-trigger-strategy.md` | CI 成本与触发策�?| canonical | CN | missing-EN | Development | PO、开发�?| `docs/04-development/` | yes | docs README | low | keep | 与私有仓�?Actions 配额约束直接相关�?|
| `docs/04-development/agent-runtime-profiles.md` | Agent Runtime Profiles | active | EN | missing-CN | Development | AI worker | `docs/04-development/` | yes | docs README | low | translate-pair | 当前仍被接手索引引用�?|
| `docs/04-development/audit-system.md` | Huayan 项目审计制度 | canonical | CN | missing-EN | Development | PO、审计�?| `docs/04-development/` | yes | docs README | medium | keep | 审计制度有效，但目标版本描述较旧�?|
| `docs/05-ai-project-os/README.md` | Huayan AI Project OS 开发流程规�?| active | CN | missing-EN | AI Project OS | AI worker、PO 代理 | `docs/05-ai-project-os/` | yes | category README | medium | keep | AI Project OS 总入口�?|
| `docs/05-ai-project-os/agent-handoff-index.md` | Huayan AI Agent 接手索引 | canonical | CN | missing-EN | AI Project OS | �?AI worker | `docs/05-ai-project-os/` | yes | docs README | medium | keep | 当前接手索引�?|
| `docs/05-ai-project-os/ai-development-standard.md` | Huayan AI 开发规�?| canonical | CN | missing-EN | AI Project OS | AI worker、PO 代理 | `docs/05-ai-project-os/` | yes | docs README | high | keep | 当前 AI 执行总规范�?|
| `docs/05-ai-project-os/huayan-agent-context-pack.md` | Huayan Agent Context Pack | canonical | CN | missing-EN | AI Project OS | AI worker | `docs/05-ai-project-os/` | yes | docs README | medium | keep | 日常任务默认上下文入口�?|
| `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` | PO 代理�?worker 协调交互硬门�?| canonical | CN | missing-EN | AI Project OS | PO、PO 代理、worker | `docs/05-ai-project-os/` | yes | docs README | high | keep | 当前 PO 代理�?worker 协调硬门禁规则�?|
| `docs/05-ai-project-os/po-human-forwarding-protocol.md` | PO 人工转发指针规范 | canonical | CN | missing-EN | AI Project OS | PO、PO 代理、worker | `docs/05-ai-project-os/` | yes | category README | high | keep | 当前 GitHub 指针协作规范�?|
| `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md` | Atomic Task、Local Validation �?Branch Cleanup 规范 | canonical | CN | missing-EN | AI Project OS | AI worker、PO 代理 | `docs/05-ai-project-os/` | yes | docs README | high | keep | 当前 Atomic Task / branch-cleanup 规则�?|
| `docs/06-design/README.md` | docs/06-design/ �?设计系统与视觉规�?| canonical | CN | missing-EN | Design | 设计师、前端、产�?| `docs/06-design/` | yes | category README | low | keep | 当前设计目录入口�?|
| `docs/06-design/product-visual-baseline.md` | Product Visual Baseline | scoped-reference | CN | missing-EN | Design | 设计师、产�?| `docs/06-design/` | yes | category README | low | keep | 明确�?scoped-reference�?|
| `docs/06-design/product-design-system-v1.md` | Product Design System V1 | scoped-reference | CN | missing-EN | Design | 设计师、前�?| `docs/06-design/` | yes | category README | low | keep | 明确�?scoped-reference�?|
| `docs/07-release/README.md` | docs/07-release/ �?发布文档体系 | canonical | CN | missing-EN | Release | 发布负责人、PO | `docs/07-release/` | yes | category README | low | keep | 当前发布目录入口�?|
| `docs/07-release/release-gates-v1.md` | 华颜 V1.0.0.0 发布准入门槛 | unknown | CN | missing-EN | Release | 发布负责�?| `docs/07-release/` | migration-debt | category README | medium | archive | 仍是旧版 release gate 文档；`docs/product/` 路径引用已修复，但内容仍属后续清理债务�?|
| `docs/07-release/screenshot-and-visual-evidence-policy.md` | 华颜 V1.0.0.0 截图与视觉证据治理规�?| unknown | CN | missing-EN | Release | 发布负责人、设计师 | `docs/07-release/` | migration-debt | category README | medium | archive | 面向�?V1.0.0.0 发布体系�?|
| `docs/archive/design/README.md` | docs/archive/design/ �?归档设计交接文档 | archived | CN | archive-no-pair-required | Archive | 审计者、追溯读�?| `docs/archive/design/` | yes | no | low | keep | 归档说明清晰�?|
| `docs/archive/product/README.md` | docs/archive/product/ �?归档产品文档 | archived | CN | archive-no-pair-required | Archive | 审计者、追溯读�?| `docs/archive/product/` | yes | no | low | keep | 归档说明清晰�?|
| `docs/product/README.md` | docs/product/ �?superseded-directory | superseded | CN | archive-no-pair-required | Product | 历史读者、治�?worker | `docs/01-product/` | no | no | low | keep | 当前仅保留过�?README；剩余历史正文已迁入 `docs/archive/product/`�?|
| `docs/design/README.md` | docs/design/ �?superseded-directory | superseded | CN | archive-no-pair-required | Design | 历史读者、治�?worker | `docs/06-design/` | no | no | low | keep | 当前仅保留过�?README；设计正文已在更早批次进�?`docs/06-design/` �?`docs/archive/design/`�?|
| `docs/release/README.md` | docs/release/ �?旧发布文档目录（迁移期） | superseded | CN | archive-no-pair-required | Release | 历史读者、治�?worker | `docs/07-release/` | no | no | low | move | superseded-directory�?|
| `docs/developer/README.md` | docs/developer/ �?旧开发文档目录（迁移期） | superseded | CN | archive-no-pair-required | Development | 历史读者、治�?worker | `docs/04-development/` | no | no | medium | move | �?`04-development/`、`05-ai-project-os/` 内容耦合�?|
| `docs/architecture/README.md` | docs/architecture/ �?旧架构文档目录（迁移期） | superseded | CN | archive-no-pair-required | Architecture | 历史读者、治�?worker | `docs/03-architecture/`、`docs/04-development/`、`docs/archive/architecture/` | no | no | medium | move | �?`03-architecture/` current 架构、`04-development/` 工程规则并存，需按类型拆分�?|
| `docs/project-brain/README.md` | docs/project-brain/ �?旧项目脑文档目录（迁移期�?| superseded | CN | archive-no-pair-required | Project | 历史读者、治�?worker | `docs/00-project/`、`docs/01-product/`、`docs/02-roadmap/`、`docs/03-architecture/`、`docs/05-ai-project-os/`、`docs/archive/project-brain/` | no | no | high | archive | 仅保留过渡入口；有效内容已拆分到项目、产品、路线、架构、AI Project OS 与历史归档目录�?|
| `docs/ai-governance/README.md` | ai-governance/ �?旧目录（迁移期） | superseded | CN | archive-no-pair-required | AI Project OS | 历史读者、治�?worker | `docs/05-ai-project-os/`、`docs/archive/ai-governance/` | no | no | high | archive | 仅保留过渡入口；当前 AI 协作文档已由 `05-ai-project-os/` 承担，旧 AI 治理资料已迁�?`docs/archive/ai-governance/`�?|
| `docs/epics/README.md` | epics/ �?旧目录（迁移期） | superseded | CN | archive-no-pair-required | Roadmap | 历史读者、治�?worker | `docs/02-roadmap/`、`docs/archive/epics/` | no | no | medium | archive | 当前路线图入口在 `docs/02-roadmap/`；旧 Epic 与旧任务队列材料已迁�?`docs/archive/epics/`�?|
| `docs/records/README.md` | Huayan 角色记录目录 | active | CN | missing-EN | Archive | 历史读者、治�?worker | `docs/archive/` | no | no | medium | move | 当前命名与目标树不一致�?|
| `docs/roles/README.md` | roles/ �?旧目录（迁移期） | superseded | CN | archive-no-pair-required | AI Project OS | 历史读者、治�?worker | `docs/05-ai-project-os/worker-profiles/`、`docs/05-ai-project-os/`、`docs/archive/roles/` | no | no | medium | archive | 当前 worker / PO agent profile 已由 `worker-profiles/` 承担；旧角色卡片已迁�?`docs/archive/roles/`�?|
| `docs/user/README.md` | user/ �?旧目录（迁移期） | superseded | CN | archive-no-pair-required | Development | 历史读者、最终用�?| `docs/archive/` | no | no | medium | archive | 用户入口定位未重建�?|
| `docs/07-audits/README.md` | 07-audits - 旧审计目录（迁移期） | superseded | CN | archive-no-pair-required | Archive | 审计者、治�?worker | `docs/archive/audits/`、`docs/07-release/`、`docs/05-ai-project-os/`、`docs/00-project/` | no | no | medium | archive | 当前只保�?superseded 过渡 README；历史审计记录进�?`docs/archive/audits/`，当前发布验收、AI 协作规则与项目治理事实源分别�?`docs/07-release/`、`docs/05-ai-project-os/` �?`docs/00-project/`�?|
| `docs/02-architecture/README.md` | 02-architecture | active | CN | missing-EN | Architecture | 历史读者、治�?worker | `docs/03-architecture/` | no | no | medium | move | 与目标树编号冲突�?|
| `docs/03-design/README.md` | 03-design | active | CN | missing-EN | Design | 历史读者、治�?worker | `docs/06-design/` | no | no | medium | move | 与目标树编号冲突�?|
| `docs/06-epics/README.md` | 06-epics - 旧编�?Epic 目录（迁移期�?| superseded | CN | archive-no-pair-required | Roadmap | 历史读者、治�?worker | `docs/02-roadmap/`、`docs/archive/epics/` | no | no | medium | archive | 当前只保�?superseded 过渡 README；current roadmap / release-gate 入口�?`docs/02-roadmap/`，历�?Epic 与旧队列材料进入 `docs/archive/epics/`�?|
| `docs/08-records/README.md` | 08-records - 旧执行记录目录（迁移期） | superseded | CN | archive-no-pair-required | Archive | 历史读者、治�?worker | `docs/archive/records/`、GitHub Issue / PR | no | no | medium | archive | 当前只保�?superseded 过渡 README；历史执行记录与状态快照进�?`docs/archive/records/`，当前任务事实源仍以 GitHub Issue / PR 为准�?|
| `docs/09-archive/README.md` | 09-archive | active | CN | missing-EN | Archive | 历史读者、治�?worker | `docs/archive/` | no | no | low | move | 与目标树中的 `docs/archive/` 并存�?|

## 缺失或待核实入口

| Path / reference | Type | Observation | Suggested follow-up |
|---|---|---|---|
| `docs/archive/README.md` | missing directory README | `docs/archive/` 目录存在，但缺少总入�?README�?| `update` |

## 已知风险

- 远端 `AGENTS.md`、`docs/README.md` 与当前树在本次盘点核对的必读文件上已对齐；剩余缺口主要是目录结构而非引用缺失�?
- 当前 docs 树同时存在目标树目录、旧迁移目录和编号冲突目录，目录/内容耦合风险仍为中高�?
- 多篇 canonical �?canonical-draft 文档仍为 EN 单篇，CN/EN Pair 不完整�?
