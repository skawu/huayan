# MR Summary Command

## Invokes

- `pr-narrator` skill (`.agents/skills/pr-narrator`)
- `docs-whisperer` skill (`.agents/skills/docs-whisperer`)

## Input

- Source Issue number
- Git diff or list of changed files
- Validation command outputs

## Execution steps

1. Run `pr-narrator` to generate the PR body: scope, out-of-scope, changed files, validation.
2. If docs are changed, run `docs-whisperer` to check bilingual pairs, frontmatter, and index updates.
3. Merge into a complete PR description.

## Output

Complete PR body markdown with:

- Closes #N header
- Scope
- Out of scope
- Changed files
- Validation evidence
- Docs sync status (if applicable)

## Forbidden

- Do not fabricate validation results.
- Do not include secrets or internal paths.
