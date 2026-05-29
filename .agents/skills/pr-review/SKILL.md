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

## Outputs

- Review report: structured markdown covering scope compliance, regression risk, validation evidence adequacy, and governance alignment.
- Verdict format: one of `approved`, `changes-requested`, or `needs-owner-review`, with findings listed in severity order.
- Changed files review: per-file assessment of regression risk, stale facts, invalid links, and governance drift.
- Validation evidence check: pass/fail for each required validation category (build, test, encoding, scope).
- Rework proposal: narrowest set of changes needed to resolve all findings, with file paths and suggested fixes.

## QA Scenarios

### Scenario: Stale doc link detected in approved-scope PR

- **Tool**: `gh pr diff <pr> --name-only`, targeted file reads.
- **Preconditions**: A PR changes 3 files within the approved scope but one file contains a stale doc link referencing a deleted section.
- **Steps**:
  1. Read PR diff and identify changed files.
  2. Review each file for stale references, invalid links, or governance drift.
  3. Detect the stale link in the file review.
  4. Flag as a finding in the review report.
  5. Propose minimal rework to update the link.
- **Expected Result**: Stale link identified; rework proposal posted in review comment.
- **Evidence**: Review report with severity-ranked findings, link to stale line, suggested fix.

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
