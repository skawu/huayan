# Huayan Agent Development Helper Skills Evaluation

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Source Issue: #541
> Last updated: 2026-05-25

This document defines how Huayan evaluates, admits, classifies, and governs Agent development helper Skills.

Agent development helper Skills are reusable procedures that help a worker plan, review, test, simplify, design, build tools, or produce review artifacts. They are not Huayan business Skills and must not become a substitute for GitHub Issue / PR workflow, worker profiles, AI Project OS rules, local validation, or Owner Gate.

## Scope

This policy covers helper Skills used by AI workers during project execution, including local Codex skills, repo-discoverable shared skills, marketplace skills, and external skill repositories.

This policy does not approve any external Skill for direct installation, enablement, or copying. Each external Skill still needs an explicit GitHub Issue, a PR, and the admission checks below.

## Current Fact Sources

| Fact | Current source |
|---|---|
| Task source | GitHub Issue / PR |
| Worker authority | `AGENTS.md`, worker profiles, and AI Project OS docs |
| Reusable Huayan task procedure | `.agents/skills/` |
| Skill governance index | `docs/05-ai-project-os/skills/README.md` |
| External candidate facts | Upstream repository metadata, license, source tree, and reviewed documentation |

Archive records, old chats, and third-party README claims are not current Huayan task facts.

## Admission Classes

| Class | Worker use | Owner Gate | Copy third-party content into repo | External tools / network / MCP | May modify Huayan code / docs / design assets |
|---|---|---|---|---|---|
| `approved` | Allowed for matching tasks after Issue intake. | Not required unless the specific task triggers Owner Gate. | No, unless separately approved. | Only if already allowed by the task and local environment. | Yes, only within the current Issue scope and PR. |
| `conditional` | Allowed only with the listed constraints. | Required when the Skill can alter architecture, workflows, external tools, credentials, MCP, or broad design direction. | No by default. | Conditional; must be declared in the Issue / PR and validated. | Conditional; only inside the current Issue scope. |
| `reference-only` | May be read for ideas or risk review. | Required before adoption or transformation into a Huayan Skill. | No. | No direct execution. | No direct modification authority. |
| `rejected` | Not allowed. | Owner may reopen later through a new Issue. | No. | No. | No. |

## Baseline Admission Checklist

Before a new helper Skill can move beyond `reference-only`, the PR must record:

| Check | Required evidence |
|---|---|
| License | SPDX license or explicit permission, plus compatibility with Huayan repository use. |
| Source | Upstream URL, commit or release version, and whether content was copied. |
| Supply chain | Runtime language, package manager, scripts, network calls, generated files, and install path. |
| Security | Whether it can execute shell commands, access credentials, call MCP servers, write outside the repo, or phone home. |
| Maintenance | Upstream activity, open issue level, versioning, and whether Huayan can maintain a fork or adapter. |
| Fit | Clear mapping to Huayan's model-driven industrial application platform, Qt 6 / QML / C++ workflows, docs governance, and GitHub Issue / PR workflow. |
| Boundaries | Explicit allowed use, forbidden use, validation commands, and Owner Gate triggers. |

If any evidence is missing, classify the Skill as `reference-only` or `conditional`, not `approved`.

## Candidate Skill Evaluation

| Skill | Primary use | Initial class | Owner Gate | Boundary |
|---|---|---|---|---|
| Planning with Files | File-aware planning, scoped context, and avoiding chat-history drift. | `approved` | No, unless the resulting task scope expands. | Must cite GitHub Issue / PR and current files; cannot replace task intake. |
| Superpowers | Broad productivity enhancements and generalized agent behaviors. | `reference-only` | Yes before adoption. | Too broad for default use; must be decomposed into narrower Huayan Skills before admission. |
| Code Review | PR review, scope compliance, regression risk, Qt/QML/C++ and docs review support. | `approved` | No for ordinary review; yes if review proposes scope or policy changes. | Review findings only; does not authorize direct merge, closure, or branch deletion. |
| Webapp Testing | Browser testing for docs sites, web prototypes, or local web UI surfaces. | `conditional` | Required if it changes test tooling, network behavior, or CI. | Not a Qt desktop validation substitute; must not claim Runtime / Designer coverage unless explicitly tested. |
| Code Simplifier | Reduce accidental complexity and over-engineering. | `conditional` | Required for shared architecture or broad refactors. | May suggest simplification; implementation still needs an Atomic Task and local validation. |
| UI UX Pro Max | UI/UX ideation and high-fidelity design critique. | `conditional` | Required for adoption, external install, or product design baseline changes. | Must adapt to industrial software, Qt/QML feasibility, editable assets, and Huayan visual baseline; no marketing-page bias. |
| MCP Builder | MCP service design and tool integration planning. | `conditional` | Always required before implementation or enablement. | No MCP service, credential, webhook, or tool permission change without a separate Atomic Task and Owner Gate. |
| Ralph Loop | Implement-verify-fix iteration and test-driven loops. | `conditional` | Required if it changes workflow, CI, or long-running automation. | Useful only when validation commands are explicit; must not loop beyond Issue scope. |
| PPTX | Review decks, project summaries, release or product presentations. | `conditional` | Required for external-facing, investor, customer, or release-gate materials. | Presentation content must cite current GitHub/docs facts and must not become a task source. |
| Skill Creator | Huayan-owned Skill creation, templates, and review flow. | `conditional` | Required for new repo-level shared Skills or changes to skill discovery paths. | Must create minimal, task-shaped Skills; not a business feature catalog. |

## `ui-ux-pro-max-skill` External Candidate Review

Candidate repository:

```text
https://github.com/nextlevelbuilder/ui-ux-pro-max-skill
```

Observed upstream facts on 2026-05-25:

