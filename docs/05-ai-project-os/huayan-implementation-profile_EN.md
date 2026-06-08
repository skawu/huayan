# Huayan Implementation Profile

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: huayan-implementation-profile.md

This document defines Huayan's project-level adaptation of `ai-project-os-core.md`. The generic AI Project OS Core is not bound to any specific project; this document binds Huayan's fact sources, technology stack, tool chain, and validation rules.

---

## 1. Profile Positioning

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery. SCADA / HMI is only one form of runtime visualization, monitoring interaction, and engineering delivery within Huayan's industrial applications, and must not be used as the project's top-level definition.

The goals of this Profile are:

1. To ground the AI Project OS Core in Huayan's current repository.
2. To maintain the Huayan project's non-drift principles.
3. To clarify that GitHub, OpenSpec, OpenCode, Oh-My-OpenAgent, and other tools are only adapters in Huayan.
4. To make Huayan's governance experience migratable to other projects.

---

## 2. Huayan Current Adaptation Table

| Core Object | Huayan Current Implementation | Description |
|---|---|---|
| Constitution | `AGENTS.md`, `.agents/README.md`, `.agents/rules/` | AI unified entry and rule index |
| Work Item | GitHub Issue / Batch Task Package | Current highest-priority task fact source |
| Spec | OpenSpec / Markdown specification / Issue template fields | OpenSpec is a specification adapter, not the governance system itself |
| Plan | Issue write-back plan / Oh-My-OpenAgent Prometheus plan / `.omo/plans/` | Plans must be written back to GitHub or referenced by a GitHub pointer |
| Change | GitHub PR | Repository file changes must go through PR |
| Validation | Local build, CTest, smoke, text encoding check, CI classification | Local validation is preferred during the private repository phase |
| Review | PR Review, Worker self-review, Oh-My-OpenAgent review | Review is not Owner Gate |
| Gate | Owner Gate | Final decision gate for product, architecture, security, release, and acceptance |
| Record | GitHub Issue / PR comments, `docs/archive/audits`, `docs/archive/records` | Process records do not replace fact sources |

---

## 3. Huayan Technology Mainline

Huayan's technology mainline is not a single UI technology stack, nor is it a pure Qt / QML page engineering effort.

The project mainline should be understood through the following structure:

```text
Huayan Mainline = Qt/QML Engineering UI and Runtime Shell + Standard C++ Backend Business / Domain Runtime + CMake Engineering System
```

Where:

1. Qt 6 / QML handles the engineering UI, interactive presentation, Designer / Runtime shell, industrial visualization, and cross-platform desktop experience.
2. Standard C++ handles backend business, domain models, runtime core, data links, protocol adaptation, scheduling, industrial logic, and testable business services.
3. CMake handles cross-platform project organization, module boundaries, build rules, and continuous validation entry points.

Standard C++ backend business / domain runtime is a first-class mainline of Huayan, not a glue layer subordinate to Qt/QML. Going forward, a large amount of business logic should be preferentially built as testable, reusable, UI-decoupled standard C++ modules, and then orchestrated, displayed, and interacted with through the Runtime / Designer / QML layers.

---

## 4. Huayan Non-Drift Principles

AI executors must adhere to the following:

1. Huayan is a model-driven industrial application platform, not a pure SCADA / HMI page project.
2. Qt/QML engineering UI and runtime shell, standard C++ backend business / domain runtime, and CMake engineering system together form the current fixed technology mainline.
3. Runtime First: Runtime carries the final product value.
4. Designer is an engineering model editor, not the sole carrier of product value.
5. ProjectDocument is the engineering fact source.
6. Protocol access must go through the ProtocolAdapter / DataSourceNode / Runtime data link.
7. QML must not directly connect to protocols.
8. Web / React / Vue / Electron must not replace the Designer or Runtime mainline.
9. Standard C++ backend business must not be degraded to a UI glue layer or scripted temporary implementation.
10. When adding or refactoring backend business, priority should be given to following the layering and boundary rules of `standard-cpp-backend-architecture.md`.
11. GPL-only or Commercial-only risk dependencies must not be introduced.
12. Logs, tests, assertions, and error handling must not be deleted to conceal failures.

---

## 5. Huayan Standard Process

```text
GitHub Issue / Batch Task Package
  -> Atomic Task Gate
  -> Spec / OpenSpec change (based on task complexity)
  -> Execution Plan / Prometheus Plan
  -> Owner Gate check
  -> Branch
  -> Change
  -> Local Validation
  -> Pull Request
  -> Review
  -> merged-main
  -> Source Branch Cleanup
  -> Result written back
```

