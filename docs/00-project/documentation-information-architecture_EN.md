# Huayan Documentation Information Architecture and Bilingual Standard

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Issue: #443, #387
> Pair: docs/00-project/documentation-information-architecture_CN.md

## 1. Purpose

This document defines the classification, target audience, entry points, directory boundaries, content organization, and bilingual maintenance rules for Huayan documentation.

It answers the following questions before any large-scale migration continues:

- What document classes exist?
- Who is each class for?
- Where are the entry points?
- Can users jump from the root README to the right content quickly?
- Are directory boundaries clear and decoupled?
- Is each document class organized systematically and coherently?
- Do long-term documents have paired CN / EN versions and clear names?

## 2. Documentation audiences

Huayan documentation must provide user-role entry points, not only internal directory listings.

| Audience | Primary need | Preferred entry |
|---|---|---|
| Evaluator | Understand what Huayan is, what it can do, and current maturity | Root `README.md` / `README_CN.md` |
| User | Install, run examples, understand limitations | Root README, `docs/07-release/`, `examples/` |
| Product / PO / Business owner | Product positioning, business architecture, version boundaries | `docs/01-product/`, `docs/02-roadmap/` |
| Architect | Technical architecture, model, Runtime / Designer boundaries | `docs/03-architecture/` |
| Developer / Contributor | Build, test, dependency, security, contribution workflow | `docs/04-development/` |
| Designer / UI/UX | Design system, interaction, visual assets | `docs/06-design/` |
| QA / Release Manager | Release gates, validation, known limitations | `docs/07-release/`, `docs/02-roadmap/` |
| AI Worker / PO Agent | Handoff, execution, Batch, coordination rules | `AGENTS.md`, `docs/05-ai-project-os/` |
| Maintainer / Governance | Documentation governance, decisions, archive rules | `docs/00-project/` |

## 3. Document classes

| Class | Directory | Audience | Boundary |
|---|---|---|---|
| Project / Governance | `docs/00-project/` | Maintainer, PO, AI Agent | Project facts, documentation governance, decisions, current state |
| Product / Business | `docs/01-product/` | PO, evaluator, business owner | Product positioning, business architecture, product boundaries, PRD |
| Roadmap / Planning | `docs/02-roadmap/` | PO, Release Manager, evaluator | Roadmap, milestone, release gate |
| Architecture / Model | `docs/03-architecture/` | Architect, developer, AI Agent | Technical architecture, ProjectDocument, Runtime, Designer, protocol / data / event model |
| Development / Engineering | `docs/04-development/` | Developer, maintainer | Build, test, dependency, security, CI, contribution rules |
| AI Project OS | `docs/05-ai-project-os/` | AI Worker, PO Agent, maintainer | AI handoff, worker coordination, Batch, PO agent rules |
| Design / UX / Assets | `docs/06-design/` | UI/UX, product, frontend developer | Design system, UI/UX, visual assets, high-fidelity handoff |
| Release / QA | `docs/07-release/` | QA, Release Manager, user | Release notes, release checklist, validation reports, known limitations |
| Archive / Historical | `docs/archive/` | Maintainer, audit traceability | Historical materials, superseded documents, process records; read-only traceability |

## 4. Root entry rules

Root `README.md` is the GitHub default rendered entry and remains the English entry. It is exempt from the `_EN` suffix.

Root Chinese entry is fixed as:

```text
README_CN.md
```

The root README must provide two kinds of navigation:

1. audience-based navigation;
2. document-class navigation.

The root README should help users reach the right content within one or two clicks, instead of only listing internal files.

## 5. docs entry rules

`docs/README.md` is the GitHub default rendered entry under `docs/` and should use English. It is exempt from the `_EN` suffix.

`docs/README_CN.md` is the Chinese documentation center entry.

Both entries must share the same structure and include at least:

- document-class entry points;
- audience entry points;
- current canonical document entry points;
- migration-period old directory warning;
- archive-is-not-current-fact-source notice.

## 6. Long-term document naming rules

Except for README exceptions, long-term documents must use CN / EN suffixes:

```text
<topic>_CN.md
<topic>_EN.md
```

Examples:

```text
documentation-governance-standard_CN.md
documentation-governance-standard_EN.md
technical-architecture_CN.md
technical-architecture_EN.md
```

Existing unsuffixed documents are migration debt. They must not be expanded further and should be renamed or paired through future Atomic Tasks.

## 7. Document header rules

Long-term documents must include:

```markdown
> Status: canonical / active / draft / archived / superseded
> Language: CN / EN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: <paired CN/EN document path>
```

README exceptions must still declare their language and paired entry. Root `README.md` should pair with `README_CN.md`.

## 8. Content organization rules

Each document class should follow a hierarchy from entry to detail:

```text
README / category entry
  → overview / baseline
  → detailed specs
  → checklists / templates
  → archive references
```

Prohibited:

- mixing product, architecture, development, and AI coordination rules in one directory;
- keeping old roadmap, release, or handoff documents as current entries;
- allowing archive documents to override canonical documents;
- using one directory for both current facts and historical materials.

## 9. Coupling rules

For cross-class content, choose the directory by primary audience and primary decision type:

- product decisions go to `01-product/`;
- release planning goes to `02-roadmap/`;
- technical structure goes to `03-architecture/`;
- build / test / security goes to `04-development/`;
- AI execution workflow goes to `05-ai-project-os/`;
- UI/UX and visual assets go to `06-design/`;
- release evidence goes to `07-release/`;
- historical process materials go to `archive/`.

Cross-directory references are allowed. Cross-directory content mixing is not.

## 10. Refactoring execution order

1. Solidify this rule set.
2. Update root README / docs README audience entry points.
3. Audit existing document classes and CN/EN gaps.
4. Migrate and rename class by class.
5. Fill CN/EN pairs class by class.
6. Remove old directories.
7. Add regression checks.

## 11. Completion criteria

docs refactoring is complete only when:

- root README supports fast role-based navigation;
- docs README supports both audience and document-class navigation;
- each directory has a single responsibility;
- each document class has entry, baseline, detail, and archive boundaries;
- long-term documents have CN/EN pairs or explicit missing-pair inventory;
- CN documents use `_CN`, EN documents use `_EN`;
- README.md exceptions only serve GitHub default English entries;
- old directories are migrated, archived, or deleted;
- archive documents cannot be mistaken as current fact sources.
