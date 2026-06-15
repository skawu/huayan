# Huayan Documentation Index

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: docs/00-project/documentation-index_CN.md
> Issue: #677

## 1. Purpose

This document indexes the stable documentation entries of Huayan.

Long-lived documents describe product targets, model specifications, architecture boundaries, delivery rules, and runtime rules. Progress, task records, and short-term status belong to Issue, PR, and Release records.

## 2. Product definition

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

SCADA/HMI is one runtime visualization and delivery form inside Huayan, not the top-level product definition.

## 3. Primary entries

| Entry | Purpose |
|---|---|
| `README.md` | Project overview. |
| `README_CN.md` | Chinese project overview. |
| `docs/README.md` | English documentation center. |
| `docs/README_CN.md` | Chinese documentation center. |
| `docs/00-project/product-target_CN.md` | Product target specification. |
| `docs/01-product/capability-map_CN.md` | Product capability specification. |
| `AGENTS.md` | Maintainer and agent entry. |

## 4. Documentation classes

| Class | Directory |
|---|---|
| Project / Governance | `docs/00-project/` |
| Product / Business | `docs/01-product/` |
| Roadmap / Planning | `docs/02-roadmap/` |
| Architecture / Model | `docs/03-architecture/` |
| Development / Engineering | `docs/04-development/` |
| AI Project OS | `docs/05-ai-project-os/` |
| Design / UX / Assets | `docs/06-design/` |
| Release / QA | `docs/07-release/` |
| Archive / Historical | `docs/archive/` and `archive/` |

## 5. Recommended reading order

### Product

1. `README.md` or `README_CN.md`
2. `docs/README.md` or `docs/README_CN.md`
3. `docs/00-project/product-target_CN.md`
4. `docs/01-product/product-definition.md`
5. `docs/01-product/capability-map_CN.md`
6. `docs/02-roadmap/`

### Architecture and development

1. `docs/03-architecture/README.md` or `docs/03-architecture/README_CN.md`
2. `docs/03-architecture/project-schema.md`
3. `docs/03-architecture/page-schema.md`
4. `docs/03-architecture/runtime-bindings.md`
5. `docs/03-architecture/runtime-actions.md`
6. `docs/04-development/local-build-test-baseline.md`
7. `tests/README.md`

### Maintainer and automation

1. `AGENTS.md`
2. `.agents/README.md`
3. `docs/05-ai-project-os/README.md` or `README_CN.md`
4. Current Issue or PR

## 6. Naming rules

Root README files keep their conventional names:

```text
README.md
README_CN.md
```

Long-lived bilingual documents use:

```text
<topic>_CN.md
<topic>_EN.md
```

## 7. Historical material

Archive and historical documents are traceability material. They do not define product targets or implementation requirements.
