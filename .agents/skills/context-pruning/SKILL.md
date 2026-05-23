---
name: context-pruning
description: Use this skill before and during Huayan tasks to select only the required GitHub facts, docs, files, and validation context for the current Atomic Task, reducing token cost without weakening gates or traceability.
---

## Purpose

Guide Huayan workers to load only the context required for the current Atomic Task while preserving GitHub fact-source priority, local validation, traceability, and hard execution gates.

## When to use

- Before claiming a new Atomic Task from GitHub.
- Before implementation or document editing starts.
- Before writing PR bodies or Issue results.
- Before PO review handling or rework.
- Before branch-cleanup tasks.
- When token budget is constrained but correctness and evidence must remain intact.

## Inputs

- Current GitHub Issue and current PR, if one exists.
- `AGENTS.md` and required Huayan entry docs for the current task class.
- Changed files, allowed scope, and validation requirements.
- Current worker profile when the task depends on runtime-specific behavior.
- Current token-budget expectation: S, M, L, or XL.

## Context tiers

### Always-load

- `AGENTS.md`
- current Atomic Issue
- current PR, if one exists
- changed files or target file list
- required worker profile or shared skill directly needed by the task

### Task-specific

- only docs, files, directories, or validation scripts explicitly required by the Issue or PR
- only the minimum related index or mapping docs needed to place the work correctly
- only the current batch or governance rule explicitly referenced by the task

### On-demand

- search or open additional docs only after a concrete fact gap is detected
- inspect neighboring files only when a path fix, validation dependency, or unresolved contradiction requires it
- read archive material only if the current task explicitly requires historical traceability

### Forbidden-by-default

- unrelated old chats
- archive docs not required by the current task
- unrelated old PRs or old Issues
- broad repo scans without a task-shaped target
- historical queue batches that are not part of the current GitHub task

## Dynamic pruning loop

### Before task claim

1. Read `AGENTS.md`, the current Atomic Issue, and only the minimum task-class rules.
2. Confirm scope, out-of-scope items, write-back expectations, and completion rule.
3. Do not preload unrelated docs, old PRs, or broad repository context.

### Before implementation

1. Load only the files the Issue allows plus the smallest necessary index or dependency surface.
2. Prune exploratory context that no longer affects the implementation path.
3. Keep only evidence needed to defend scope and correctness.

### Before PR body

1. Re-open only the final changed files, validation outputs, and GitHub task requirements.
2. Summarize outcome, validation, and out-of-scope confirmation without replaying full exploration history.
3. Move detailed evidence into GitHub write-back rather than long chat expansions.

### Before PO review

1. Load only the review comment, current diff, impacted files, and the governing Issue or PR text.
2. Remove unrelated earlier attempts once the accepted rework scope is known.
3. Re-validate only the files and checks affected by the requested rework.

### Before branch-cleanup

1. Load only the cleanup Issue, source PR state, branch state, and open-PR usage check.
2. Do not reopen implementation docs or prior migration materials.
3. Keep only the evidence needed to prove merged-main, branch-unused, deletion, and write-back.

## Token-budget mapping

### S

- Load `AGENTS.md`, current Issue, current PR if present, target files, and required validation only.
- Avoid reading secondary indexes unless the task is blocked without them.

### M

- Load the S set plus one layer of task-specific governance or mapping docs named by the Issue.
- Allow one targeted search pass for missing facts.

### L

- Load the M set plus limited supporting docs needed to resolve classification, placement, or validation ambiguity.
- Keep exploration bounded to the active task surface.

### XL

- Use only when the task is high-risk or explicitly requires deep governance review.
- Even at XL, keep archive, old PR, and broad repo history out unless the task explicitly depends on them.

## Evidence rules

- Do not prune away the current GitHub Issue, current PR state, changed files, or required validation evidence.
- Do not omit facts required to prove scope compliance, merge state, branch state, or local verification.
- Keep the minimum evidence set that can justify the final GitHub write-back.
- If a missing fact could change the action, search it instead of inferring.

## GitHub write-back

- Write short status summaries in chat only.
- Put detailed validation, scope confirmation, and blocked reasons into GitHub comments or PR body.
- Link evidence to the current Issue or PR rather than repeating long narrative context in chat.
- Keep GitHub write-back concise, but never omit required proof such as validation status or branch-state checks.

## Forbidden

- Do not use token reduction as a reason to skip `AGENTS.md`, the current Atomic Issue, local validation, or required GitHub checks.
- Do not weaken Atomic Task Gate, Owner Gate, PR discipline, branch-cleanup discipline, or completed definition.
- Do not replace GitHub facts with memory from old chats.
- Do not treat archive documents as current facts unless the task explicitly requires historical evidence.

## Blocked conditions

- The current task is not atomic or has no clear GitHub source.
- Required facts conflict and cannot be resolved from the current Issue, PR, or allowed files.
- The worker cannot determine the minimum evidence set needed for safe write-back.
- The task requires broader context only because current rules or file placement are unclear and need PO direction.