Huayan's definition of completion remains:

```text
Issue completed = PR merged-main + source branch deleted + result written back
```

If any condition is missing, it must not be marked as completed.

---

### Completion Definition — Ready-for-Merge Fallback Path

When the human PO is unavailable and no pre-authorization exists, the Agent may mark the PR as `ready-for-merge`.

Trigger conditions:
- PR has passed F1–F4 full verification.
- Verification evidence has been written back to GitHub.
- Waited 24h without human PO response.

This path **does not** apply to security fixes or PRs involving external dependencies.

---

### Owner Gate Timeout Bypass

When an Owner Gate has been pending for more than 4 hours with no Owner response, the Agent may proceed using the bypass-with-record mechanism.

Trigger conditions:
- Owner Gate has been pending ≥ 4h.
- The Agent has notified the Owner on GitHub at least once.
- A risk declaration has been recorded in a PR comment in the format specified in `openspec/specs/ai-project-os/spec.md §5.5`.

This mechanism **only** applies to Owner Gate, not to Security Gate, Architecture Gate, or Release Gate.

---

## 6. OpenSpec Boundaries in Huayan

OpenSpec is used to specify medium-to-large changes and is suitable for:

- New feature closure.
- Changes with clear architecture impact.
- Multi-module design.
- Tasks that require separation of Spec / Design / Tasks.

OpenSpec does not replace:

- GitHub Issues.
- Huayan Issue templates.
- AGENTS.md.
- Owner Gate.
- PR validation.

If content in the OpenSpec directory conflicts with the latest decision from the current GitHub Issue / PR, the latest GitHub decision and canonical documents shall prevail, and corrections shall be written back.

---

## 7. OpenCode and Oh-My-OpenAgent Boundaries in Huayan

OpenCode is one execution Runtime. Oh-My-OpenAgent is OpenCode's collaboration enhancement layer.

When Oh-My-OpenAgent is enabled, Huayan no longer requires the user to explicitly use OpenCode's native plan / build as the operation entry point, instead adopting the following abstractions:

| Core Abstraction | Oh-My-OpenAgent Current Adaptation |
|---|---|
| Planning Agent | Prometheus |
| Execution Agent | Atlas / Sisyphus / Controlled Hephaestus |
| Review Agent | Oracle / Specialized reviewer / PR review |
| Cost Gate | token-budget + Owner Gate |

Constraints:

1. Prometheus plans must not replace GitHub Issue / PR write-back.
2. Before `/start-work`, the task must have passed the Atomic Task Gate or governance authorization.
3. Ultrawork / Hephaestus must not be used by default for Runtime, model format, protocol link, release, or dependency changes.
4. Team Mode is not a default entry point for Huayan core code development; Owner Gate is required when used.
5. Plans and runtime state under `.omo/` are tool outputs, not canonical specification sources.

---

## 8. OpenGraph Is Not Currently Part of the Core Link

OpenGraph is not currently part of the Huayan AI Project OS core development link.

It does not participate in:

- Work Item.
- Spec.
- Plan.
- Execution.
- Review.
- Gate.
- Validation.

Only when there is a real need for the openhuayan.com website, release pages, documentation site, link previews, or brand communication, may it be evaluated separately as a Publishing / Branding Adapter.

Until then, OpenGraph must not be written into the core development workflow for the sake of tool combinations.

---

## 9. Huayan Context Budget Profile

Huayan continues to use the S / M / L / XL token-budget:

| Budget | Huayan Read Strategy |
|---|---|
| S | Context Pack + current Issue / PR + target files |
| M | Context Pack + relevant source code or documents + current Issue / PR |
| L | Context Pack + relevant specification documents + relevant source code + current Issue / PR |
| XL | Full specification + Issue history + relevant source code + Owner Gate |

The task entry point should not carry the full long text. Detailed specifications go into Spec, execution plans go into Plan, results and evidence go into PR / Record.

---

## 10. Migration to Other Projects

When migrating AI Project OS experience from Huayan, do not copy all of Huayan's technical rules. Instead, copy:

1. Core object model.
2. Gate philosophy.
3. Tool adapter boundaries.
4. Permission model.
5. Context budget.
6. Validation evidence chain.

Then rewrite for the new project:

- Project definition.
- Technology mainline.
- Fact source platform.
- Issue / Work Item template.
- CI / local validation method.
- Owner Gate trigger conditions.
- License, security, and release requirements.

Huayan's experience is reusable, but the Huayan Profile must not be applied as-is to other projects.
