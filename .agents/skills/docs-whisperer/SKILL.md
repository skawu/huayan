---
name: docs-whisperer
description: Audit Huayan technical documentation for clarity, accuracy, completeness, bilingual sync, and governance compliance.
---

## Purpose

Huayan documentation spans product, architecture, development, AI governance, release, and design domains in both English and Chinese. Stale frontmatter, desynced bilingual pairs, outdated indexes, and inaccurate technical claims erode trust. This skill scans documentation changes against governance standards and reports concrete issues without modifying files beyond the PR scope.

## When to use

- A PR includes documentation file changes under `docs/`.
- Preparing a release or milestone requires documentation audit.
- Document migration task explicitly requests docs-whisperer review.
- The Issue requests "doc review" or "documentation check."

## Inputs

- List of changed documentation files (from `git diff --name-only`).
- `docs/zh-CN/00-文档治理/文档治理标准.md` and `docs/manifest.yaml` for rules and source-of-truth reference.
- Current branch and linked Issue number.

## Outputs

- Per-file checklist: Frontmatter, Bilingual Pair, Index, Content Accuracy.
- Classified issues: Block (governance violation), Warn (should fix), Info (note).
- GitHub write-back: review comment listing findings per file.

## Steps

1. List all changed files under `docs/`. Exclude `archive/` unless the task explicitly targets archive docs.
2. For each file, check the metadata and lifecycle fields required by `docs/zh-CN/00-文档治理/文档编号与元数据规范.md` and `docs/zh-CN/00-文档治理/文档状态与评审规范.md`. Flag missing, stale, or conflicting fields.
3. Check **bilingual pairs**: for every `*_EN.md`, verify a corresponding `*_CN.md` exists and their last-updated dates are within reasonable proximity. Vice versa for `_CN.md → _EN.md`.
4. Check **index freshness**: changed files must be reflected in `docs/zh-CN/04-系统架构/README.md` and `docs/zh-CN/README.md` if they are top-level entries or new sections.
5. Check **content accuracy**: skim for broken cross-references (`[link](./nonexistent.md)`), outdated version numbers, claim-vs-status mismatches (e.g. "production-ready" in a V0.1 doc).
6. Check **governance compliance**: no document outside approved directories; no retired root is restored; file naming and placement follow the effective `docs/zh-CN/00-文档治理/` standards and `tools/docs/rules.json`.
7. Report findings by file and severity. Keep findings strictly within the PR scope.

## Forbidden

- Do not modify files outside the current PR diff.
- Do not create new documentation files unless the Issue explicitly requests it.
- Do not change document meaning or scope during review.

## QA Scenarios

### Scenario: New doc added without index update
- **Tool**: `git diff --name-only`, file read of `docs/zh-CN/04-系统架构/README.md` and `docs/zh-CN/README.md`
- **Preconditions**: PR adds `docs/zh-CN/04-系统架构/新视图.md` but neither `docs/zh-CN/04-系统架构/README.md` nor `docs/zh-CN/README.md` is updated.
- **Steps**: Compare changed file list against both current index files; verify the new doc is referenced under the correct section.
- **Expected Result**: Review flags this as Warn with a suggestion to update the index.
- **Evidence**: Review comment citing the missing index entry and suggested table row.

### Scenario: Stale last-updated on a frequently changed doc
- **Tool**: file read of the doc frontmatter + `git log` on the file
- **Preconditions**: `docs/zh-CN/07-开发指南/统一构建使用指南.md` shows a stale `last_reviewed` value but has been modified in 3 PRs since April 2026.
- **Steps**: Read frontmatter date; run `git log --oneline --format="%ad" -- <file>` to get actual last-modify dates; compare.
- **Expected Result**: Review flags this as Warn with the correct last-updated date suggested.
- **Evidence**: Review comment with `git log` evidence and suggested frontmatter correction.

## Validation

- Confirm every changed documentation file is covered by the per-file checklist.
- Confirm findings cite the effective governance document, manifest entry, index, link, or diff evidence used to reach the conclusion.
- Confirm archive exclusions and out-of-scope files were not treated as current documentation changes.
- Confirm Block, Warn, and Info findings are distinguishable and actionable.

## GitHub write-back

- Write findings to the current Pull Request, grouped by file and severity.
- Include the validation evidence and any unresolved limitation in the PR review or comment.
- Do not use the chat reply as the only record of findings or completion.

## Stop conditions

- The PR has no linked Issue or the documentation scope cannot be determined.
- Required canonical governance sources, manifest entries, indexes, or changed-file evidence are unavailable.
- Product, architecture, model, or document meaning conflicts require Owner or document-owner resolution.
- Completing the review would require modifying files outside the approved task scope.
