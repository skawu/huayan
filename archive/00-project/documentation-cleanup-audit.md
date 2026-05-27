# Huayan Documentation Cleanup Audit

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #372
> Related PR / Issue: #370 / #368 / #259 / #260

## 1. Purpose

This document records the Phase 1 documentation audit after the Huayan architecture re-baseline.

The goal is not to delete documents immediately. The goal is to classify documents, prevent outdated materials from being treated as current fact sources, and split safe cleanup tasks after the audit is accepted.

## 2. Audit Principles

1. GitHub latest `main`, open PRs, open Issues and canonical documents are the current fact source.
2. Old roadmap, release, queue and current-state documents may contain useful history, but cannot override current canonical documents.
3. No bulk deletion is allowed in Phase 1.
4. A document can be outdated without being useless; it may need a superseded header or archive move instead of deletion.
5. Worker cleanup must be split into Atomic Tasks after this audit is merged.

## 3. Status and Action Legend

### Status

| Status | Meaning |
|---|---|
| canonical | Current binding fact source |
| active | Current useful working document, subordinate to canonical docs |
| draft | Proposal or planning document not yet final |
| superseded | Replaced by a newer canonical or active document |
| archived | Historical reference only |
| delete-candidate | Likely invalid or redundant; deletion requires separate review |

### Recommended Action

| Action | Meaning |
|---|---|
| keep | keep as-is for now |
| update | update content/header/links |
| add-superseded-header | keep but clearly mark as replaced |
| move-to-archive | move under `docs/archive/` with reason |
| merge-into-canonical | extract useful content into a canonical document |
| delete-after-review | remove only after separate Atomic Task and review |

## 4. Canonical Documents to Keep

| Path | Status | Conflicts with #370? | Recommended action | Notes |
|---|---|---:|---|---|
| `README.md` | active | partial | update | Already uses new positioning, but architecture section still describes compact V0.1 Runtime and should link to new architecture docs. |
| `AGENTS.md` | canonical | no | keep | Current AI entry; already states Huayan top-level definition and completion rule. |
| `docs/00-project/documentation-index.md` | canonical-draft | no | keep | New Phase 1 entry created by #372. |
| `docs/01-product/product-rebaseline.md` | canonical | no | keep | Product baseline remains current; should be linked from README and documentation index. |
| `docs/01-product/business-architecture.md` | canonical | no | keep | Added by #370; primary business architecture fact source. |
| `docs/03-architecture/technical-architecture.md` | canonical | no | keep | Added by #370; primary technical architecture fact source. |
| `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` | canonical | no | keep | Added by #370; title/path still contains MQTT for traceability, but content now treats MQTT as candidate communication method. |
| `docs/03-architecture/project-document-model.md` | canonical | no | keep | Engineering model fact source. |
| `docs/02-roadmap/v0.1-runtime-release-gate.md` | canonical | no | keep | Current V0.1 gate; states V0.1 is not the same as full release. |
| `docs/05-ai-project-os/agent-handoff-index.md` | canonical | no | keep | AI onboarding index; should reference the documentation index in a later update. |
| `docs/05-ai-project-os/huayan-agent-context-pack.md` | canonical | no | update | Should include new documentation index and #370 architecture docs in the compressed context. |
| `docs/05-ai-project-os/ai-development-standard.md` | canonical | no | keep | AI development rule source. |
| `docs/05-ai-project-os/po-human-forwarding-protocol.md` | canonical | no | keep | PO forwarding protocol. |
| `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md` | canonical | no | keep | Atomic Task and branch cleanup source. |

## 5. Documents Requiring Update

| Path | Current risk | Recommended action | Reason |
|---|---|---|---|
| `README.md` | Architecture section still presents V0.1 compact Runtime as the main architecture; documentation table does not include the new business/technical architecture docs. | update | Keep quickstart and V0.1 content, but add links to #370 canonical docs and clarify V0.1 compact loop vs target architecture. |
| `README_CN.md` | likely mirrors README and may miss #370 architecture docs. | update | Must align Chinese entry with the English README and new project positioning. |
| `docs/00-project/project-positioning.md` | still says Huayan starts from HMI/SCADA and uses the older phrase `模型驱动分布式工业应用平台`. | update | Should align with new top-level wording: `面向工业现场与工程交付的模型驱动工业应用平台`. |
| `docs/00-project/project-constitution.md` | handoff references must stay aligned with the current `00-project/` and `01-product/` paths, and Designer wording must remain consistent with #370. | update | Preserve non-drift principles while keeping handoff paths and Designer wording current. |
| `docs/00-project/current-state.md` | already historical-reference but contains old version/P0 blockers and old V1.1 focus. | add-superseded-header or move-to-archive | It should not remain in primary onboarding path after documentation index exists. |
| `docs/05-ai-project-os/agent-handoff-index.md` | required reading still includes `current-state.md`; may over-prioritize older docs for new agents. | update | Add `documentation-index.md` and reduce `current-state.md` to historical reference. |
| `docs/05-ai-project-os/huayan-agent-context-pack.md` | may not include #370 architecture re-baseline and documentation index. | update | Agent compressed context must point to new canonical docs. |
| `docs/product/product-roadmap.md` | old product roadmap may conflict with #370 / product re-baseline. | add-superseded-header or merge-into-canonical | Should not be used as current roadmap unless reconciled. |
| `docs/product/v1.1.0.0-backlog-normalized.md` | older backlog state may be mistaken for current execution queue. | add-superseded-header | Keep historical backlog, but prevent direct worker execution. |
| `docs/archive/release/v1.0.0.0/v1.0.0.0-release-notes.md` | old release notes may suggest a completed released version. | add-superseded-header | Keep historical note, clarify current release authority is the release gate and GitHub state. |
| `docs/archive/release/v1.0.0.0/v1.0.0.0-known-limitations.md` | old limitations may not match V0.1/V0.2 re-baseline. | add-superseded-header | Keep as historical release note unless revalidated. |
| `docs/archive/release/v1.0.0.0/v1.0.0.0-final-verification.md` | old verification may be mistaken for current release decision. | add-superseded-header | Current release readiness must be derived from current release gate and main. |