| Area | Finding |
|---|---|
| Visibility | Public GitHub repository. |
| License | MIT License reported by GitHub license metadata and repository `LICENSE`. |
| Primary languages | GitHub language metadata reports Python, JavaScript, TypeScript, and HTML. |
| Structure | Repository includes `src/`, `cli/`, `.claude/`, `.claude-plugin/`, `docs/`, `preview/`, `screenshots/`, `skill.json`, and README material. |
| Install surface | README describes marketplace / CLI install flows and an npm-distributed CLI path. |
| External links | README and metadata include a project homepage, badge assets, package references, and donation / related-project links. |
| Huayan fit | Potentially useful for UI/UX ideation, design-system critique, and pre-implementation review, but it is web / multi-platform oriented and must be constrained for Qt 6 / QML and industrial operational UI. |

Initial decision: `reference-only`.

Rationale:

- MIT licensing appears compatible for learning, reference, and later adapter work, but this task does not copy third-party content.
- The repository includes executable and installable surfaces, so direct adoption needs a separate supply-chain and script audit.
- The Skill appears broad and strong in web / landing-page / multi-platform UI guidance; Huayan needs restrained industrial application UI, Qt/QML feasibility, editable design assets, and Runtime / Designer boundaries.
- It should not be installed, enabled, vendored, or copied until Owner Gate approves a separate adoption PR.

Possible future admission path:

1. Open a dedicated Atomic Task for `ui-ux-pro-max-skill` adoption review.
2. Pin an upstream commit or release.
3. Audit `src/`, `cli/`, install commands, package metadata, generated files, and network behavior.
4. Decide whether to build a Huayan-owned adapter Skill instead of copying the upstream Skill.
5. Validate against a narrow Huayan UI task, preferably a Qt/QML design-review task with screenshots or editable design assets.

## External Skill Reference: Anthropic Skills

`https://github.com/anthropics/skills` is an external reference source for Agent Skills organization patterns.

Key reference facts (no third-party content copied):

- Skills are organized as self-contained folders, each with a `SKILL.md` instruction file and metadata (YAML frontmatter).
- The repository contains `skills/`, `spec/`, and `template/` reference directories.
- Many example Skills carry an Apache-2.0 license.
- Document-processing Skills (docx, pdf, pptx, xlsx) are source-available reference material, not fully open source — they must not be treated as freely copyable content.
- All external Skills from this repository remain `reference-only` until separately reviewed through a dedicated Atomic Task with license, supply-chain, security, and maintainability checks.

## Huayan Skill-Shaping Principles

### Prefer small, task-shaped Skills over broad general Skills

Huayan Skills must be narrow, single-purpose, and directly executable within a defined Issue scope. A Skill that covers multiple independent concerns should be decomposed into smaller Skills, each with a clear input, execution flow, output, and forbidden-use boundary. Broad Skills such as "Superpowers" are classified `reference-only` until decomposed.

### Batch Task vs Atomic Task naming

- An **Atomic Task** has a single goal, a single boundary, a single PR (or explicitly no PR), and can be accepted or rejected independently.
- A **Batch Task** is a bounded collection of multiple explicit atomic items. It must list every item, its order, parallelism constraints, shared out-of-scope rules, and each item's completion criteria.
- If a task contains only one executable item, it must be named **Atomic Task**, not Batch Task.
- A Batch Task name must not be used as a reason for a worker to expand scope beyond the listed items.
- Every item in a Batch Task still follows the Huayan completion definition: PR merged-main + source branch deleted + result written back.

## Recommended First Uses

| Recommended status | Skills |
|---|---|
| Use now inside existing governance | Planning with Files, Code Review |
| Use conditionally when task scope allows | Webapp Testing, Code Simplifier, Ralph Loop, PPTX |
| Use only with Owner Gate before adoption | MCP Builder, Skill Creator, UI UX Pro Max |
| Reference only until decomposed or audited | Superpowers, external `ui-ux-pro-max-skill` |

## Owner Gate Triggers

Owner Gate is mandatory when a helper Skill would:

- install or enable an external Skill, plugin, CLI, package, MCP server, or browser extension;
- copy third-party Skill content, templates, datasets, screenshots, or code into the Huayan repository;
- change `.agents/skills/`, worker profiles, skill discovery paths, or AI Project OS execution semantics;
- introduce or modify MCP servers, credentials, webhooks, external network calls, or GitHub workflow permissions;
- change product direction, visual baseline, release gate, architecture, or public-facing material;
- execute outside the repository workspace or write to a user home directory as part of project policy;
- run persistent automation or iterative loops that could exceed the current Issue scope.

## Forbidden Uses

Workers must not:

- treat helper Skills as a task source;
- use helper Skills to bypass GitHub Issue / PR flow;
- install, enable, or copy external Skills during an ordinary docs or code task;
- let broad Skills expand an Atomic Task into a batch task;
- use UI/UX helper Skills to override Huayan product definition, industrial UI constraints, or Qt/QML feasibility;
- use PPT or reporting Skills to create new project facts not present in GitHub / docs;
- use MCP-related Skills to create services, secrets, or network permissions without Owner Gate.

## PR Evidence Requirements

Any PR that adds or changes a helper Skill admission decision must include:

- source Issue and candidate Skill list;
- admission class for each candidate;
- Owner Gate decision if needed;
- whether third-party content was copied;
- license and source URL for any external reference;
- supply-chain and script-risk summary;
- validation commands;
- explicit statement that business code and unrelated docs were not changed.

## Current Decision

This document establishes the evaluation and admission policy only.

No external Skill is installed, enabled, vendored, copied, or approved for direct use by this task. The only immediately usable result is the governance rule for future Issue-driven evaluations.

