# Example: PR Description Generation

## Scenario

Developer modifies `AGENTS.md` and creates a new doc. Needs a PR body.

## Input Materials

- Source Issue
- Changed files list
- Validation outputs

## Invoked Skill

- `pr-narrator`

## Execution Steps

1. Read Issue scope.
2. List changed files.
3. Verify no out-of-scope files.
4. Collect validation evidence.
5. Generate PR body.

## Expected Output

PR body with Closes header, scope, out-of-scope, changed files, validation.

## Forbidden

- Do not fabricate validation results.
- Do not include internal paths or secrets.
