---
name: pr-narrator
description: Generate comprehensive, structured PR descriptions from git history, changed files, Issue scope, and validation evidence.
---

## Purpose

A PR with an empty or vague description wastes reviewer time, obscures regressions, and fails traceability requirements. This skill constructs a complete PR description — derived from git history, the linked Issue, changed files, and validation evidence — in Huayan's required format. The PR becomes self-documenting and review-ready.

## When to use

- Creating a new PR from a completed atomic task branch.
- Updating a PR description after rework or validation.
- A reviewer requests a clearer PR description.
- Before merging, as final evidence write-back.

## Inputs

- Linked Issue number and scope.
- Branch name and commit history (`git log main..HEAD --oneline`).
- Changed file list (`git diff main...HEAD --name-only`).
- Validation evidence (build output, ctest results, encoding check, manual test notes).
- Current PR body if updating an existing PR.

## Outputs

- Complete PR description in Huayan format: Title, Closes #N, Scope, Out of Scope, Changed Files, Validation, Notes.
- GitHub write-back: PR body updated via `gh pr edit <N> --body "..."`.

## Steps

1. **Read the linked Issue**: extract scope, acceptance criteria, out-of-scope declarations.
2. **Collect commit history**: `git log main..HEAD --oneline` for the branch. Summarize into a coherent narrative.
3. **List changed files**: `git diff main...HEAD --name-only`. Categorize by module (runtime, qml, core, tests, docs, ci, tools).
4. **Verify scope alignment**: cross-reference changed files against the Issue scope. Flag any file that appears out of scope — resolve before proceeding.
5. **Collect validation evidence**:
   - Build: `cmake --build build --parallel` (pass/fail).
   - Tests: `ctest --test-dir build --output-on-failure` (N passed, M failed).
   - Encoding: `python tools/ai-governance/check_text_encoding.py` (pass/fail).
   - PR hygiene: `git diff main...HEAD --check` (pass/fail).
6. **Construct PR body** using the required format:
   ```
   Closes #<N>
   
   ## Scope
   <one-line summary of what was done and why>
   
   ## Out of Scope
   <explicitly what was NOT done, even if related>
   
   ## Changed Files
   - `path/file` — <brief reason for change>
   - ...
   
   ## Validation
   - Build: pass
   - CTest: N/N pass
   - Encoding check: pass
   - PR diff check: pass
   
   ## Notes
   <migration hints, deployment notes, follow-up tasks, etc.>
   ```
7. **Create or update PR**: `gh pr create --title "..." --body "..."` or `gh pr edit <N> --body "..."`.
8. **Return PR URL** in chat.

## Forbidden

- Do not fabricate validation results. If a check was not run, write "not run" or omit.
- Do not include internal paths, hostnames, or personal identifiers.
- Do not omit the out-of-scope section.

## QA Scenarios

### Scenario: Fresh PR with complete evidence
- **Tool**: `gh pr create`, `gh pr view`
- **Preconditions**: Branch `fix/tag-crash-456` has 3 commits, all tests pass, encoding check passes, Issue #456 has clear scope.
- **Steps**: Run git log to confirm commit history; collect validation from build/test output; construct PR body per format; create PR via `gh pr create`.
- **Expected Result**: PR is created with complete description: Closes #456, Scope matches Issue, Out of Scope defined, Changed Files listed with reasons, Validation all pass, PR URL returned.
- **Evidence**: `gh pr view <N>` showing full body.

### Scenario: Updating PR after rework
- **Tool**: `gh pr edit`
- **Preconditions**: PR #50 received review feedback requesting 2 file changes. Changes made, tests re-run.
- **Steps**: Update changed files list reflecting the rework diff; re-run validation; append a "Rework v2" note or update existing sections; use `gh pr edit` to update the body.
- **Expected Result**: PR body updated with latest file list and re-run validation. Original scope reference preserved.
- **Evidence**: `gh pr view 50` showing updated body + validation timestamp.
