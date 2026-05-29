---
name: code-review
description: Systematic pre-merge code review for Huayan — correctness, security, Qt/QML/CMake compliance, and scope alignment.
---

## Purpose

Every Huayan PR must pass a structured code review before merge. This skill provides a checklist-driven review covering requirement matching, unrelated changes, test coverage, documentation, security, Qt/QML/CMake rules, license compliance, and PR hygiene. Review is advisory — never approve or merge.

## When to use

- A PR is marked ready for review.
- Task specifies "review" or "code-review" in its description.
- Before replying to a rework request from PO review.
- As a self-review step before pushing a PR update.

## Inputs

- PR number and linked Issue number.
- Changed file list (`gh pr diff <N> --name-only`).
- Issue scope and acceptance criteria.
- Current branch diff context.

## Outputs

- Per-item review verdict: pass / warn / fail.
- Concrete, actionable findings referencing file paths and line numbers.
- Classification: Block (must fix before merge), Warn (should fix), Info (note only).
- GitHub write-back: review comment on the PR.

## Steps

1. Confirm requirement match: verify each changed file traces to the linked Issue scope. Flag out-of-scope changes.
2. Check for unrelated changes: files modified without Issue justification, style-only changes in unrelated modules, dependency bumps with no explanation.
3. Verify test coverage: look for new or updated test code, validation evidence referenced in PR, or an explicit reason why tests are not applicable.
4. Check documentation: behavior changes must update docs. API/schema changes must update relevant architecture or development docs.
5. Security scan: no hardcoded secrets, tokens, passwords, API keys, or internal paths. No path traversal vulnerabilities. No unsafe string formatting for shell/DB.
6. Qt/QML/CMake compliance: modified `.qml` → check `resources.qrc` updated; new `.qml` component → confirm `qmldir` or `resources.qrc` registration; modified `CMakeLists.txt` → verify target/source/resource change is explained; no GPL-only or Commercial-only dependency introduced.
7. PR hygiene: body references Issue, description is complete, no whitespace-only damage, commit messages follow `type(scope): description` format.
8. Summarize findings by severity. Write to PR. Keep chat short.

## Forbidden

- Do not merge, approve, or close the PR.
- Do not modify code during review.
- Do not widen the review scope beyond the PR diff.

## QA Scenarios

### Scenario: QML file added without resources.qrc update
- **Tool**: `gh pr diff --name-only`, file read
- **Preconditions**: PR adds `src/runtime/qml/NewPanel.qml` but does not touch `resources.qrc`.
- **Steps**: Compare changed file list against `resources.qrc` contents; check if the new QML is referenced.
- **Expected Result**: Review marks this as Warn (new component unreachable at runtime) with reference to `resources.qrc`.
- **Evidence**: Review comment citing the new QML path and the relevant `.qrc` file.

### Scenario: Hardcoded secret in C++ source
- **Tool**: grep on changed files
- **Preconditions**: A `.cpp` file contains `const QString apiKey = "sk-xxxxx";`.
- **Steps**: Scan changed files for patterns matching secret/key/token/password; verify whether it's a real secret or test placeholder.
- **Expected Result**: Review marks this as Block with concrete line reference. If test placeholder, suggest `TEST_PLACEHOLDER` comment.
- **Evidence**: Review comment with file path, line number, and suggested fix.
