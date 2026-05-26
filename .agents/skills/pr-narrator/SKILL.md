---
name: pr-narrator
description: Generate a PR description that clearly explains scope, out-of-scope, changed files, and validation evidence.
---

# pr-narrator

## When to use

- After implementing changes and before creating a PR.
- When updating an existing PR body.

## Inputs

- Source Issue number and title
- Git diff or list of changed files
- Validation command outputs (test, lint, encoding check)
- Branch name

## Execution flow

1. Read the source Issue for scope and out-of-scope.
2. List all changed files with brief descriptions.
3. Verify that no file outside the declared scope was changed.
4. Collect validation outputs: git diff --check, text encoding, test results, grep verification.
5. Generate the PR body with:
   - `Closes #N` header
   - Scope section
   - Out-of-scope section
   - Changed files with descriptions
   - Validation evidence

## Output format

```markdown
Closes #N

## Scope
...

## Out of scope
...

## Changed files
- `path/to/file`: what changed and why

## Validation
- `git diff --check`: pass
- `python tools/ai-governance/check_text_encoding.py`: pass
- ...
```

## Forbidden

- Do not fabricate or guess validation results — only include what was actually run.
- Do not include secrets, tokens, or internal paths.
- Do not claim out-of-scope items that were actually changed.

## Huayan-specific rules

- Always include `resources.qrc` in the changed files section when QML files are modified.
- Always include `CMakeLists.txt` in the changed files section when C++ sources are modified.
- Always mention if the PR is governance-only (docs, rules, skills) vs. code changes.
