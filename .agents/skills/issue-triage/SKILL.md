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
