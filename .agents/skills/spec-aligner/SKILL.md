---
name: spec-aligner
description: Align requirements by producing a structured scope document with background, goal, scope, out-of-scope, impacted modules, acceptance criteria, risks, and open questions.
---

# spec-aligner

## When to use

- Before starting implementation on a new Issue or PR.
- When the existing Issue description lacks scope, out-of-scope, or acceptance criteria.
- During PO review to verify scope compliance.

## Inputs

- GitHub Issue URL or text
- Related PR diff or branch name (optional)
- Relevant docs or architecture references

## Execution flow

1. Read the GitHub Issue.
2. Extract or infer: background, single measurable goal, in-scope items, explicit out-of-scope items.
3. Identify impacted modules: runtime, designer, shared/core, docs, tests, cmake, qrc, workflow.
4. Define acceptance criteria (pass/fail per item).
5. List risks (assumptions, dependencies, unknowns).
6. Note open questions needing PO answer.
7. Output the structured document.

## Output format

A markdown section with the following headers:

- Background
- Goal
- Scope
- Out of scope
- Impacted modules
- Acceptance criteria
- Risks
- Open questions

## Forbidden

- Do not expand scope beyond the GitHub Issue.
- Do not replace the GitHub Issue as a task source.
- Do not add technical design decisions unless explicitly requested.

## Huayan-specific rules

- Impacted modules must always list `resources.qrc` when QML files are involved.
- Impacted modules must always list `CMakeLists.txt` when C++ sources are added/removed.
