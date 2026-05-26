# Review Command

## Invokes

- `code-review` skill (`.agents/skills/code-review`)
- `security-buddy` skill (`.agents/skills/security-buddy`)

## Input

- PR diff or branch name
- Source Issue number

## Execution steps

1. Run `code-review` to check scope, tests, docs, Qt/QML/CMake compliance, PR hygiene.
2. Run `security-buddy` to scan for secrets, license risks, injection vulnerabilities.
3. Combine findings into a single consolidated report.

## Output

Consolidated markdown report with:

- Requirement check
- Unrelated changes
- Test coverage
- Documentation
- Security
- Qt/QML/CMake compliance
- License
- PR hygiene
- Overall: approve / needs-rework / blocked

## Forbidden

- Do not merge or approve — report only.
- Do not modify code during review.
