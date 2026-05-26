---
name: issue-gardener
description: Organize fuzzy requirements into clear, executable GitHub Issues with scope, acceptance criteria, and Atomic Task Gate classification.
---

# issue-gardener

## When to use

- A PO, PO agent, or stakeholder describes a requirement in chat or a high-level document.
- An existing Issue is too vague for a worker to implement.
- Before splitting an Epic or Parent Task into Atomic Tasks.

## Inputs

- Raw requirement text or conversation transcript
- Parent Issue number (if this is a sub-task split)
- Relevant architecture or product docs

## Execution flow

1. Read the raw requirement and any parent context.
2. Classify the requirement: Epic / Parent Task / Atomic Task / needs-splitting.
3. If not Atomic, split into clearly bounded Atomic Tasks.
4. For each Atomic Task, produce: title, goal, scope, out-of-scope, acceptance criteria, token-budget estimate.
5. Ensure each Atomic Task can be merged independently or explicitly states no-PR.

## Output format

For each new Issue:

```markdown
**Title**: short actionable title
**Parent**: #N (if applicable)
**Goal**: single sentence
**Scope**: bullet list
**Out of scope**: bullet list
**Acceptance criteria**: bullet list
**Token-budget**: S / M / L / XL
```

## Forbidden

- Do not guess technical implementation details.
- Do not create Issues outside the scope of the parent.
- Do not assign workers or set due dates.

## Huayan-specific rules

- An Atomic Task must have exactly one goal and one boundary.
- A task that would change QML must explicitly mention `resources.qrc` in scope.
- A task that would change C++ must explicitly mention CMakeLists.txt in scope.
