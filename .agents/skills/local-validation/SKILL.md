---
name: local-validation
description: Run the minimum required Huayan local validation for a scoped change, classify failures correctly, and write validation evidence back to GitHub before PR updates.
---

## Purpose

Standardize local validation and failure classification for Huayan tasks.

## When to use

- Before creating or updating a PR.
- After a rework requested by PO review.
- When an Issue requires local validation evidence.

## Inputs

- Changed files.
- Task type and allowed validation commands.
- Repository-specific validation scripts or checks.

## Steps

1. Determine the minimum validation required by the task type.
2. Run local validation before PR creation or PR update.
3. Record exact commands and outcomes.
4. If a check fails, classify whether it is code-failure, environment-failure, ci-baseline-failure, or quota-limited where applicable.
5. Re-run targeted checks after fixes when needed.

## Validation

- Docs tasks: `git diff --check` and `python tools/ai-governance/check_text_encoding.py`
- Code tasks: task-specific compile, test, or smoke commands from the Issue or project docs
- Manual scope check of changed files

## GitHub write-back

- Write local validation results to GitHub before opening or updating the PR.
- Include commands, pass/fail result, and failure classification when relevant.
- Keep chat output short and point back to GitHub.

## Forbidden

- Do not skip required local validation because CI exists.
- Do not label every Actions failure as a code failure.
- Do not claim ready-for-review without writing validation evidence back.

## Blocked conditions

- Required validation tooling is missing.
- Validation fails and the cause is unresolved.
- The task requires a local check that cannot be run safely in the current environment.
