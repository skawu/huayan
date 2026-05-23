# Huayan Release Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/07-release/README_CN.md
> Issue: #451

This directory is the current entry for Huayan release evidence, release assets, and release-adjacent validation documents.

## Who This Directory Serves

- QA and release owners who need release evidence and packaging references.
- Users and evaluators who need to understand current release-adjacent material.
- Contributors who need to know where release assets and validation evidence belong.

## Directory Responsibility

- Hold release assets, release evidence rules, and release-adjacent supporting documents.
- Point users to the active release gate in `../02-roadmap/` before they interpret local release files.
- Separate current release support material from historical release packages in archive.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `../02-roadmap/v0.1-runtime-release-gate.md` | Current active release gate and minimum closure criteria. |
| `v0.1-release-readiness-checklist.md` | V0.1 release readiness checklist — build, test, encoding, validation checks. |
| `v0.1-manual-acceptance.md` | V0.1 manual acceptance guide — Designer / Runtime startup, tag metadata, Offline/Online verification. |
| `release-assets-v1.md` | Release asset checklist and packaging support material. |
| `screenshot-and-visual-evidence-policy.md` | Screenshot and visual evidence expectations. |
| `release-gates-v1.md` | Legacy release gate material kept for comparison and cleanup planning. |

## What Should Not Go Here

- Product roadmap ownership decisions that belong in `../02-roadmap/`.
- Technical architecture or implementation boundary documents.
- Archived release notes and historical release packages that should live under `../archive/release/`.

## Migration Relation

- `docs/07-release/` is the target directory for current release-adjacent support material.
- Legacy directories such as `docs/release/` remain migration debt, and older release packages should eventually move to `../archive/release/`.
- This task does not migrate release bodies; it only closes the target directory entry pair.

## Archive Reminder

- Historical version-scope planning files are archived in `docs/archive/release/version-scope/`.
- `../archive/release/` is historical traceability only and is not a current release fact source.
- If a release document is no longer part of the active release boundary, archive it in a later atomic task instead of keeping it as a competing current entry.
