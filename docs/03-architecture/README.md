# Huayan Architecture Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Pair: docs/03-architecture/README_CN.md
> Issue: #451, #687, #713, #714

This directory is the current entry for Huayan technical architecture, model, Runtime boundary, Designer boundary, deployment-structure, repository-structure governance, resource-boundary, and shared-service boundary documents.

## Who This Directory Serves

- Architects who maintain the canonical technical structure of Huayan.
- Developers who need implementation boundaries before changing Runtime, Designer, shared models, services, adapters, resources, or repository layout.
- AI workers who must anchor implementation work to the current architecture baseline.

## Directory Responsibility

- Hold current technical architecture and ProjectDocument model fact sources.
- Explain Runtime, Designer, protocol, deployment, embedded-backend, repository-structure, resource, and shared-service boundaries.
- Keep architecture decisions separate from product planning, development workflow, and release evidence.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `technical-architecture.md` | Top-level technical architecture baseline. |
| `project-document-model.md` | ProjectDocument structure and model boundary. |
| `runtime-frontend-backend-mqtt-architecture.md` | Runtime frontend, backend, and communication architecture. |
| `deployment-architecture.md` | Deployment boundary and current deployment model. |
| `repository-structure-governance.md` | Repository directory fact source, target structure, naming boundary, shared/resource/tool directory governance baseline. |
| `resources-qrc-inventory.md` | `resources.qrc` inventory, resource grouping strategy, and qrc split sequencing. |
| `shared-service-contracts-boundary.md` | `shared/core/services` classification, service contracts boundary, and staged migration sequence. |

## What Should Not Go Here

- Product requirement or roadmap prioritization content.
- Build, CI, or verification workflow rules that belong in `../04-development/`.
- Historical architecture drafts that should eventually move to `../archive/`.

## Migration Relation

- `docs/03-architecture/` is the target directory for current architecture and model documents.
- Legacy directories such as `docs/architecture/` and `docs/02-architecture/` remain migration debt and must not be treated as equal entry points.
- This task does not migrate old architecture files; it only makes the target entry explicit.

## Archive Reminder

- Architecture archive material is traceability only and cannot override the current canonical architecture in this directory.
- Superseded architecture documents should move to `../archive/` through later atomic tasks.
