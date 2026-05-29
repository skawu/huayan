---
name: issue-triage
description: Triage Huayan GitHub Issues for atomic-task readiness, scope clarity, labels, acceptance criteria, and Owner Gate blockers before implementation starts.
---

## Purpose

Provide a minimal intake procedure for deciding whether a Huayan Issue is ready for work.

## When to use

- A worker is asked to take a new Issue.
- A batch task must be decomposed into executable work.
- The current Issue may be parent, epic, blocked, or underspecified.

## Inputs

- GitHub Issue number.
- Labels, body, comments, and linked PRs.

## Steps

1. Read the Issue from GitHub and ignore chat as the task source.
2. Check whether it is an Atomic Task or a parent/epic/needs-splitting item.
3. Check labels, scope, acceptance criteria, and blockers.
4. Check for open PR conflicts or Owner Gate dependencies.
5. Decide whether the Issue is claimable, blocked, or requires PO clarification.

## Outputs

- Classification result: `atomic-task`, `parent`, `epic`, `needs-splitting`, or `blocked` with supporting evidence.
- Label suggestions: proposed labels (e.g., `atomic-task`, `needs-splitting`, `blocked`) for the GitHub Issue.
- Scope clarity assessment: confirmation that acceptance criteria are present and unambiguous, or a list of missing criteria.
- Blocking condition list: open PR conflicts, Owner Gate dependencies, or missing labels that prevent claiming.
- Claimability verdict: `claimable`, `blocked`, or `needs-po-clarification` with explicit reasons.

## QA Scenarios

### Scenario: Open PR conflict — blocked

- **Tool**: `gh pr list`, linked PR check via `gh issue view`.
- **Preconditions**: Issue is atomic but an open PR already targets the same scope.
- **Steps**:
  1. Check linked PRs and open PR list for scope overlap.
  2. Confirm at least one open PR would conflict.
  3. Write blocked reason with conflicting PR number and scope description.
- **Expected Result**: Triage verdict = `blocked`; conflict documented on Issue.
- **Evidence**: Issue comment with conflicting PR reference and conflict description.

## Validation

- `gh issue view <issue> --comments`
- `gh pr list` or linked PR checks when relevant
- manual review of acceptance criteria and scope boundaries

## GitHub write-back

- If claimable, write a claim and plan.
- If not claimable, write blocked reasons back to GitHub.
- Keep chat limited to a short pointer to GitHub status.

## Forbidden

- Do not start implementation for a non-atomic task.
- Do not infer missing acceptance criteria from chat.
- Do not ignore open PR conflicts.

## Blocked conditions

- The Issue is parent, epic, or needs splitting.
- Acceptance criteria are missing or contradictory.
- The Issue conflicts with an open PR or unresolved Owner Gate.
