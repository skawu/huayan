# Huayan Documentation Index

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/00-project/documentation-index_CN.md
> Issue: #443, #387

## 1. Purpose

This document is the top-level documentation index for Huayan after the documentation information-architecture re-baseline.

It prevents agents, contributors, and maintainers from using outdated roadmap, current-state, release, queue, architecture, or handoff documents as the current fact source.

## 2. Highest project definition

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

SCADA/HMI is only one runtime visualization, monitoring interaction, and delivery form inside Huayan. It must not be used as the top-level definition.

## 3. Primary entries

| Entry | Language | Purpose |
|---|---|---|
| `README.md` | EN | GitHub default root entry, role-based project overview |
| `README_CN.md` | CN | Chinese root entry |
| `docs/README.md` | EN | GitHub default documentation center entry |
| `docs/README_CN.md` | CN | Chinese documentation center entry |
| `AGENTS.md` | EN/CN mixed operational entry | AI agent unified entry |

## 4. Documentation classes

| Class | Directory | Audience |
|---|---|---|
| Project / Governance | `docs/00-project/` | Maintainer, PO, AI Agent |
| Product / Business | `docs/01-product/` | PO, evaluator, business owner |
| Roadmap / Planning | `docs/02-roadmap/` | PO, Release Manager, evaluator |
| Architecture / Model | `docs/03-architecture/` | Architect, developer, AI Agent |
| Development / Engineering | `docs/04-development/` | Developer, maintainer |
| AI Project OS | `docs/05-ai-project-os/` | AI Worker, PO Agent, maintainer |
| Design / UX / Assets | `docs/06-design/` | UI/UX, product, frontend developer |
| Release / QA | `docs/07-release/` | QA, Release Manager, user |
| Archive / Historical | `docs/archive/` | Maintainer, audit traceability |

## 5. Current documentation governance set

| Area | Document |
|---|---|
| Information architecture and bilingual rules | `docs/00-project/documentation-information-architecture_EN.md` |
| 信息架构与双语规则 | `docs/00-project/documentation-information-architecture_CN.md` |
| Governance standard | `docs/00-project/documentation-governance-standard.md` |
| Target tree | `docs/00-project/documentation-target-tree.md` |
| Migration plan | `docs/00-project/documentation-migration-plan.md` |
| Cleanup audit | `docs/00-project/documentation-cleanup-audit.md` |
| Decision log | `docs/00-project/decision-log.md` |

## 6. Current canonical reading order

### 6.1 Evaluator / Product / Business

1. `README.md` or `README_CN.md`
2. `docs/README.md` or `docs/README_CN.md`
3. `docs/01-product/product-rebaseline.md`
4. `docs/01-product/business-architecture.md`
5. `docs/02-roadmap/v0.1-runtime-release-gate.md`

### 6.2 Architect / Developer

1. `docs/03-architecture/project-document-model.md`
2. `docs/03-architecture/technical-architecture.md`
3. `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
4. `docs/04-development/local-build-test-baseline.md`
5. `tests/README.md`

### 6.3 AI Agent / Worker / PO Agent

1. `AGENTS.md`
2. `docs/05-ai-project-os/agent-handoff-index.md`
3. `docs/05-ai-project-os/po-worker-coordination-hard-gate.md`
4. `docs/05-ai-project-os/huayan-agent-context-pack.md`
5. Current GitHub Issue or PR

For high-risk tasks, also read the full AI Project OS documents referenced by `AGENTS.md` and `agent-handoff-index.md`.

### 6.4 QA / Release

1. `docs/02-roadmap/v0.1-runtime-release-gate.md`
2. `docs/07-release/`
3. `docs/04-development/local-build-test-baseline.md`
4. Release-specific validation reports when added

## 7. Bilingual naming rules

Root README exception:

```text
README.md       English GitHub default entry, exempt from _EN
README_CN.md    Chinese root entry
```

docs README exception:

```text
docs/README.md       English GitHub default docs entry, exempt from _EN
docs/README_CN.md    Chinese docs entry
```

Ordinary long-term documents:

```text
<topic>_CN.md
<topic>_EN.md
```

Existing unsuffixed long-term documents are migration debt and must be handled by future Atomic Tasks.

## 8. Documents that must not be treated as current fact source alone

The following document classes may be useful for traceability but cannot override the canonical set above:

- historical current-state documents;
- old release notes;
- old product roadmap files;
- old AI queue comments;
- archived process records;
- design handoff documents written before the architecture re-baseline;
- PRD files for older scoped UI tasks;
- documents under old directories awaiting migration.

## 9. Cleanup rule

No document should be deleted only because it is old. It must first be classified by the documentation migration plan or a dedicated cleanup audit.

Allowed actions:

- keep;
- update;
- translate / pair;
- rename;
- move-to-target-directory;
- move-to-archive;
- merge-into-canonical;
- delete-after-review.

Worker cleanup tasks must be created as separate Atomic Tasks after the audit list is accepted.

## 10. Completion scope of this document

This document indexes the documentation information-architecture baseline. It does not itself move, delete, or translate all old documents.
