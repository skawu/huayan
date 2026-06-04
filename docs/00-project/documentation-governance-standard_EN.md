# Huayan Documentation Governance Standard

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: docs/00-project/documentation-governance-standard.md

## 1. Goal

This document defines the hard governance standards for the Huayan documentation system.

The purpose of this standard is not to keep adding notes to old documents, but to establish a maintainable documentation order:

- Single source of truth for current facts.
- Stable document directory structure.
- Historical documents do not mislead contributors and workers.
- Documents organized by both audience and document class.
- Chinese and English maintained as pairs with clear naming boundaries.
- Document changes are auditable, revertable, and verifiable.
- New documents must be classified and must not create directory clutter.

Document information architecture and bilingual naming rules are governed by `docs/00-project/documentation-information-architecture_CN.md` / `docs/00-project/documentation-information-architecture_EN.md`.

## 2. Top-Level Positioning Principle

Huayan's top-level positioning is:

> A model-driven industrial application platform for industrial sites and engineering delivery.

No document may redefine Huayan as an ordinary SCADA tool, HMI configuration tool, pure Qt desktop application, standalone Runtime, or AI control system.

If any existing document contains such descriptions, it must be archived, removed, merged, or deleted, and must not remain under the current fact source path to continue misleading.

## 3. Document Fact Source Hierarchy

Ordered by priority:

1. Current file on the `main` branch.
2. Latest rulings confirmed by the Project Owner Proxy in open Issues / PRs.
3. Canonical documents.
4. Active documents.
5. Draft documents.
6. Scoped-reference documents.
7. Archived / superseded documents.

Conflict rules:

- Archived / superseded documents can never override canonical documents.
- Scoped-reference documents can only be used for specific features or design reference; they cannot override product positioning and technical architecture.
- Draft documents must not serve as the final ruling basis for releases, architecture, or roadmaps.
- Workers must not pick up tasks directly from historical documents.

## 4. Document Status

Every long-term document must have a status header at the top.

Allowed statuses:

| Status | Meaning | Usable as fact source |
|---|---|---|
| canonical | Current bound fact source | Yes |
| canonical-draft | Draft becoming a fact source | Conditional |
| active | Currently valid working document | Conditional |
| draft | Draft | No |
| scoped-reference | Specific feature or design reference | No |
| historical-reference | Historical reference | No |
| superseded | Replaced by another document | No |
| archived | Archived | No |
| delete-candidate | Candidate for deletion | No |

Long-term document status header format:

```markdown
> Status: canonical / active / draft / archived / superseded
> Language: CN / EN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: <paired CN/EN document path>
> Issue: #<number> (if applicable)
```

## 5. Language and Naming Rules

### 5.1 Root README Exception

The root `README.md` is the GitHub default rendering entry. It is fixed as the English version and is exempt from the `_EN` suffix.

The root Chinese entry is fixed as:

```text
README_CN.md
```

The root directory does not use `README_EN.md` to avoid breaking the GitHub default reading path.

### 5.2 docs README Exception

`docs/README.md` is the default rendering entry under `docs/` in GitHub. It uses English by default and is exempt from the `_EN` suffix.

`docs/README_CN.md` is the Chinese documentation center entry.

### 5.3 Regular Long-Term Documents

Except for the README exceptions, long-term documents must use CN / EN suffixes to distinguish language:

```text
<topic>_CN.md
<topic>_EN.md
```

Existing unsuffixed documents from the migration period are migration debt and must not be expanded further. They should be gradually renamed or paired through Atomic Tasks.

### 5.4 Content Language Boundaries

- Chinese document body uses Chinese.
- English document body uses English.
- Class names, file names, directory names, commands, protocol names, API names, and English abbreviations may remain in English.
- A Chinese document must not contain large blocks of English prose.
- An English document must not contain large blocks of Chinese explanation.

## 6. Directory Rules

New documents may only enter the following target directories:

```text
docs/00-project/
docs/01-product/
docs/02-roadmap/
docs/03-architecture/
docs/04-development/
docs/05-ai-project-os/
docs/06-design/
docs/07-release/
docs/archive/
```

The following unnumbered directories must not be created:

