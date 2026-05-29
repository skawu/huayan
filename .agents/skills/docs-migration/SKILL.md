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

## Outputs

- Migration file mapping: list of source paths → destination paths for every moved/relinked document within the approved scope.
- Changed files inventory: scoped list of files added, moved, deleted, or re-indexed.
- Link integrity evidence: results of scoped reference/link search (`rg`) confirming no broken references introduced.
- Git diff hygiene: `git diff --check` output confirming no whitespace or encoding violations.
- Out-of-scope confirmation: explicit statement that no files outside the approved scope were modified.

## QA Scenarios

### Scenario: File move preserves content and links

- **Tool**: `git diff --check`, `rg` (ripgrep) for reference search.
- **Preconditions**: A docs migration moves 5 files but accidentally modifies a 6th file outside the approved scope.
- **Steps**:
  1. Run migration commands within the approved scope.
  2. Search for out-of-scope changes with `git diff --name-only`.
  3. Revert the unintended file change.
  4. Re-run validation and confirm clean diff.
- **Expected Result**: Only approved-scope files are modified; diff is clean.
- **Evidence**: `git diff --check` output, `git diff --name-only` list, migrated file inventory.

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
