# Review Command

## Invokes

- `code-review` skill
- `security-buddy` skill

## Input

- PR diff or branch name
- Source Issue number

## Execution steps

1. Run `code-review` to check scope, tests, docs, Qt/QML/CMake compliance, PR hygiene.
2. Run `security-buddy` to scan for secrets, license risks, injection vulnerabilities.
3. Combine findings into a single consolidated report.

## Output

Consolidated markdown report with: requirement check, unrelated changes, test coverage, documentation, security, Qt/QML/CMake compliance, license, PR hygiene, overall verdict.

## Forbidden

- Do not merge or approve — report only.
- Do not modify code during review.
