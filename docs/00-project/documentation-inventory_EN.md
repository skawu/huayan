# Huayan Documentation Inventory (Phase B)

> Status: active
> Maintainer: Codex Worker
> Last updated: 2026-05-21
> Source Issue: #446

## Notes

This inventory serves Phase B of `#446`. It records current document classes, entry reachability, directory fitness, CN/EN pair status, and recommended follow-up actions.

This document does not execute moves, deletions, renames, or body translation.

Coverage policy:

- Covers `README.md`, `README_CN.md`, and `AGENTS.md`.
- Covers the `docs/` root entry, every first-level directory README, and key first-level documents.
- Marks uncertain items as `unknown` instead of guessing completion.

## Inventory

| Current path | Title | Status | Language | Pair status | Document class | Primary audience | Target directory | Current directory valid | Entry reachable | Coupling risk | Recommended action | Notes |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| `README.md` | Huayan Software | active | EN | paired | Project | external visitors, contributors | `repo-root` | yes | root README | low | keep | GitHub default English entry exception. |
| `README_CN.md` | 华颜软件 | active | CN | paired | Project | Chinese readers, contributors | `repo-root` | yes | root README | low | keep | Paired with `README.md`. |
| `AGENTS.md` | Huayan Agent Entry | active | EN | missing-CN | AI Project OS | AI workers, PO agent | `repo-root` | yes | root README | medium | update | Unified AI onboarding entry at repo root; Chinese pair is missing. |
| `docs/README.md` | Huayan Documentation Center | canonical-draft | EN | paired | Project | contributors, workers | `docs/` | yes | root README | low | keep | Current English documentation-hub entry; paired with `docs/README_CN.md`. |
| `docs/README_CN.md` | Huayan 文档中心 | canonical-draft | CN | paired | Project | Chinese contributors, workers | `docs/` | yes | root README | low | keep | Current Chinese documentation-hub entry; paired with `docs/README.md`. |
| `docs/documentation-map.md` | 文档导航 | unknown | CN | missing-EN | Project | historical readers | `docs/00-project/` | no | no | low | delete-candidate | Overlaps with `docs/README.md` and `documentation-index.md`. |
| `docs/00-project/README.md` | 00-project | active | CN | missing-EN | Project | new contributors, workers | `docs/00-project/` | yes | category README | low | update | Valid category-level entry, but no English pair is present. |
| `docs/00-project/documentation-index.md` | Huayan Documentation Index | canonical-draft | EN | missing-CN | Project | PO, workers, contributors | `docs/00-project/` | yes | docs README | low | update | Current index is English-only and asymmetric with the Chinese-first doc system. |
| `docs/00-project/documentation-information-architecture_CN.md` | Huayan Documentation Information Architecture and Bilingual Standard | canonical-draft | CN | paired | Project | PO, governance workers, contributors | `docs/00-project/` | yes | docs README | medium | keep | Current Chinese classification and bilingual-rule source; paired with the English version. |
| `docs/00-project/documentation-information-architecture_EN.md` | Huayan Documentation Information Architecture and Bilingual Standard | canonical-draft | EN | paired | Project | PO, governance workers, contributors | `docs/00-project/` | yes | docs README | medium | keep | Current English classification and bilingual-rule source; paired with the Chinese version. |
| `docs/00-project/documentation-governance-standard.md` | Huayan 文档治理标准 | canonical-draft | CN | missing-EN | Project | PO, governance workers | `docs/00-project/` | yes | docs README | medium | keep | Current documentation governance baseline. |
| `docs/00-project/documentation-target-tree.md` | Huayan 文档目标目录结构 | canonical-draft | CN | missing-EN | Project | PO, governance workers | `docs/00-project/` | yes | docs README | medium | keep | Defines the target tree and directory responsibilities. |
| `docs/00-project/documentation-migration-plan.md` | Huayan 文档迁移、归档与删除计划 | canonical-draft | CN | missing-EN | Project | PO, governance workers | `docs/00-project/` | yes | docs README | medium | keep | Defines phase-based migration and cleanup work. |
| `docs/00-project/current-state.md` | Huayan 当前状态 | historical-reference | CN | missing-EN | Project | historical readers, PO | `docs/00-project/` | yes | category README | low | keep | Explicitly marked as historical reference only. |
| `docs/01-product/README.md` | 01-product | active | CN | missing-EN | Product | product, architecture, contributors | `docs/01-product/` | yes | category README | low | update | Valid category-level overview. |
| `docs/01-product/product-definition.md` | Huayan 产品定义 | canonical | CN | missing-EN | Product | PO, product, architecture | `docs/01-product/` | yes | docs README | low | keep | Current product-definition fact source. |
| `docs/01-product/product-rebaseline.md` | Huayan Product Re-baseline | canonical-draft | EN | missing-CN | Product | PO, product, architecture | `docs/01-product/` | yes | docs README | medium | translate-pair | Not aligned with the Chinese-first canonical documentation boundary. |
| `docs/01-product/business-architecture.md` | Huayan Business Architecture | canonical | EN | missing-CN | Product | PO, architecture, development | `docs/01-product/` | yes | docs README | medium | translate-pair | Canonical document with no Chinese pair. |
| `docs/02-roadmap/v0.1-runtime-release-gate.md` | V0.1.0.0 Runtime 最小可信闭环发布门槛 | canonical | CN | missing-EN | Roadmap | PO, release owners | `docs/02-roadmap/` | yes | docs README | medium | keep | Core roadmap/release-gate document; directory has no README. |
| `docs/03-architecture/technical-architecture.md` | Huayan Technical Architecture | canonical-draft | EN | missing-CN | Architecture | architects, developers | `docs/03-architecture/` | yes | docs README | medium | translate-pair | Key architecture document with missing Chinese pair. |
| `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` | Runtime Frontend / Backend / Communication Architecture | canonical | EN | missing-CN | Architecture | architects, developers | `docs/03-architecture/` | yes | docs README | medium | translate-pair | Key runtime architecture document with missing Chinese pair. |
| `docs/03-architecture/project-document-model.md` | ProjectDocument 顶层模型规范 | canonical | CN | missing-EN | Architecture | architects, developers | `docs/03-architecture/` | yes | category README | medium | keep | Core engineering fact-source model document. |
| `docs/04-development/README.md` | 04-development | active | CN | missing-EN | Development | developers, auditors | `docs/04-development/` | yes | category README | low | update | Valid category-level entry. |
| `docs/04-development/local-build-test-baseline.md` | 本地构建与 CTest 最小验证基线 | canonical | CN | missing-EN | Development | developers, workers | `docs/04-development/` | yes | docs README | low | keep | Core local-validation entry. |
| `docs/04-development/ci-cost-and-trigger-strategy.md` | CI 成本与触发策略 | canonical | CN | missing-EN | Development | PO, developers | `docs/04-development/` | yes | docs README | low | keep | Directly tied to private-repo Actions quota constraints. |
| `docs/04-development/agent-runtime-profiles.md` | Agent Runtime Profiles | active | EN | missing-CN | Development | AI workers | `docs/04-development/` | yes | docs README | low | translate-pair | Still referenced by the onboarding index. |
| `docs/04-development/audit-system.md` | Huayan 项目审计制度 | canonical | CN | missing-EN | Development | PO, auditors | `docs/04-development/` | yes | docs README | medium | keep | Audit system is valid, though its target-version framing is older. |
| `docs/05-ai-project-os/README.md` | Huayan AI Project OS 开发流程规范 | active | CN | missing-EN | AI Project OS | AI workers, PO agent | `docs/05-ai-project-os/` | yes | category README | medium | keep | Top-level AI Project OS entry. |
| `docs/05-ai-project-os/agent-handoff-index.md` | Huayan AI Agent 接手索引 | canonical | CN | missing-EN | AI Project OS | new AI workers | `docs/05-ai-project-os/` | yes | docs README | medium | keep | Current onboarding index. |
| `docs/05-ai-project-os/ai-development-standard.md` | Huayan AI 开发规范 | canonical | CN | missing-EN | AI Project OS | AI workers, PO agent | `docs/05-ai-project-os/` | yes | docs README | high | keep | Current top-level AI execution standard. |
| `docs/05-ai-project-os/huayan-agent-context-pack.md` | Huayan Agent Context Pack | canonical | CN | missing-EN | AI Project OS | AI workers | `docs/05-ai-project-os/` | yes | docs README | medium | keep | Default context entry for routine work. |
| `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` | PO Agent and Worker Coordination Hard Gate | canonical | CN | missing-EN | AI Project OS | PO, PO agent, workers | `docs/05-ai-project-os/` | yes | docs README | high | keep | Current hard-gate rule for PO-agent and worker coordination. |
| `docs/05-ai-project-os/po-human-forwarding-protocol.md` | PO 人工转发指针规范 | canonical | CN | missing-EN | AI Project OS | PO, PO agent, workers | `docs/05-ai-project-os/` | yes | category README | high | keep | Current GitHub-pointer coordination protocol. |
| `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md` | Atomic Task、Local Validation 与 Branch Cleanup 规范 | canonical | CN | missing-EN | AI Project OS | AI workers, PO agent | `docs/05-ai-project-os/` | yes | docs README | high | keep | Current Atomic Task / branch-cleanup rules. |
| `docs/06-design/README.md` | docs/06-design/ — 设计系统与视觉规范 | canonical | CN | missing-EN | Design | designers, frontend, product | `docs/06-design/` | yes | category README | low | keep | Current design-directory entry. |
| `docs/06-design/product-visual-baseline.md` | Product Visual Baseline | scoped-reference | CN | missing-EN | Design | designers, product | `docs/06-design/` | yes | category README | low | keep | Explicitly marked as scoped-reference. |
| `docs/06-design/product-design-system-v1.md` | Product Design System V1 | scoped-reference | CN | missing-EN | Design | designers, frontend | `docs/06-design/` | yes | category README | low | keep | Explicitly marked as scoped-reference. |
| `docs/07-release/README.md` | docs/07-release/ — 发布文档体系 | canonical | CN | missing-EN | Release | release owners, PO | `docs/07-release/` | yes | category README | low | keep | Current release-directory entry. |
| `docs/07-release/release-gates-v1.md` | 华颜 V1.0.0.0 发布准入门槛 | unknown | CN | missing-EN | Release | release owners | `docs/07-release/` | migration-debt | category README | medium | archive | Legacy release-gate document; the `docs/product/` path reference was fixed, but the content still remains cleanup debt. |
| `docs/07-release/screenshot-and-visual-evidence-policy.md` | 华颜 V1.0.0.0 截图与视觉证据治理规则 | unknown | CN | missing-EN | Release | release owners, designers | `docs/07-release/` | migration-debt | category README | medium | archive | Bound to the older V1.0.0.0 release system. |
| `docs/archive/design/README.md` | docs/archive/design/ — 归档设计交接文档 | archived | CN | archive-no-pair-required | Archive | auditors, traceability readers | `docs/archive/design/` | yes | no | low | keep | Archive intent is clear. |
| `docs/archive/product/README.md` | docs/archive/product/ — 归档产品文档 | archived | CN | archive-no-pair-required | Archive | auditors, traceability readers | `docs/archive/product/` | yes | no | low | keep | Archive intent is clear. |
| `docs/product/README.md` | docs/product/ — superseded-directory | superseded | CN | archive-no-pair-required | Product | historical readers, governance workers | `docs/01-product/` | no | no | low | keep | Transition README only; remaining historical product bodies were moved to `docs/archive/product/`. |
| `docs/design/README.md` | docs/design/ — superseded-directory | superseded | CN | archive-no-pair-required | Design | historical readers, governance workers | `docs/06-design/` | no | no | low | keep | Transition README only; design bodies had already been moved earlier into `docs/06-design/` or `docs/archive/design/`. |
| `docs/release/README.md` | docs/release/ — 旧发布文档目录（迁移期） | superseded | CN | archive-no-pair-required | Release | historical readers, governance workers | `docs/07-release/` | no | no | low | move | Superseded directory. |
| `docs/developer/README.md` | docs/developer/ — 旧开发文档目录（迁移期） | superseded | CN | archive-no-pair-required | Development | historical readers, governance workers | `docs/04-development/` | no | no | medium | move | Coupled with both `04-development/` and `05-ai-project-os/`. |
| `docs/architecture/README.md` | docs/architecture/ — 旧架构文档目录（迁移期） | superseded | CN | archive-no-pair-required | Architecture | historical readers, governance workers | `docs/03-architecture/`, `docs/04-development/`, `docs/archive/architecture/` | no | no | medium | move | Coexists with current `03-architecture/` architecture facts and `04-development/` engineering-rule material, so it should be split by type. |
| `docs/project-brain/README.md` | docs/project-brain/ — 旧项目脑文档目录（迁移期） | superseded | CN | archive-no-pair-required | Project | historical readers, governance workers | `docs/00-project/`, `docs/01-product/`, `docs/02-roadmap/`, `docs/03-architecture/`, `docs/05-ai-project-os/`, `docs/archive/project-brain/` | no | no | high | archive | Transition entry only; active content has been split into project, product, roadmap, architecture, AI Project OS, and historical archive directories. |
| `docs/ai-governance/README.md` | ai-governance/ — 旧目录（迁移期） | superseded | CN | archive-no-pair-required | AI Project OS | historical readers, governance workers | `docs/05-ai-project-os/`, `docs/archive/ai-governance/` | no | no | high | archive | Transition entry only; current AI collaboration docs live in `05-ai-project-os/`, and legacy AI governance materials moved to `docs/archive/ai-governance/`. |
| `docs/epics/README.md` | epics/ — 旧目录（迁移期） | superseded | CN | archive-no-pair-required | Roadmap | historical readers, governance workers | `docs/02-roadmap/`, `docs/archive/epics/` | no | no | medium | archive | Current roadmap entry is `docs/02-roadmap/`; legacy epics and old task-queue materials moved to `docs/archive/epics/`. |
| `docs/records/README.md` | Huayan 角色记录目录 | active | CN | missing-EN | Archive | historical readers, governance workers | `docs/archive/` | no | no | medium | move | Current naming does not fit the target tree. |
| `docs/roles/README.md` | roles/ — 旧目录（迁移期） | superseded | CN | archive-no-pair-required | AI Project OS | historical readers, governance workers | `docs/05-ai-project-os/worker-profiles/`, `docs/05-ai-project-os/`, `docs/archive/roles/` | no | no | medium | archive | Current worker and PO agent profiles live under `worker-profiles/`; legacy role cards moved to `docs/archive/roles/`. |
| `docs/user/README.md` | user/ — 旧目录（迁移期） | superseded | CN | archive-no-pair-required | Development | historical readers, end users | `docs/archive/` | no | no | medium | archive | User-entry positioning has not been rebuilt yet. |
| `docs/07-audits/README.md` | 07-audits - legacy audit directory (migration) | superseded | CN | archive-no-pair-required | Archive | auditors, governance workers | `docs/archive/audits/`, `docs/07-release/`, `docs/05-ai-project-os/`, `docs/00-project/` | no | no | medium | archive | Now reduced to a superseded transition README only; historical audit records moved to `docs/archive/audits/`, while current release acceptance, AI-collaboration rules, and project-governance fact sources live in `docs/07-release/`, `docs/05-ai-project-os/`, and `docs/00-project/`. |
| `docs/02-architecture/README.md` | 02-architecture | active | CN | missing-EN | Architecture | historical readers, governance workers | `docs/03-architecture/` | no | no | medium | move | Numbering conflicts with the target tree. |
| `docs/03-design/README.md` | 03-design | active | CN | missing-EN | Design | historical readers, governance workers | `docs/06-design/` | no | no | medium | move | Numbering conflicts with the target tree. |
| `docs/06-epics/README.md` | 06-epics - legacy numbered Epic directory (migration) | superseded | CN | archive-no-pair-required | Roadmap | historical readers, governance workers | `docs/02-roadmap/`, `docs/archive/epics/` | no | no | medium | archive | Now reduced to a superseded transition README only; current roadmap / release-gate entry is `docs/02-roadmap/`, and historical Epic or old queue material belongs in `docs/archive/epics/`. |
| `docs/08-records/README.md` | 08-records - legacy execution-record directory (migration) | superseded | CN | archive-no-pair-required | Archive | historical readers, governance workers | `docs/archive/records/`, GitHub Issue / PR | no | no | medium | archive | Now reduced to a superseded transition README only; historical execution records and snapshots moved to `docs/archive/records/`, while current task facts remain in GitHub Issues / PRs. |
| `docs/09-archive/README.md` | 09-archive | active | CN | missing-EN | Archive | historical readers, governance workers | `docs/archive/` | no | no | low | move | Coexists with the target-tree `docs/archive/`. |

## Missing or unresolved entries

| Path / reference | Type | Observation | Suggested follow-up |
|---|---|---|---|
| `docs/archive/README.md` | missing directory README | `docs/archive/` exists but has no top-level README entry. | `update` |

## Known risks

- Remote `AGENTS.md`, `docs/README.md`, and the current tree are aligned on the mandatory-reading files checked by this inventory; remaining gaps are structural rather than missing-reference facts.
- The current docs tree still mixes target-tree directories, legacy migration directories, and numbering-conflict directories, so directory/content coupling risk remains medium to high.
- Several canonical or canonical-draft documents are still EN-only and do not yet have complete CN/EN pairs.
