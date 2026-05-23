# Huayan Project Governance Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/00-project/README_CN.md
> Issue: #451

This directory is the current entry for project facts, documentation governance, directory refactoring rules, and project-level decision records.

## Who This Directory Serves

- Maintainers who need current project-level facts and documentation rules.
- Project Owner and governance workers who decide directory boundaries and migration order.
- AI workers who need the current canonical documentation index before reading task Issues or PRs.

## Directory Responsibility

- Define documentation information architecture, target tree, and migration plan.
- Record project-level positioning, constitution, decision logs, and documentation inventory.
- Provide the canonical index for current documentation facts and governance baselines.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `documentation-index.md` | Current documentation index and reading order. |
| `documentation-information-architecture_EN.md` | Audience, directory boundary, and bilingual maintenance rules. |
| `documentation-governance-standard.md` | Status, lifecycle, and documentation governance baseline. |
| `documentation-target-tree.md` | Target docs tree and directory responsibilities. |
| `documentation-migration-plan.md` | Migration, archive, and deletion plan. |

## What Should Not Go Here

- Product requirements, PRD content, or market-facing roadmap details.
- Technical implementation specs that belong in `../03-architecture/` or `../04-development/`.
- Historical materials that should only be kept for traceability in `../archive/`.

## Migration Relation

- `docs/00-project/` is the target directory for current project and governance documents.
- `docs/project-brain/` is now a superseded transition entry; active documents were split into `docs/00-project/`, `docs/01-product/`, `docs/02-roadmap/`, `docs/03-architecture/`, `docs/05-ai-project-os/`, and `docs/archive/project-brain/`.
- This task does not migrate or rename any existing project documents; it only closes the directory entry gap.

## Archive Reminder

- Archive materials are not current fact sources.
- When a project or governance document becomes superseded, it should move to `../archive/` through a later atomic task instead of remaining a competing entry point.
