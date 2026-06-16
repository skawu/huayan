---
name: issue-gardener
description: "Review GitHub Issue metadata and readiness. Default behavior is advisory-only; labels, milestones, assignees, comments, or state changes may be applied only when explicitly authorized by the Issue, PR, or Owner Gate."
---

# issue-gardener

## Purpose

This Skill keeps Huayan GitHub Issues clear, classifiable, and ready for Atomic Task Gate evaluation without giving an Agent default permission to mutate Issue metadata.

It is an advisory-first governance Skill. Its normal output is a recommendation: labels to add, milestone suggestion, assignee suggestion, completeness gaps, Atomic Task Gate readiness, and follow-up action proposal.

Actual Issue mutation is allowed only when the current task explicitly authorizes it.

## When to use

Use this Skill when:

- A new Issue has incomplete labels, milestone, assignee, or readiness information.
- A backlog grooming task asks for Issue classification recommendations.
- A milestone or sprint planning task needs Issue hygiene review.
- An Issue appears stuck because its scope, status, owner, or Atomic Task Gate readiness is unclear.
- A PR or Issue asks for authorized metadata maintenance.

Do not use this Skill to bypass Issue templates, Owner Gate, Atomic Task Gate, or reviewer judgment.

## Inputs

- GitHub Issue number or a scoped list of Issues.
- Current label taxonomy, milestone policy, and assignment policy if available.
- Issue title, body, comments, labels, milestone, assignees, and current state.
- Related PR, parent Issue, milestone, or Owner Gate record when relevant.
- Explicit authorization when actual metadata mutation is requested.

## Outputs

Default output:

- Issue classification recommendation.
- Suggested type, priority, status, milestone, assignee, and Atomic Task Gate readiness.
- Completeness gap list.
- Suggested Issue comment text when clarification is needed.
- Summary table of recommendations.

Authorized output:

- Applied metadata changes only when explicit authorization exists.
- Evidence of the applied change.
- Short rationale linking the change to Issue / PR scope or Owner Gate.

## Permission model

### Advisory-only by default

Without explicit authorization, the Agent must not change:

- labels
- milestone
- assignees
- Issue title
- Issue body
- Issue state
- linked PR state
- project fields

The Agent may only produce recommendations and optional comment drafts.

### Authorized mutation

Metadata changes may be applied only when at least one of the following is true:

- The current user explicitly instructs the Agent to update the specified Issue metadata.
- A GitHub Issue or PR states that metadata maintenance is in scope.
- An Owner Gate record authorizes the change.
- A repository governance task explicitly grants a bounded mutation scope.

Authorization must be scoped. A request to review Issues is not the same as permission to edit them.

## Steps

1. **Read the Issue**
   - Inspect title, body, labels, milestone, assignees, comments, linked PRs, and current state.

2. **Classify the Issue**
   - Recommend type labels such as bug, feature, docs, test, build, chore, or refactor when supported by the Issue content.
   - Do not invent taxonomy that does not exist in the repository.

3. **Assess Atomic Task Gate readiness**
   - Determine whether the Issue appears atomic, needs splitting, is a parent task, is an epic, or is blocked by missing information.
   - Output a recommendation; do not apply gate labels unless authorized.

4. **Assess priority and milestone**
   - Suggest P0 / P1 / P2 / P3 priority only when evidence supports it.
   - Suggest milestone only when a repository milestone policy or project plan supports it.

5. **Check completeness**
   - Check whether the Issue includes scope, non-goals, acceptance criteria, dependencies, validation evidence, and Owner Gate needs.
   - If information is missing, prepare a clarification comment draft.

6. **Decide whether mutation is allowed**
   - If not authorized, stop at recommendations.
   - If authorized, apply only the specific approved metadata changes.

7. **Record evidence**
   - For advisory-only work, record the recommendation summary.
   - For authorized mutation, record what changed, why it was allowed, and where the authorization came from.

## Validation

For advisory-only review:

- Confirm no Issue metadata was changed.
- Confirm each recommendation is tied to Issue evidence.
- Confirm missing information is expressed as a request, not as an invented fact.

For authorized metadata mutation:

- Confirm the authorization source is cited in the PR or Issue comment.
- Confirm only approved fields were changed.
- Confirm the resulting Issue state matches the requested scope.
- Confirm the action is traceable through GitHub Issue / PR history.

## Forbidden

Do not:

- Change labels, milestone, assignees, title, body, project fields, or state without explicit authorization.
- Treat backlog review, triage, or grooming as permission to mutate Issues.
- Invent missing acceptance criteria from chat context.
- Convert parent tasks or epics into executable atomic tasks without Atomic Task Gate evidence.
- Close Issues as completed unless the linked PR / evidence and authorized workflow support closure.
- Add labels that do not exist in the repository without prior approval.
- Remove labels or milestones to hide ambiguity.
- Use process notes as long-lived docs content.

## Stop conditions

Stop and request clarification through Issue / PR when:

- The Issue lacks enough information to classify safely.
- Repository label or milestone taxonomy is unknown.
- The requested mutation is broad, vague, or unbounded.
- The task asks to close, assign, retitle, or relabel many Issues without a clear authorization source.
- The Issue appears to require Owner Gate.
- Existing labels or comments conflict with the proposed classification.

## Evidence examples

Advisory-only output:

```markdown
Issue hygiene recommendation for #123:

- Suggested type: docs
- Suggested readiness: needs-splitting
- Suggested milestone: none until scope is narrowed
- Missing fields: acceptance criteria, validation evidence
- Suggested comment: ...

No metadata changed.
```

Authorized mutation output:

```markdown
Applied authorized Issue metadata update for #123:

- Added label: docs
- Added label: needs-splitting
- Authorization: #123 explicitly requested Issue metadata update
- Evidence: GitHub Issue history
```

## 3O alignment

- `atomic-task-gate` decides whether an Issue is ready for execution.
- OpenSpec may help clarify or split non-atomic Issues.
- OpenCode must not start implementation based only on issue-gardener recommendations.
- Oh-My-OpenAgent may assist backlog review but must not mutate Issue metadata unless explicitly authorized.
- Owner Gate is required for broad issue cleanups, milestone-wide changes, or governance policy changes.
