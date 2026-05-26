# MR Summary Command

## Invokes

- `pr-narrator` skill
- `docs-whisperer` skill

## Input

- Source Issue number
- Git diff or list of changed files
- Validation command outputs

## Execution steps

1. Run `pr-narrator` to generate the PR body: scope, out-of-scope, changed files, validation.
2. If docs changed, run `docs-whisperer` to check bilingual pairs, frontmatter, and index updates.
3. Merge into a complete PR description.

## Output

Complete PR body with Closes header, scope, out-of-scope, changed files, validation evidence, docs sync status.

## Forbidden

- Do not fabricate validation results.
- Do not include secrets or internal paths.
