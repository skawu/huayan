---
name: task-intake
description: Assess Huayan GitHub Issues for clarity, executability, validation readiness, split need, Owner Gate need, and OpenCode suitability before any implementation branch or code change.
---

# task-intake

## Purpose

Use this Skill to decide whether a Huayan GitHub Issue is ready to enter execution.

This Skill is an intake gate. It does not modify code, create implementation branches, approve Owner Gate items, or replace Project Owner judgment.

## When to use

- Before claiming or implementing a new GitHub Issue.
- Before creating an implementation branch.
- When an Issue appears broad, unclear, blocked, or dependent on external approval.
- When deciding whether a task can be handled by OpenCode or local Codex execution.

## Inputs

- Current GitHub Issue title, body, labels, milestone, and comments.
- Linked PRs, dependent Issues, and prior Owner decisions.
- Acceptance criteria, non-scope statements, and validation requirements.
- Relevant Huayan rules from `AGENTS.md`, `.agents/rules/`, and `docs/05-ai-project-os/`.

## Outputs

- Intake verdict: `ready`, `needs-splitting`, `blocked`, `needs-owner-gate`, or `not-opencode-suitable`.
- Short rationale tied to Issue facts.
- Required next action: proceed to planning, split task, request Owner Gate, ask for clarification, or stop.
- GitHub Issue comment with the intake result when the task is not immediately ready.

## Steps

1. Confirm the Issue is the canonical fact source.
2. Check that the goal is clear, bounded, executable, and testable.
3. Check that the non-scope is explicit enough to prevent scope drift.
4. Check for unresolved dependencies, linked PR conflicts, or blocked prerequisites.
5. Check whether the task needs Owner Gate for protected branches, credentials, external services, licensing, architecture decisions, release actions, production data, or customer data.
6. Check whether one branch and one PR can complete the task.
7. Decide whether the task is suitable for OpenCode or local Codex execution.
8. Write back the verdict and blockers if execution should not proceed.

## Validation

- A ready task has a clear goal, explicit acceptance criteria, a known validation path, and no unresolved Owner Gate.
- A non-ready task has a concrete blocker or split reason recorded.
- The intake result is traceable to GitHub Issue facts, not chat-only instructions.

## GitHub write-back

Write back when:

- The Issue is blocked.
- The Issue needs splitting.
- Owner Gate is required.
- The task is not suitable for OpenCode.
- The intake decision changes after new Issue comments or PR state.

The write-back must include the verdict, reason, and next action.

## Forbidden

- Do not modify repository files.
- Do not create an implementation branch.
- Do not approve or bypass Owner Gate.
- Do not infer missing acceptance criteria from chat history.
- Do not mark broad or multi-module work as ready without a split decision.
- Do not close Issues.

## Stop conditions

Stop and write back when:

- The Issue lacks acceptance criteria.
- The Issue spans multiple independent tasks that need separate PRs.
- Owner Gate is required but absent.
- A conflicting open PR already owns the same files or behavior.
- The task depends on unavailable secrets, private services, or external credentials.

## 3O alignment

- OpenSpec supplies scope, acceptance criteria, and split decisions.
- OpenCode executes only after this Skill marks the task ready.
- OMO can coordinate follow-up, review, and blocked-state routing, but does not override Owner Gate.

## Examples / QA scenarios

- Correct: An Issue asks for one docs-only file addition with validation by encoding check. Verdict: `ready`.
- Correct: An Issue asks for several independent deliverables with different validation paths. Verdict: `needs-splitting`.
- Incorrect: Creating a branch for an Issue that lacks validation criteria.
- Incorrect: Treating a chat message as sufficient Owner Gate approval.