```text
docs/product/
docs/design/
docs/release/
docs/developer/
docs/architecture/
docs/project-brain/
docs/ai-governance/
docs/epics/
docs/records/
docs/roles/
docs/user/
docs/07-audits/
docs/08-records/
docs/09-archive/
docs/02-architecture/
docs/03-design/
docs/06-epics/
```

These directories may temporarily exist during the migration period, but only migration, archiving, or deletion operations are allowed. No new long-term content may be added.

## 7. Document Type Boundaries

| Type | Target directory | Primary users | Description |
|---|---|---|---|
| Project definition, documentation governance, current state | `00-project/` | Maintainer, PO, AI Agent | Project-level fact sources and governance rules |
| Product positioning, business architecture, product baseline | `01-product/` | PO, evaluator, business owner | Product and business fact sources |
| Roadmap, release gate, milestone | `02-roadmap/` | PO, Release Manager | Current roadmap and milestones |
| Technical architecture, Runtime, Designer, models | `03-architecture/` | Architect, developer | Technical fact sources |
| Development, security, dependencies, testing, CI | `04-development/` | Developer, maintainer | Engineering development rules |
| AI collaboration, worker standards, Batch | `05-ai-project-os/` | AI Worker, PO Agent | AI Project OS |
| UI/UX, design system, visual assets | `06-design/` | Designer, product, frontend developer | Design fact sources and reference |
| Release notes, release checklist | `07-release/` | QA, Release Manager, user | Release records and gates |
| Historical materials | `archive/` | Maintainer, audit traceability | Read-only traceability, not fact source |

## 8. Audience Entry Rules

The root README and docs README must both provide:

1. Navigation by audience.
2. Navigation by document class.

Audiences must include at least:

- Evaluator
- User
- Product / PO / Business owner
- Architect
- Developer / Contributor
- Designer / UI/UX
- QA / Release Manager
- AI Worker / PO Agent
- Maintainer / Governance

## 9. Deletion, Archival, and Merge Standards

### Must Archive

- Completed temporary handoff documents.
- Historical audit records.
- Documents that have been replaced by a new canonical version but still have traceability value.
- Old release records.
- Old roadmap records.

### Must Flag as Delete-Candidate

- Purely temporary drafts whose content has entered Issue / PR / canonical.
- Duplicate documents.
- Documents with no references, no factual value, and no historical value.
- Documents that are clearly wrong and not worth archiving.
- Old queue documents that would mislead workers into picking up historical tasks directly.

### Must Merge

- Multiple documents expressing the same fact source.
- Valid principles scattered across old directories.
- Specification documents that are still valid but in the wrong directory.

### Must Not Delete Directly

- License, security, dependency, SBOM, release audit, important architecture decision records.
- Documents already referenced in README / AGENTS / Issues.
- Documents whose deletion would break links.

## 10. Document PR Requirements

Every document PR must state:

1. Related Issue.
2. File list.
3. Change type: add / update / migrate / archive / delete / translate / rename.
4. Fact source impact.
5. Worker handoff impact.
6. Broken link check result.
7. Language consistency check result.
8. CN / EN pair impact.
9. Out-of-scope items.
10. Source branch cleanup plan.

## 11. Atomic Task Requirements

- Directory migration tasks must be a separate Issue and separate PR.
- Deletion tasks must be a separate Issue and separate PR, with each deletion reason listed.
- Translation gap-filling tasks must be a separate Issue or a small-batch PR of similar documents.
- One PR must not migrate multiple unrelated directories at the same time.
- Document directory restructuring and business code changes must not be mixed.
- Workers must not expand the deletion scope on their own.

## 12. Regression Prevention Requirements

The following should be established through scripts or checks:

- Docs directory whitelist check.
- Broken link check.
- Document status header check.
- CN / EN pair check.
- Chinese-English mixed content spot check.
- No new unnumbered long-term directories.
- No worker task creation from archive documents.

## 13. Current Execution Ruling

#387 is the clean-room rebuild task. The previous #372 header-based governance can only serve as a historical transition and is no longer the final documentation governance scheme.

#443 is the information architecture and bilingual rule re-baseline for #387. All subsequent docs cleanup must use this document, `documentation-information-architecture_CN.md`, and `documentation-target-tree.md` as the governing standards (the documentation migration plan document has been removed).
