# Huayan Roadmap Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/02-roadmap/README_CN.md
> Issue: #451

This directory is the current entry for Huayan roadmap, milestone, and release-gate documents.

## Who This Directory Serves

- Project Owner and release owners who need the current delivery boundary.
- Evaluators who need to understand current version maturity and release conditions.
- Contributors who need the current roadmap or release gate before planning implementation.

## Directory Responsibility

- Hold the active roadmap and release-gate fact sources.
- Explain version progression and milestone-level planning boundaries.
- Keep roadmap decisions separate from release evidence and historical archive material.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `v0.1-runtime-release-gate.md` | Current V0.1 Runtime release gate and minimum closure criteria. |

## What Should Not Go Here

- Final release notes, screenshots, or release evidence packages that belong in `../07-release/`.
- Product-definition content that belongs in `../01-product/`.
- Legacy epics or superseded roadmap drafts that should eventually move to `../archive/`.

## Migration Relation

- `docs/02-roadmap/` is the target directory for current roadmap and release-gate facts.
- Legacy directories such as `docs/epics/` and `docs/06-epics/` remain migration debt until a later cleanup task archives or removes them.
- This task only closes the target-directory entry gap and does not migrate roadmap content.

## Archive Reminder

- Archived roadmap or release planning material is traceability only and must not replace the current gate in this directory.
- Superseded milestones should move to `../archive/` through later atomic tasks.
