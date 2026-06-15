# Huayan Development Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: docs/04-development/README_CN.md
> Issue: #451, #694, #696

This directory is the current entry for Huayan build, test, dependency, security, CI, and engineering validation rules.

## Who This Directory Serves

- Developers and contributors who need local build and test rules.
- Maintainers and QA engineers who need security, dependency, and release-adjacent engineering gates.
- AI workers who must verify changes locally before opening or updating PRs.

## Directory Responsibility

- Hold build, test, CI-cost, dependency-review, build-profile, and engineering validation baselines.
- Record development-environment and security-gate rules that directly affect implementation work.
- Keep engineering workflow rules separate from AI coordination rules and architecture decisions.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `local-build-test-baseline.md` | Minimum local build and verification baseline. |
| `ci-cost-and-trigger-strategy.md` | CI quota strategy and trigger discipline. |
| `dependency-and-build-profile-governance.md` | Dependency entry, supply-chain directory, and CMake build profile governance. |
| `audit-system.md` | Audit levels, release-adjacent engineering gates, and evidence requirements. |
| `data-components-security-baseline.md` | Security boundary for data-related components. |

## What Should Not Go Here

- Product positioning, roadmap priorities, or business architecture.
- AI coordination policies that belong in `../05-ai-project-os/`.
- Historical process reports that should move to `../archive/process/`.

## Migration Relation

- `docs/04-development/` is the target directory for current development and engineering rules.
- Legacy directories such as `docs/developer/` and `docs/user/` remain migration debt and must not act as current default entries.
- This task only closes the README entry gap and does not migrate engineering documents.

## Archive Reminder

- Historical validation reports and superseded engineering process material belong in `../archive/`, not beside current engineering baselines.
- Archive content can support traceability but must not override current development rules in this directory.
