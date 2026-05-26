# Test Plan Command

## Invokes

- `spec-aligner` skill (`.agents/skills/spec-aligner`)
- `debug-radar` skill (`.agents/skills/debug-radar`)
- `code-review` skill (`.agents/skills/code-review`)

## Input

- Source Issue
- Changed files list
- Build and test commands (from AGENTS.md)

## Execution steps

1. Run `spec-aligner` to define test scope and acceptance criteria.
2. Map each change to a specific verification: unit test, CTest, smoke test, manual check.
3. Include resource checks: verify `resources.qrc` for QML changes, `CMakeLists.txt` for C++ changes.
4. List the exact test commands.

## Output

```markdown
## Test Plan

| Change | Test method | Command | Expected result |
|--------|-------------|---------|-----------------|
| ...    | ...         | ...     | ...             |

### Resource checks
- resources.qrc: ok / needs-update
- CMakeLists.txt: ok / needs-update
```

## Forbidden

- Do not suggest tests that cannot be run locally.
- Do not propose tests outside the PR scope.
