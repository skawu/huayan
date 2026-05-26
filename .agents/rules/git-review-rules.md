# Git and Review Rules

> Status: canonical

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

GitHub Actions failures must be classified as:
- `quota-limited` — quota or runner unavailable
- `ci-baseline-failure` — CI workflow or script issue
- `environment-failure` — environment, network, or third-party issue
- `code-failure` — real code, test, or build failure

Only `code-failure` directly blocks merge.
