# Huayan Documentation Center

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-26
> Pair: docs/README_CN.md
> Issue: #443, #387, #619, #622, #624

This is the documentation center for Huayan.

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery. This documentation center is being rebuilt around user roles, document classes, and bilingual CN / EN document pairs.

[简体中文](README_CN.md)

---

## Find documents by audience

| Audience | Start here | Purpose |
|---|---|---|
| Evaluator | `../README.md`, `01-product/`, `02-roadmap/` | Understand what Huayan is, current maturity, and release boundary |
| User | `../README.md`, `07-release/`, `examples/` | Run examples and understand current limitations |
| Product / PO / Business owner | `01-product/`, `02-roadmap/` | Product positioning, business architecture, roadmap, release gate |
| Architect | `03-architecture/` | Technical architecture, model, Runtime / Designer boundaries |
| Developer / Contributor | `04-development/`, `../tests/README.md` | Build, test, dependencies, security, CI, contribution workflow |
| Designer / UI/UX | `06-design/` | Design system, UI/UX, visual assets, high-fidelity handoff |
| QA / Release Manager | `07-release/`, `02-roadmap/` | Release checklist, validation, known limitations |
| AI Worker / PO Agent | `../AGENTS.md`, `05-ai-project-os/README.md`, `05-ai-project-os/README_CN.md` | Handoff, execution protocol, Batch, PO / worker coordination |
| Maintainer / Governance | `00-project/` | Documentation governance, decisions, archive rules |

---

## Find documents by class

| Class | Directory | Current role |
|---|---|---|
| Project / Governance | `00-project/` | Project facts, documentation governance, decisions, current state |
| Product / Business | `01-product/` | Product positioning, business architecture, product boundaries |
| Roadmap / Planning | `02-roadmap/` | Roadmap, milestone, release gate |
| Architecture / Model | `03-architecture/` | Technical architecture, ProjectDocument, Runtime, Designer, protocol / data / event model |
| Development / Engineering | `04-development/` | Build, test, dependency, security, CI, contribution rules |
| AI Project OS | `05-ai-project-os/` | AI handoff, worker coordination, Batch, PO agent rules |
| Design / UX / Assets | `06-design/` | Design system, UI/UX, visual assets |
| Release / QA | `07-release/` | Release notes, release checklist, validation reports, known limitations |
| Archive / Historical | `archive/` | Historical materials only; not current fact source |

---

## Current canonical governance documents

| Document | Purpose |
|---|---|
| `00-project/documentation-information-architecture_EN.md` | Documentation classes, audiences, entry points, bilingual naming rules |
| `00-project/documentation-information-architecture_CN.md` | Chinese pair of the information architecture standard |
| `00-project/documentation-governance-standard.md` | Documentation governance, status, lifecycle, PR requirements |
| `00-project/documentation-target-tree.md` | Target directory tree and directory responsibilities |
| `00-project/documentation-index.md` | Documentation index and canonical reading order |
| `../architecture-blueprint/ADR-INDEX.md` | **Architecture Decision Records (ADR) registry — the authoritative list of ratified architecture decisions; supersedes ad-hoc architecture docs** |

---

## Current product and architecture facts

| Document | Purpose |
|---|---|
| `01-product/product-definition.md` | Product definition |
| `01-product/product-rebaseline.md` | Product re-baseline |
| `01-product/business-architecture.md` | Business architecture |
| `architecture/technical-architecture.md` | **Authoritative technical architecture (DDD + Clean layering; referenced by `AGENTS.md`)** |
| `03-architecture/technical-architecture.md` | ⚠️ Under reconciliation vs ratified ADRs — its NATS/gRPC comm options (conflict ADR-008) and `./data`/`/tmp` path refs (conflict ADR-011) are superseded. Source of truth = `architecture-blueprint/ADR-INDEX.md` |
| `03-architecture/runtime-frontend-backend-mqtt-architecture.md` | Runtime frontend / backend / MQTT architecture |
| `02-roadmap/v0.1-runtime-release-gate.md` | V0.1 release gate |
| `00-project/decision-log.md` | Project decision log |

---

## Current development and AI workflow entries

| Document | Purpose |
|---|---|
| `04-development/local-build-test-baseline.md` | Local build and CTest baseline |
| `04-development/assets-post-merge-verification.md` | Asset system post-merge smoke verification |
| `04-development/ci-cost-and-trigger-strategy.md` | CI cost and trigger strategy |
| `../tests/README.md` | Test documentation |
| `../AGENTS.md` | AI unified entry |
| `05-ai-project-os/README.md` | AI Project OS directory index and file status map |
| `05-ai-project-os/README_CN.md` | Chinese pair of AI Project OS directory index |
| `05-ai-project-os/agent-handoff-index.md` | AI agent handoff index |
| `05-ai-project-os/huayan-agent-context-pack.md` | Agent Context Pack |
| `05-ai-project-os/po-worker-coordination-hard-gate.md` | PO / worker coordination hard gate |
| `05-ai-project-os/ai-project-os-core.md` | Tool-agnostic AI Project OS core abstraction |
| `05-ai-project-os/huayan-implementation-profile.md` | Huayan-specific implementation profile for the AI Project OS core |
| `05-ai-project-os/tool-adapter-policy.md` | Tool adapter and external-tool governance policy |

---

## Migration-period warning

The following old directories may still exist during migration and must not be treated as current entry points:

```text
product/
design/
release/
developer/
architecture/
project-brain/
ai-governance/
epics/
records/
roles/
user/
02-architecture/
03-design/
06-epics/
07-audits/
08-records/
09-archive/
huayan/微服务架构/        ⚠️ Proposed full-microservice split — NOT adopted. Conflicts ADR-002 (Runtime not super-microservice) & ADR-009 (modular monolith + service-ready seam). Historical only.
huayan/服务设计/          ⚠️ Assumes every capability is an independent process — conflicts ADR-009. Historical only.
huayan/技术架构/          ⚠️ Divergent Chinese tech-architecture variant; superseded by `architecture/technical-architecture.md`. Historical only.
```

They are migration targets only. Current facts must come from the canonical directories listed above, current GitHub Issues / PRs, and the root README.

---

## Archive rule

`archive/` is read-only historical material. It can support traceability, but it must not override canonical documents and must not be used by workers as a task source.