## 6. Documents That Should Stay Active but Subordinate

| Path / Group | Status | Recommended action | Notes |
|---|---|---|---|
| `docs/06-design/brand-system-v1.md` | active | keep | Design system can remain active if it does not redefine product architecture. |
| `docs/06-design/product-design-system-v1.md` | active | keep | UI/visual reference; subordinate to business/technical architecture. |
| `docs/archive/design/v1.1-industrial-visual-asset-system.md` | active/draft | keep | Useful asset strategy; should not be read as product architecture. |
| `docs/archive/design/v1.1-protocol-alarm-hifi-handoff.md` | active/draft | keep | Handoff doc; should remain scoped to design task. |
| `docs/product/v1.1.0.0/prd/*.md` | active/draft | keep or update | PRDs remain useful as scoped feature docs, but must not override #370 architecture. |
| `docs/schema/page-schema.md` | active | keep | Schema reference; should be cross-checked with ProjectDocument model later. |
| `tests/README.md` | active | keep | Test docs. |
| `docs/04-development/*.md`（部分，另见 docs/developer/ README） | active | keep/update as needed | Build and developer docs should be checked separately. |

## 7. Archive and Historical Material

| Path / Group | Status | Recommended action | Notes |
|---|---|---|---|
| `docs/archive/**` | archived | keep | Already archived; should not be used as current fact source. |
| `docs/archive/process/pr-cj-validation-report.md` | archived | keep | Historical process evidence. |
| old AI queue comments in closed Issues | archived-by-GitHub | keep | GitHub records remain history; current worker must use the latest active Issue. |

## 8. Non-doc Files Mentioning Old Naming

| Path | Risk | Recommended action | Notes |
|---|---|---|---|
| `scada_launcher.sh` | filename still uses scada; may be compatibility script. | review separately | Do not rename in doc cleanup without build/runtime impact review. |
| `build.sh`, `setup_env.sh` | low | keep | Not documentation cleanup scope unless text is misleading. |
| runtime/designer source files | low | keep | Code naming cleanup is outside #372 Phase 1. |

## 9. Immediate Atomic Cleanup Tasks to Create After Phase 1

After this audit PR is merged, create separate Atomic Tasks:

1. README and README_CN documentation entry update.
2. Project positioning and constitution wording alignment.
3. Agent handoff index and context pack update to include documentation index and #370 architecture docs.
4. Add superseded headers to old roadmap/release/current-state documents.
5. Review `docs/product/product-roadmap.md` and merge still-valid roadmap content into canonical product/architecture docs if needed.
6. Review old V1.1 PRD/design docs and add scoped headers to prevent architecture override.
7. Review non-doc `scada_*` naming separately as a code/runtime compatibility task, not as documentation cleanup.

## 10. Suggested Phase 2 File Scope

Phase 2 should be small PRs, not a single large cleanup PR.

| Phase 2 PR | Files | Risk |
|---|---|---|
| README entry update | `README.md`, `README_CN.md` | low |
| project facts update | `docs/00-project/project-positioning.md`, `docs/00-project/project-constitution.md`, `docs/00-project/current-state.md` | medium |
| agent docs update | `AGENTS.md`, `docs/05-ai-project-os/agent-handoff-index.md`, `docs/05-ai-project-os/huayan-agent-context-pack.md` | medium |
| roadmap/release superseded headers | `docs/product/product-roadmap.md`, `docs/product/v1.1.0.0-backlog-normalized.md`, `docs/release/v1.0.0.0-*` | low |
| PRD/design scoped headers | selected `docs/product/v1.1.0.0/prd/*.md`, selected `docs/06-design/*.md`, archived `docs/archive/design/*.md` | low/medium |

## 11. Phase 1 Completion Criteria

Phase 1 is complete when:

- `documentation-index.md` exists.
- this audit matrix exists.
- no document is moved or deleted in Phase 1.
- follow-up cleanup tasks are created after the audit is merged.
- #372 remains open until those cleanup Atomic Tasks are created.

## 12. Current Conclusion

The documentation system requires controlled cleanup, but the first step is classification and routing. The most urgent fixes are not deletions; they are entry-point correction, superseded markers and agent handoff alignment.
