# Huayan Design Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/06-design/README_CN.md
> Issue: #451

This directory is the current entry for Huayan design-system, UI/UX, visual-baseline, and asset-guideline documents.

## Who This Directory Serves

- Designers who maintain the active visual and interaction baseline.
- Frontend contributors who need current design-system and asset rules.
- Product and review roles who need to understand current UI/UX direction without reading archive handoff materials first.

## Directory Responsibility

- Hold current design-system, tokens, visual baseline, and industrial asset guidance.
- Provide the current design entry instead of using old design directories as default entry points.
- Separate active design baselines from archived handoff packages and superseded visual studies.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `product-visual-baseline.md` | Current product visual baseline. |
| `product-design-system-v1.md` | Current product design-system baseline. |
| `design-tokens-v1.md` | Current design tokens and systematic styling rules. |
| `industrial-asset-guidelines.md` | Industrial asset and scenario visual guidance. |

## What Should Not Go Here

- Historical high-fidelity handoff packages that belong in `../archive/design/`.
- Release evidence or runtime validation screenshots that belong in `../07-release/`.
- Product requirements or architecture rules.

## Migration Relation

- `docs/06-design/` is the target directory for current design-system and visual-guideline content.
- Legacy directories such as `docs/design/` and `docs/03-design/` remain migration debt and must not be used as current default entries.
- This task does not migrate or translate design bodies; it only closes the target directory entry pair.

## Archive Reminder

- Archive design material is read-only traceability and must not override the current visual baseline in this directory.
- When a design handoff or visual study becomes superseded, move it to `../archive/design/` in a later atomic task.
