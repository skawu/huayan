# Huayan Architecture Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/03-architecture/README_CN.md
> Issue: #451

This directory is the current entry for Huayan technical architecture, model, Runtime boundary, Designer boundary, and deployment-structure documents.

## Who This Directory Serves

- Architects who maintain the canonical technical structure of Huayan.
- Developers who need implementation boundaries before changing Runtime, Designer, or shared models.
- AI workers who must anchor implementation work to the current architecture baseline.

## Directory Responsibility

- Hold current technical architecture and ProjectDocument model fact sources.
- Explain Runtime, Designer, protocol, deployment, and embedded-backend boundaries.
- Keep architecture decisions separate from product planning, development workflow, and release evidence.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `technical-architecture.md` | Top-level technical architecture baseline. |
| `project-document-model.md` | ProjectDocument structure and model boundary. |
| `runtime-frontend-backend-mqtt-architecture.md` | Runtime frontend, backend, and communication architecture. |
| `deployment-architecture.md` | Deployment boundary and current deployment model. |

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
