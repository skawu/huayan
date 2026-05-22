# Huayan Product Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/01-product/README_CN.md
> Issue: #451

This directory is the current entry for Huayan product positioning, product baseline, and business-architecture documents.

## Who This Directory Serves

- Product Owner, product managers, and business owners who need product boundaries and value definition.
- Evaluators who need the current product baseline before reading detailed architecture or release material.
- AI workers and contributors who need the product intent behind implementation tasks.

## Directory Responsibility

- Capture current product definition and product re-baseline documents.
- Explain business architecture and product-facing scope boundaries.
- Provide the current product entry instead of using legacy product directories as fact sources.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `product-definition.md` | Current product definition and top-level positioning. |
| `business-architecture.md` | Business architecture and platform role boundaries. |
| `product-rebaseline.md` | Product re-baseline and updated product-language alignment. |

## What Should Not Go Here

- Release evidence, release checklists, or final validation reports that belong in `../07-release/`.
- Technical architecture or protocol boundaries that belong in `../03-architecture/`.
- Historical product strategy drafts that should eventually move to `../archive/product/`.

## Migration Relation

- `docs/01-product/` is the target directory for current product and business documents.
- Legacy product entries under `docs/product/` and archived product material remain migration debt and are not current entry points.
- This task does not move or rename old product documents; it only makes the target directory entry explicit.

## Archive Reminder

- Archive materials can support traceability but must not override current product facts in this directory.
- When a product document is no longer canonical, move it to `../archive/product/` in a later atomic task.
