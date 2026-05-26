# Doc Review Command

## Invokes

- `docs-whisperer` skill (`.agents/skills/docs-whisperer`)
- `code-review` skill (`.agents/skills/code-review`)

## Input

- List of changed doc files
- Docs entry points: README.md, README_CN.md, documentation-index.md

## Execution steps

1. Run `docs-whisperer` to verify: YAML frontmatter, bilingual pairs, index updates.
2. Run `code-review` docs section to verify scope claims match doc changes.
3. Report any missing pair, stale frontmatter, or index gap.

## Output

```markdown
## Doc Review

| File | Frontmatter | Pair | Index |
|------|-------------|------|-------|
| ...  | ok / fix    | ok / missing | ok / needs-update |

### Required actions
- ...
```

## Forbidden

- Do not modify docs outside the current PR scope.
- Do not create new docs without an Issue.
