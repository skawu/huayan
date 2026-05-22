---
name: pr-review
description: Review a Huayan pull request for scope compliance, regression risk, validation evidence, and Owner Gate alignment, then write findings back to GitHub.
---

## Purpose

Provide a consistent review checklist for Huayan pull requests.

## When to use

- The user or Issue asks for PR review or re-review.
- A worker must inspect PO review conclusions and return a narrowed rework.
- A branch is ready for scope, risk, and validation review.

## Inputs

- PR number.
- Linked Issue number.
- Current PO review comments, if any.
- Changed files and validation evidence.

## Steps

1. Read the PR and linked Issue from GitHub.
2. Check whether the task is still atomic and within the approved scope.
3. Review changed files for regressions, stale facts, invalid links, or governance drift.
4. Check whether local validation evidence is present and adequate.
5. Check whether Owner Gate or other blocked conditions were missed.
6. Summarize findings in severity order and propose the narrowest rework needed.

## Validation

- `gh pr view <pr> --json ...`
- `gh pr diff <pr> --name-only`
- targeted file reads for changed files
- local validation commands referenced by the PR

## GitHub write-back

- Findings or rework conclusions belong in GitHub comments when the task requires it.
- If no findings remain, write a ready-for-review result or self-review according to the Issue.
- Chat reply remains a short status pointer.

## Forbidden

- Do not widen the change scope without an explicit GitHub ruling.
- Do not treat chat as the task source.
- Do not mark completed before merged-main and branch cleanup.

## Blocked conditions

- The PR scope no longer matches the linked Issue.
- Required review context is missing from GitHub.
- Validation evidence is absent and cannot be reproduced.
- A decision requires Project Owner judgment.
