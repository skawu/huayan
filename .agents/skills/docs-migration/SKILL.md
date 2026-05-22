---
name: docs-migration
description: Execute narrow Huayan documentation migration tasks without changing document meaning, preserving canonical fact sources, archive boundaries, and GitHub review evidence.
---

## Purpose

Guide scoped documentation restructuring and migration work in Huayan.

## When to use

- A GitHub Issue authorizes a docs migration or clean-room batch.
- The task is limited to specific files or directories.
- The worker must preserve document meaning while changing location or index structure.

## Inputs

- GitHub Issue or batch ID.
- Allowed file or directory scope.
- Canonical destination rules.
- Required archive or superseded-directory handling.

## Steps

1. Read the GitHub Issue and PO comments for exact scope.
2. Inventory only the allowed files and directories.
3. Move, relink, or re-index docs without changing their core content meaning unless the Issue explicitly allows it.
4. Preserve canonical current-fact sources and historical archive boundaries.
5. Keep superseded transition entries minimal.
6. Re-check links, inventory notes, and allowed-scope references only.

## Validation

- `git diff --check`
- scoped file list review
- scoped reference or link search with `rg`
- manual check that no out-of-scope docs changed

## GitHub write-back

- Write claim and plan before editing.
- Write result with changed files, validation, and explicit out-of-scope confirmation.
- Use three-line chat status after GitHub write-back.

## Forbidden

- Do not migrate directories outside the approved scope.
- Do not rewrite normative meaning unless explicitly requested.
- Do not delete document bodies when the task only allows restructuring.
- Do not mix governance edits with content migration unless the Issue allows both.

## Blocked conditions

- Canonical destination is unclear.
- Scope conflicts with current repository state.
- Existing docs require PO direction to classify current vs archive status.
