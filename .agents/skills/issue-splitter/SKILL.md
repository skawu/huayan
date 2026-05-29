---
name: issue-splitter
description: Split large GitHub Issues into atomic, independently verifiable sub-tasks following Huayan Atomic Task Gate rules.
---

## Purpose

Large Issues with cross-layer scope, unclear PR boundaries, or ambiguous completion criteria cannot be directly developed. They must be decomposed into atomic sub-tasks that each pass the Huayan Atomic Task Gate. This skill provides a rigorous split methodology, ensuring every sub-task is independently claimable, testable, and completable in one PR.

## When to use

- An Issue is labeled `needs-splitting` or `epic`.
- A worker runs `issue-triage` and the classifier outputs `needs-splitting`.
- Before claiming any Issue that does not obviously pass the Atomic Task Test.
- The Issue scope spans multiple modules (e.g. model + UI + protocol).

## Inputs

- GitHub Issue number and body.
- Repo module/directory structure for scope mapping.
- Existing dependency graph between Issues (if any).

## Outputs

- Split proposal table: each sub-Issue with scope, module, PR estimate, dependencies.
- Dependency order declaration.
- Out-of-scope items for the parent Issue.
- GitHub write-back: comment with the split proposal for PO approval.

## Steps

1. **Read the parent Issue** completely. Identify all scope items, modules, layers, and implied work.
2. **Apply Atomic Task Test** to the parent. If it passes, stop — do not split. If it fails, note which criteria fail and why.
3. **Identify natural module boundaries**: data schema (shared/core), backend logic (runtime/backend), UI (runtime/qml), protocol adapters (shared/protocol), tests, docs. Do not mix layers in one atomic task.
4. **Decompose into sub-tasks**, each covering exactly one module. Each sub-task must:
   - Have one goal (one sentence).
   - Target one main module or file group.
   - Not mix model + UI + protocol.
   - Be completable in one PR.
   - Have clear out-of-scope.
   - Have a verifiable acceptance criterion.
   - Declare dependencies (`none` or explicit Issue reference).
5. **Order sub-tasks** by dependency. Each sub-task lists `Depends on` or `none`.
6. **Declare out-of-scope** for the parent: what is explicitly not included in this split.
7. **Write split proposal** as a comment on the parent Issue. Wait for PO approval before creating sub-Issues.

## Split rules

- Never split an already-atomic Issue.
- Never merge multiple atomic tasks into one "catch-all" PR.
- Don't split so thin that a single commit would suffice.
- Only batch tasks are valid when all items are independently verifiable.
- Dependencies between sub-tasks must be explicit.

## QA Scenarios

### Scenario: Cross-layer Issue correctly split
- **Tool**: `gh issue view <N>`, file read for module structure
- **Preconditions**: Issue "Add device configuration page" involves: device data model (core), REST API (backend), QML form (UI), and Modbus adapter.
- **Steps**: Apply Atomic Task Test — fails (mixes model, backend, UI, protocol). Identify 4 module boundaries. Create 4 sub-tasks with dependency order: model → backend → UI; protocol independent. Write split proposal with table.
- **Expected Result**: 4 atomic sub-tasks, each with one module, clear dependencies. Parent labeled `parent-task`.
- **Evidence**: Comment on the Issue with split proposal table + dependency order.

### Scenario: Already-atomic Issue — no split performed
- **Tool**: `gh issue view <N>`
- **Preconditions**: Issue "Fix tag name validation in TagService" with scope limited to `src/runtime/core/tagservice.cpp`, clear fix description, and test case.
- **Steps**: Apply Atomic Task Test — all 8 criteria pass. Output: "This Issue is already atomic. No split needed."
- **Expected Result**: No split. Report confirms atomic status.
- **Evidence**: Comment or summary confirming atomic test pass.
