---
name: code-review
description: Systematic pre-merge code review for Huayan — correctness, security, Qt/QML/CMake compliance, scope alignment, PR scope compliance, security vulnerability scan, and CI workflow review.
---

## Purpose

Every Huayan PR must pass a structured code review before merge. This skill provides a checklist-driven review covering requirement matching, unrelated changes, test coverage, documentation, security, Qt/QML/CMake rules, license compliance, PR hygiene, PR scope compliance, security vulnerability scan, and CI workflow review. Review is advisory — never approve or merge.

## When to use

- A PR is marked ready for review.
- Task specifies "review" or "code-review" in its description.
- Before replying to a rework request from PO review.
- As a self-review step before pushing a PR update.
- A PR introduces new dependencies requiring license audit.
- A PR modifies `.github/workflows/*.yml` and needs CI workflow audit.

## Inputs

- PR number and linked Issue number.
- Changed file list (`gh pr diff <N> --name-only`).
- Issue scope and acceptance criteria.
- Current branch diff context.
- Workflow YAML paths (if `.github/workflows/` modified).

## Outputs

- Per-item review verdict: pass / warn / fail.
- Concrete, actionable findings referencing file paths and line numbers.
- Classification: Block (must fix before merge), Warn (should fix), Info (note only).
- Security vulnerability findings with OWASP severity.
- CI workflow audit table: per-workflow permissions/secrets/runner/triggers.
- GitHub write-back: review comment on the PR.

## Steps

### A. 标准代码审查

1. **Confirm requirement match**: verify each changed file traces to the linked Issue scope. Flag out-of-scope changes.
2. **Check for unrelated changes**: files modified without Issue justification, style-only changes in unrelated modules, dependency bumps with no explanation.
3. **Verify test coverage**: look for new or updated test code, validation evidence referenced in PR, or an explicit reason why tests are not applicable.
4. **Check documentation**: behavior changes must update docs. API/schema changes must update relevant architecture or development docs.
5. **Security scan**: no hardcoded secrets, tokens, passwords, API keys, or internal paths. No path traversal vulnerabilities. No unsafe string formatting for shell/DB.
6. **Qt/QML/CMake compliance**: modified `.qml` → check `resources.qrc` updated; new `.qml` component → confirm `qmldir` or `resources.qrc` registration; modified `CMakeLists.txt` → verify target/source/resource change is explained; no GPL-only or Commercial-only dependency introduced.
7. **PR hygiene**: body references Issue, description is complete, no whitespace-only damage, commit messages follow `type(scope): description` format.

### B. PR Scope Compliance

8. **Scope drift check**: compare changed files against Issue acceptance criteria. Flag any file changed without Issue justification.
9. **Regression risk**: check for refactors touching unrelated subsystems, stale fact references, invalid doc links, or governance pattern drift.
10. **Validation evidence adequacy**: verify build, test, encoding check results are present in PR comments or referenced. Flag missing or inadequate evidence.

### C. Security Vulnerability Scan

11. **Secrets and credentials**: grep for `password`、`token`、`secret`、`api_key`、`cert` patterns in new/changed code. Confirm test placeholders are annotated with `TEST_PLACEHOLDER`.
12. **Log leakage**: scan for `qDebug`、`qWarning`、`spdlog`、`std::cout` calls that may output credentials, tokens, or sensitive paths.
13. **Injection prevention**: check user input paths (SQL queries, shell commands, file path concatenation) for parameterized/escaped handling.
14. **Path traversal**: verify file I/O with user-controlled paths is normalized and scope-restricted.
15. **Dependency license check**: read `CMakeLists.txt` for new `find_package`/`FetchContent` entries. Confirm SPDX license is Apache 2.0 / MIT / BSD / LGPL-compatible. Block GPL-only or Commercial-only.
16. **Configuration leak**: check diff for production configs, connection strings, internal API endpoints.

### D. CI Workflow Review

17. **List changed workflows**: from `git diff --name-only`, filter `.github/workflows/*.yml`.
18. **Permissions**: verify default is `contents: read`. Flag `write` permissions without documented justification.
19. **Secrets in workflows**: `${{ secrets.GITHUB_TOKEN }}` is safe. Custom secrets need intent declared in PR body. Flag `echo ${{ secrets.X }}` as log exposure.
20. **Runner**: `ubuntu-latest` safe. `self-hosted` requires Owner Gate approval comment on PR.
21. **Checkout**: `fetch-depth: 0` only when full history essential (e.g. branch-cleanup). Default to shallow.
22. **Triggers**: `pull_request_target` is dangerous — flag immediately. Verify branch filters on `push:`.
23. **Owner Gate**: release/deploy workflow changes or self-hosted runner changes require Owner Gate approval.

9. **Summarize findings** by severity. Write to PR. Keep chat short.

## Forbidden

- Do not merge, approve, or close the PR.
- Do not modify code during review.
- Do not widen the review scope beyond the PR diff.
- Do not skip security or CI workflow checks when applicable.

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

### Scenario: CI workflow introduces self-hosted runner
- **Tool**: `git diff`, file read of `.github/workflows/*.yml`
- **Preconditions**: A PR changes `runs-on: ubuntu-latest` to `runs-on: self-hosted`.
- **Steps**: Read the workflow file; confirm no Owner Gate approval comment exists on the PR.
- **Expected Result**: Review marks this as Block until Owner Gate approval is recorded.
- **Evidence**: Review comment on PR.

### Scenario: Workflow logs a secret
- **Tool**: `git diff`, grep for `${{ secrets.` in changed YAML
- **Preconditions**: A workflow step contains `echo ${{ secrets.DEPLOY_KEY }}`.
- **Steps**: Grep changed files for secret interpolation in `run:` blocks; trace output destination.
- **Expected Result**: Review marks this as Block with explanation of exposure risk.
- **Evidence**: Review comment + code suggestion to use masked output or environment variable.
