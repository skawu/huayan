---
name: retrospective-bot
description: Conduct structured post-mortem analysis: root cause, fix, verification, prevention, and whether AGENTS.md or Skills need updating.
---

# retrospective-bot

## When to use

- After a bug fix is merged.
- After a failed PR or rework cycle.
- After a regression or incident.
- At the end of a Batch Task to capture lessons.

## Inputs

- Issue and PR numbers involved
- Debug-radar output (if available)
- Review findings
- Timeline of events

## Execution flow

1. Summarize what happened (the issue, the fix, the timeline).
2. Identify root cause (technical, process, communication).
3. Verify that the fix was validated and works.
4. Identify prevention measures: new test, check in code-review, update docs.
5. Determine if AGENTS.md or any Skill needs updating to prevent recurrence.
6. If yes, open a follow-up Issue.

## Output format

```markdown
## Retrospective

| Item | Detail |
|------|--------|
| What happened | ... |
| Root cause | ... |
| Fix | ... |
| Validation | ... |
| Prevention | ... |
| AGENTS.md / Skill update needed | yes / no -> #N |

## Action items
- [ ] ...
```

## Forbidden

- Do not blame individuals — focus on process and system.
- Do not close the retrospective without action items.
- Do not create a Skill update Issue without PO approval.

## Huayan-specific rules

- If the bug was caused by missing `resources.qrc` update, add a check to `qt-cmake-qml-debug` Skill.
- If the bug was caused by incomplete Issue scope, update `issue-gardener` Skill.
- If the bug was caused by incomplete PR review, update `code-review` Skill checklist.
