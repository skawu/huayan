# issue-splitter

## When to use

Before claiming an Issue, when the Issue is not clearly atomic.

## Classification

Read the Issue and classify:

```
Epic           → direction, no PR boundary, needs splitting
Parent Task    → intermediary, has sub-tasks
needs-splitting → too large, unclear atomic boundary
Atomic Task    → one goal, one PR, one module, ready
```

## Atomic Task Test

An Issue is atomic only if ALL apply:

1. One goal (one sentence).
2. One main module or clear file group.
3. No cross-layer scope (don't mix model + UI + protocol).
4. One PR can complete it.
5. Clear out-of-scope written.
6. Local validation command or checklist exists.
7. Completion criteria defined.
8. Dependencies: `none` or explicit.

## How to split a non-atomic Issue

```
Original: "Implement device management"
├── Atomic 1: Device data schema (shared/core/)
├── Atomic 2: Device list UI (runtime/qml/)
├── Atomic 3: Device CRUD backend (runtime/backend/)
└── Atomic 4: ProtocolAdapter for Modbus device (shared/protocol/)
```

### Split rules

- Each atomic task must itself pass the Atomic Task Test.
- A batch task is only valid when all items are independently verifiable.
- Never split so thin that a single commit would suffice.
- Dependencies between atomic tasks must be declared.

## Output format

```markdown
## Issue Split Proposal

### Parent: #N — <title>

| Sub-Issue | Scope | Module | PR estimate |
|-----------|-------|--------|-------------|
| #N.1 | ... | ... | 1 |
| #N.2 | ... | ... | 1 |

### Dependency order
#N.1 → #N.2 → ...

### Out of scope
- ...
```

## Forbidden

- Do not split an already-atomic Issue.
- Do not merge multiple atomic tasks into one "I'll do it all" PR.
- Do not skip the split just because the work is small.
