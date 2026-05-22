# Huayan Document Inventory

> Status: active
> Scope: document governance migration V1

This file records the main document states, recommended destinations, and handling rules during Huayan document-governance migration.

## Status Definitions

- `canonical`: current source of truth and execution entry
- `active`: currently still in use
- `reference`: reference material that may be cited but is not the sole source of truth
- `superseded`: replaced by newer documentation
- `historical`: historical record or audit material
- `obsolete-candidate`: pending explicit retirement decision

## Migration Principles

1. `README.md` remains the repository entry.
2. Core content from `docs/project-brain/vision.md` is carried by `docs/00-project/project-positioning.md`.
3. Core content from `docs/project-brain/project-constitution.md` is carried by `docs/00-project/project-constitution.md`.
4. Core content from `docs/project-brain/current-state.md` is carried by `docs/00-project/current-state.md`.
5. Technical baselines, product strategy, design strategy, and historical audit material migrate later into the new classified directories.
6. New AI handoff entry moved to `docs/05-ai-project-os/new-chat-handoff.md`.
7. PR gates and development rules migrate into `docs/04-development/`.
8. Epic documents migrate into `docs/06-epics/`.
9. Audit reports migrate into `docs/07-audits/`.
10. Execution records and state snapshots migrate into `docs/08-records/`.
11. Superseded or historical documents migrate into `docs/09-archive/`.
12. `docs/release/` is no longer a current release source; current release materials live in `docs/07-release/`, and historical version-scope or release materials are archived in `docs/archive/release/`.

## Important Constraint

Migration should follow a copy, verify, mark, and archive approach rather than silently removing old documents. GitHub current state, open PRs, open Issues, and CI state always take precedence over chat records.
