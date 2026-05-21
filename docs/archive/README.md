# Huayan Archive Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/archive/README_CN.md
> Issue: #451

This directory is the current top-level entry for historical and superseded documentation. It is a traceability area, not a current fact source.

## Who This Directory Serves

- Maintainers who need to trace how a document evolved.
- Auditors who need historical process or release evidence.
- Workers who must confirm whether a document is archived before treating it as current.

## Directory Responsibility

- Hold historical product, design, release, and process materials after they leave current target directories.
- Provide a top-level warning that archive content is read-only traceability.
- Prevent archived material from being mistaken for current product, architecture, development, or AI coordination facts.

## Recommended Starting Points

| Entry | Why read it |
|---|---|
| `product/README.md` | Archived product direction and earlier planning materials. |
| `design/README.md` | Archived design handoff and visual-system materials. |
| `release/` | Historical release packages and release records. |
| `process/` | Historical validation, cleanup, and process reports. |

## What Should Not Go Here

- Current canonical documents that still drive implementation or release decisions.
- Active product, roadmap, architecture, development, or AI coordination entry documents.
- New documents created only for convenience instead of because they are historically superseded.

## Migration Relation

- `docs/archive/` is the target directory for superseded or historical materials after later cleanup tasks move them out of current directories.
- Legacy directories such as `docs/project-brain/`, `docs/epics/`, `docs/records/`, and other numbering-conflict directories remain migration debt until later tasks archive, merge, or delete them.
- This task adds the archive top-level entry only; it does not migrate any existing historical documents.

## Archive Reminder

- Everything under `docs/archive/` is traceability first and current-fact-source never.
- If you need the current answer, return to `../README.md` or the relevant target directory under `docs/00-project/` through `docs/07-release/`.
