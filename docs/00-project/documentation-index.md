# Huayan Documentation Index

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #372

## 1. Purpose

This document is the top-level documentation entry for Huayan after the architecture re-baseline.

It prevents agents, contributors and maintainers from using outdated roadmap, current-state, release, queue or architecture documents as the current fact source.

## 2. Highest Project Definition

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

SCADA/HMI is only one runtime visualization, monitoring interaction and delivery form inside Huayan. It must not be used as the top-level definition.

## 3. Documentation Status Taxonomy

| Status | Meaning | Use rule |
|---|---|---|
| canonical | Current fact source or binding project rule | Use as primary reference |
| active | Current working document, but subordinate to canonical docs | Use with related canonical docs |
| draft | Proposal or planning document not yet final | Do not treat as final decision |
| superseded | Replaced by newer canonical or active document | Do not use as current fact source |
| archived | Historical material kept for traceability | Do not use for current execution |
| delete-candidate | Document likely invalid or redundant | Requires review before deletion |

## 4. Current Canonical Reading Order

### 4.1 Project and Product

1. `README.md`
2. `docs/01-product/product-rebaseline.md`
3. `docs/01-product/business-architecture.md`
4. `docs/03-architecture/technical-architecture.md`
5. `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

### 4.2 Engineering Model and Runtime

1. `docs/03-architecture/project-document-model.md`
2. `docs/03-architecture/technical-architecture.md`
3. `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
4. `docs/02-roadmap/v0.1-runtime-release-gate.md`

### 4.3 AI Agent and Worker Onboarding

1. `AGENTS.md`
2. `docs/05-ai-project-os/agent-handoff-index.md`
3. `docs/05-ai-project-os/huayan-agent-context-pack.md`
4. Current GitHub Issue or PR

For high-risk tasks, also read the full AI Project OS documents referenced by `AGENTS.md` and `agent-handoff-index.md`.

### 4.4 Security and Dependency Governance

1. `SECURITY.md`
2. `docs/04-development/DEPENDENCY_REVIEW.md`
3. dependency-specific records under `docs/04-development/dependencies/`
4. future `THIRD-PARTY-NOTICES.md` and SBOM records when added

## 5. Documents That Must Not Be Treated as Current Fact Source Alone

The following document classes are useful but cannot override the canonical set above:

- historical current-state documents,
- old release notes,
- old product roadmap files,
- old AI queue comments,
- archived process records,
- design handoff documents written before the architecture re-baseline,
- PRD files for older scoped UI tasks.

They may still contain reusable context, but any conflict must be resolved in favor of current main, open GitHub Issues/PRs, and canonical documents.

## 6. Current Canonical Architecture Set

| Area | Canonical document |
|---|---|
| Product baseline | `docs/01-product/product-rebaseline.md` |
| Business architecture | `docs/01-product/business-architecture.md` |
| Technical architecture | `docs/03-architecture/technical-architecture.md` |
| Runtime frontend/backend/communication architecture | `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` |
| V0.1 Runtime release gate | `docs/02-roadmap/v0.1-runtime-release-gate.md` |
| Project model | `docs/03-architecture/project-document-model.md` |
| AI Project OS | `AGENTS.md`, `docs/05-ai-project-os/` |

## 7. Current Known Re-baseline Decisions

- Designer is the industrial application engineering IDE, not Runtime frontend.
- Designer must support offline modeling and future online commissioning/deployment scenarios.
- Runtime separates frontend interaction from backend business execution.
- Runtime frontends may include PC desktop, tablet and mobile clients.
- Runtime backend services may run on the same machine, another machine or server.
- Backend services may evolve toward container/K3S deployment profiles.
- MQTT is an optional candidate communication mechanism, not the only default bus.
- Industrial runtime data must explicitly handle quality, timestamp and stale-data semantics.
- AI does not participate directly in Runtime control.
- AI may assist engineering, diagnosis, runtime analysis, historical analysis and sensor-like data input.

## 8. Documentation Cleanup Rule

No document should be deleted only because it is old. It must first be classified in `docs/00-project/documentation-cleanup-audit.md`.

Allowed actions:

- keep,
- update,
- add-superseded-header,
- move-to-archive,
- merge-into-canonical,
- delete-after-review.

Worker cleanup tasks must be created as separate Atomic Tasks after the audit list is accepted.

## 9. Completion Scope of This Document

This document is Phase 1 of #372. It establishes the documentation entry and taxonomy. It does not itself move or delete old documents.
