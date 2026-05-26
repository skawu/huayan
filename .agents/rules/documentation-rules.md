# Documentation Rules

> Status: canonical

## YAML Frontmatter

Every doc file must include:
```yaml
---
Status: <canonical | canonical-draft | archive>
Language: EN | CN
Maintainer: <role>
Last updated: <YYYY-MM-DD>
---
```

## Bilingual Pairs

- EN/CN pairs use `_EN.md` / `_CN.md` suffix convention.
- When modifying one pair, update the other if the change is policy-relevant.
- `docs/README.md` (EN) and `docs/README_CN.md` (CN) are the doc center entries.

## Index Updates

- When adding a new doc directory, update `docs/README.md` and `docs/README_CN.md`.
- When adding a new canonical doc, update the relevant index.

## Prohibited

- Do not delete docs without governance approval.
- Do not create new docs without an Issue.
- Do not treat archive docs as current fact sources.
