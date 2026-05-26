---
name: docs-whisperer
description: Scan documentation changes for synchronization issues, missing bilingual pairs, stale frontmatter, and index updates.
---

# docs-whisperer

## When to use

- After modifying docs in any subdirectory under `docs/`.
- Before creating or updating a PR that includes doc changes.
- During review of a PR with doc changes.

## Inputs

- List of changed doc files (from git diff or branch)
- Docs entry points: `docs/README.md`, `docs/README_CN.md`, `docs/00-project/documentation-index.md`

## Execution flow

1. For each changed doc file:
   - Verify it has YAML frontmatter with Status, Language, Last updated.
   - Check if a bilingual pair (EN/CN) exists and was also updated.
   - Check if any index or README file needs updating.
2. Check if the doc directory's README or index reflects the change.
3. Output a sync status report.

## Output format

```markdown
## Doc Sync Report

| File | Status | Pair | Index |
|------|--------|------|-------|
| `docs/.../file.md` | ok / needs-update | ok / missing | ok / needs-update |

### Actions required
- ...
```

## Forbidden

- Do not modify docs outside the current PR scope.
- Do not create new docs without an Issue.
- Do not archive or delete docs without explicit governance approval.

## Huayan-specific rules

- YAML frontmatter must have: `Status`, `Language`, `Maintainer`, `Last updated` at minimum.
- bilingual pairs use `_EN.md` / `_CN.md` suffix convention.
- Always update `docs/README.md` or `docs/README_CN.md` when a new directory section is added.
