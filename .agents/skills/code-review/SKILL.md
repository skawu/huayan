---
name: code-review
description: Pre-submit code review covering requirements, unrelated changes, tests, documentation, security, Qt/QML/CMake compliance, and license.
---

# code-review

## When to use

- Before opening a PR.
- Before requesting PO review on a PR.
- When reviewing a PR from another worker.

## Inputs

- PR diff or branch name
- Source Issue
- Changed files list

## Execution flow

1. **Requirement check**: Does the PR match the Issue scope? Any out-of-scope changes?
2. **Unrelated changes**: Are there modifications outside the declared scope?
3. **Test coverage**: Are there adequate tests or validation evidence?
4. **Documentation**: Are docs updated if the PR changes behavior?
5. **Security**: Are secrets, tokens, credentials, or production config exposed?
6. **Qt/QML/CMake compliance**: Are `resources.qrc` and `CMakeLists.txt` updated when needed?
7. **License**: Are there new dependencies with GPL-only or Commercial-only licenses?
8. **PR hygiene**: Is the PR body complete (scope, out-of-scope, validation)?

## Output format

```markdown
## Review Findings

| Area | Status | Details |
|------|--------|---------|
| Requirement | pass / fail | ... |
| Unrelated changes | pass / fail | ... |
| Tests | pass / fail | ... |
| Docs | pass / fail | ... |
| Security | pass / fail | ... |
| Qt/QML/CMake | pass / fail | ... |
| License | pass / fail | ... |
| PR hygiene | pass / fail | ... |

**Overall**: approve / needs-rework / blocked
```

## Forbidden

- Do not merge, close, or approve the PR — only provide review findings.
- Do not modify code during review.
- Do not treat review findings as PO final acceptance.

## Huayan-specific rules

- Any QML change must have `resources.qrc` check result.
- Any C++ change must have `CMakeLists.txt` check result.
- No GPL-only or Commercial-only dependencies without Owner Gate.
- No secrets in code: check for hardcoded API keys, tokens, passwords, certs.
