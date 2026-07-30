---
title: Huayan Release Process Specification
version: 1.0.0
status: draft
domain: release
maintainer: Project Owner
sources:
  - docs/zh-CN/10-测试验收/验证与确认策略.md
  - docs/zh-CN/10-测试验收/系统测试规格.md
  - docs/zh-CN/10-测试验收/用户验收规格.md
  - docs/zh-CN/11-版本发布/版本策略.md
  - docs/zh-CN/11-版本发布/兼容策略.md
  - docs/zh-CN/11-版本发布/支持策略.md
  - docs/zh-CN/11-版本发布/发布构建与制品验证规范.md
---

# Huayan Release Process Specification

## 1. Authority Boundary

This OpenSpec file is an execution-oriented index. Effective Chinese validation and release documents own the normative rules. Current commands, tests, artifacts, dependency data, and platform support are machine facts and must be verified from the repository and the fixed release-candidate commit.

## 2. Release State

- The product version uses four numeric fields; exact increment semantics follow the effective version strategy.
- A document, branch, pull request, local package, screenshot, or successful test does not by itself change release state.
- A release candidate must bind its source commit, artifacts and checksums, applicable environment, compatibility/support declarations, validation evidence, known limitations, and residual risk.
- A version is not released until the controlled tag/Release action and Owner decision are complete.

## 3. Evidence

Evidence must be traceable to the release candidate and stored in the owning Issue, PR, validation report, or GitHub Release record. Build/test output must identify the command, environment, result, and artifact digest. Historical evidence remains historical and cannot prove a later candidate.

Screenshots and recordings are optional supporting evidence, not substitutes for repeatable validation. Media is generated only by explicit request, defaults to `build/` or a system temporary directory, and is not committed unless an independent approved task defines a governed target and reviewer.

## 4. Gates

1. Confirm approved scope, requirements, compatibility and support boundaries.
2. Fix the candidate commit and execute applicable L0–L6 validation.
3. Produce install/CPack artifacts from the governed build path and verify them from a clean unpacked directory.
4. Record dependencies, licenses, SBOM, manifest, SHA-256, deployment/rollback evidence, known issues, and residual risk as applicable.
5. Fail closed on missing, stale, ambiguous, or candidate-mismatched evidence.
6. Submit the complete evidence set to the Owner Gate; no automation or document may self-approve a release.

## 5. Constraints

This specification does not approve a version, date, channel, tag, release, support period, signing service, updater, platform, feature set, sample count, or fixed test total. Those are version-bound decisions or machine facts. CI status may be recorded, but the current documentation-restructuring work does not diagnose or repair CI.
