---
name: issue-gardener
description: Triage GitHub Issues — assign labels, milestones, maintainers, and ensure Atomic Task Gate readiness.
---

## Purpose

GitHub Issues without proper labels, assignments, milestones, or clear classification breed miscommunication and stalled work. This skill enforces Huayan issue hygiene standards so every Issue in the pool is properly classified, assigned, and ready for Atomic Task Gate evaluation.

## When to use

- A new Issue is opened with incomplete metadata.
- The backlog needs periodic grooming.
- Before sprint or milestone planning.
- An Issue is stuck without assignee or label clarity.

## Inputs

- GitHub Issue number or list of Issues.
- Current milestone and label taxonomy from the repo.
- Issue body content.

## Outputs

- Per-Issue classification: type label, priority, milestone, assignee recommendation.
- Actions applied via `gh` CLI: labels, milestone assignment, comments with classification rationale.
- Summary table of grooming results.

## Steps

1. **Read the Issue** body and title. Identify: problem statement, scope hints, acceptance criteria, traceable modules, any dependency declarations.
2. **Classify type**: `bug`, `feature`, `docs`, `test`, `build`, `chore`, `refactor`. Apply corresponding label.
3. **Check Atomic Task Gate**: is this an Atomic Task, Parent Task, Epic, or `needs-splitting`? Apply `atomic-task`, `needs-splitting`, `parent-task`, or `epic` label. Only `atomic-task` can be directly claimed.
4. **Assign priority**: `P0` (blocking), `P1` (this milestone), `P2` (next), `P3` (backlog).
5. **Suggest milestone**: match to current or next milestone based on priority and timeline.
6. **Check completeness**: does the Issue body contain scope, out-of-scope, acceptance criteria, dependencies, and a verification command or checklist? If missing any, add a comment requesting the missing fields.
7. **Apply changes** via `gh issue edit <N> --add-label ... --milestone ...` and write a grooming comment summarizing the classification.
8. **Report**: produce a grooming summary table for all Issues processed.

## QA Scenarios

### Scenario: Bare issue with no metadata
- **Tool**: `gh issue view <N>`, `gh issue edit`
- **Preconditions**: A new Issue titled "Fix crash" with no body, no labels, no milestone.
- **Steps**: Read the Issue; classify as `bug` + `needs-splitting` (too vague to be atomic); add a comment asking for crash logs, repro steps, and affected module; suggest a priority based on the title.
- **Expected Result**: Issue labeled `bug`, `needs-splitting`. Comment posted requesting details.
- **Evidence**: `gh issue view <N>` showing applied labels + grooming comment.

### Scenario: Feature request that is actually an Epic
- **Tool**: `gh issue view <N>`, `gh issue edit`
- **Preconditions**: Issue titled "Implement real-time data trending" with scope spanning data storage, chart rendering, and configuration UI.
- **Steps**: Identify cross-layer scope (storage + UI + config); classify as `epic`; label `feature`, `epic`; comment recommending split into atomic sub-Issues with dependency order; apply `P2` milestone.
- **Expected Result**: Issue labeled `feature`, `epic`. Comment with split recommendation.
- **Evidence**: `gh issue view <N>` showing labels + grooming comment with split outline.
