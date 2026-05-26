# Git and Review Rules

## Branching

- Every PR must have its own branch.
- Branch naming: `codex/<short-description>-<issue-number>`.
- Never push directly to `main`.

## PR Standards

- Every PR must reference its source Issue.
- PR body must include: scope, out-of-scope, changed files, validation evidence.
- Do not auto-merge. All merges require PO agent or Owner approval.

## Review

- Review must cover: requirements match, unrelated changes, tests, docs, security, Qt/QML/CMake compliance, license.
- Review findings only — reviewers must not merge or close the PR.

## After Merge

- Source branch must be deleted immediately after merge.
- If the merger cannot delete it, create or take a branch-cleanup Atomic Task.

## CI Classification

GitHub Actions failures must be classified as: `quota-limited`, `ci-baseline-failure`, `environment-failure`, or `code-failure`. Only `code-failure` directly blocks merge.
