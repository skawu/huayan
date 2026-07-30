# Project & Governance

> Domain: Project & Governance
> Sources: `docs/zh-CN/00-文档治理/`, `AGENTS.md`, `README.md`

---

## 1. Project Goals

### 1.1 Purpose

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery. It provides foundational capabilities for building, running, validating, and delivering industrial applications through structured engineering models, a local Runtime, reusable components, data flow, event flow, and verifiable project assets.

### 1.2 Non-negotiable Principles

| Principle | Rule |
|---|---|
| Qt/QML Mainline | Qt 6.8.3, QML, CMake, C++. No Web, Electron, React, Vue, or browser shell. |
| Runtime First | Final product value is in Runtime. Designer is an engineering model editor. |
| Model Driven | All features must return to engineering models (DataFlow, EventFlow, ProtocolAdapter, etc.). No isolated UI logic. |
| Industrial Credibility | Must look, run, and express like a real industrial system. |
| No Dashboard-ization | No dark admin panels, control-stack pages, tech demo pages, or low-credibility simulation pages. |
| Coal Mining Priority | Current priority industry: fully mechanized mining, roadway tunneling, belt conveyor, pumping station, power distribution, video fusion, emergency communication. |
| GitHub as Source of Truth | latest main, open PRs, open Issues, CI status are authoritative. Chat history is not. |

### 1.3 Positioning Boundaries

- SCADA/HMI is one delivery form, not the top-level identity.
- Current version: V0.1.0.0 (pre-production development baseline).
- Core loop: ProjectDocument -> BindingModel -> BindingEngine -> RuntimeDataBridge -> StaticTagService -> UI Property.
- Not a dashboard project, not a monitoring panel project, not a web admin project.

### 1.4 Long-term Non-goals

- Browser Runtime / Electron Runtime / Cloud-first Runtime.
- Dashboard-style Runtime / generic admin system / all-in-one platform.
- Weakening Runtime, Scene Runtime, or Industrial Credibility.

---

## 2. Governance Structure

### 2.1 Purpose

Maintain stable documentation order, unique fact sources, auditable changes, and clear directory responsibilities across the project.

### 2.2 Document Hierarchy (Priority Order)

1. `main` branch current files.
2. Open Issue/PR confirmed rulings from Project Owner agent.
3. `canonical` documents.
4. `active` documents.
5. `draft` documents.
6. `scoped-reference` documents.
7. `archived` / `superseded` documents.

### 2.3 Document Statuses

| Status | Meaning | Usable as Fact Source |
|---|---|---|
| `canonical` | Current bound fact source | Yes |
| `canonical-draft` | Draft becoming fact source | Conditional |
| `active` | Currently valid working document | Conditional |
| `draft` | Draft | No |
| `scoped-reference` | Specific feature/design reference | No |
| `historical-reference` | Historical reference | No |
| `superseded` | Replaced | No |
| `archived` | Archived | No |
| `delete-candidate` | Deletion candidate | No |

Each long-lived document must have a status header block:

```markdown
> Status: <status>
> Language: CN / EN
> Maintainer: <role>
> Last updated: YYYY-MM-DD
> Pair: <paired document path>
> Issue: #<number>
```

### 2.4 Directory Boundaries

New central documents may only enter the thirteen governed categories under `docs/zh-CN/`. Controlled translations may enter `docs/en-US/`, `docs/de-DE/`, and `docs/ru-RU/` under the multilingual governance rules. Retired documentation is available only through Git and Issue/PR history; no archive directory is a current fact source or write target. AI execution rules belong to `AGENTS.md` and `.agents/`, while component-local facts remain code-adjacent.

Long-lived engineering content is classified by responsibility, not by the retired development root:

| Responsibility | Governed category |
|---|---|
| Development, build, contribution and developer workflows | `docs/zh-CN/07-开发指南/` |
| Security, dependency and compliance baselines | `docs/zh-CN/08-安全合规/` |
| Test strategy, verification evidence and acceptance | `docs/zh-CN/10-测试验收/` |

### 2.5 Decision Records

Cross-version architecture decisions are recorded in `docs/zh-CN/04-系统架构/ADR/`. Product, governance, release, and task-specific rulings remain in their approved canonical documents and owning GitHub Issues/PRs. Task execution details belong in Issues, PRs, audit reports, and execution records.

### 2.6 Documentation PR Requirements

Each documentation PR must state:

1. Related Issue.
2. File list.
3. Change type (add/update/migrate/archive/delete/translate/rename).
4. Fact source impact.
5. Worker handoff impact.
6. Broken link check result.
7. Language consistency check result.
8. CN/EN pair impact.
9. Out-of-scope items.
10. Source branch cleanup plan.

### 2.7 Atomic Task Requirements

- Directory migration tasks: separate Issue, separate PR.
- Deletion tasks: separate Issue, separate PR with per-item deletion reasons.
- Translation completion tasks: separate Issue or same-class small batch PR.
- No mixing of directory refactoring and business code changes in one PR.
- No worker self-authorized scope expansion.

---

## 3. AI Working Policies

### 3.1 Purpose

Define how AI agents interact with the project: self-initialization, task execution flow, completion criteria, and tool governance.

### 3.2 Agent Entry Sequence

All AI agents must read in this order:

1. `AGENTS.md` (sole root entry).
2. `.agents/README.md` (AI asset directory index).
3. `.agents/rules/` (domain-specific rules).
4. `docs/README.md` (documentation center entry).
5. `docs/05-ai-project-os/` (AI Project OS directory).
6. `ai-project-os-core.md` (tool-agnostic governance core).
7. `huayan-implementation-profile.md` (Huayan project profile).
8. `standard-cpp-backend-architecture.md` (C++ backend layering).
9. `tool-adapter-policy.md` (tool adapter governance).
10. `tool-adapter-registry.md` (tool adapter registry).
11. `tool-adapter-operation-playbook.md` (tool adapter execution manual).
12. `agent-handoff-index.md` (AI handoff index).
13. Current GitHub Issue or PR.

High-spec tasks (L/XL Token Budget) must also read:
- `ai-development-standard.md`
- `batch-pipeline-self-review-protocol.md`
- `atomic-task-local-validation-branch-cleanup.md`

### 3.3 Task Execution Flow

```
Read Issue/PR -> Atomic Task Gate -> Check labels, scope, acceptance criteria
-> Owner Gate check -> Write execution plan -> Create independent branch
-> Execute changes + local validation -> Create/update PR -> Write back local validation results
-> Review/Owner Gate -> merged-main -> source branch deleted -> completed
```

### 3.4 Completion Definition

```
Issue completed = PR merged-main + source branch deleted + result written back
```

Missing source branch deletion means the task must NOT be marked completed.

### 3.5 Agent Governance Rules

- `AGENTS.md` is the sole root entry. No second entry files (`.ai-project` etc.).
- `.agents/` is the sole AI asset directory. Tool-specific directories (`.opencode/`, `.claude/`) are compatibility layers only.
- `tool-adapter-policy.md` defines boundaries for OpenSpec, OpenCode, MCP, hooks, external Skills/Plugins/Webhooks.
- Tools are adapters, not institutions. Tool output must not automatically become canonical.
- Chat carries GitHub pointers only, not task bodies.
- Complete tasks, plans, validation logs, review evidence, and results belong in GitHub.
- Only Atomic Tasks can be directly picked up for development. Epics/Parent Tasks/needs-splitting cannot.
- Local AI tools must NOT enable MCP, hooks, webhook, external Skill Pack, CodeGraph indexing, auto-fix loop, auto-merge, or auto-close by default.

### 3.6 Security Boundaries

- No committing API keys, tokens, certificates, passwords, production config, or customer data.
- MCP servers, credentials, webhooks, and network permissions require Owner Gate approval.
- External Skills/Plugins require Owner Gate before use or evaluation.
- Workers must not add external tools to project default config.

### 3.7 PR and Review Rules

- Every PR must reference its Issue.
- PRs must not auto-merge. Merging requires PO agent or Owner ruling.
- Delete source branch immediately after merge. If unable, create a branch-cleanup Atomic Task.

### 3.8 Language Rules

- Primary: Chinese. Exceptions for paths, filenames, commands, API names, license IDs, protocol names, code blocks.
- Short confirmations, technical terms, and command examples may use English.
- Issues, PRs, Reviews, Worker results, PO reviews, and new PO agent handoffs must use Chinese.

---

## 4. Repository Conventions

### 4.1 Purpose

Standardize build, test, validation, and code quality practices.

### 4.2 Build and Test

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
cd build && ctest --output-on-failure
python tools/ai-governance/check_text_encoding.py
```

### 4.3 Qt / QML / CMake / C++ Rules

1. After modifying `.qml` files, verify `resources.qrc` includes the new file.
2. After adding new `.qml` components, confirm registration in `resources.qrc` or `qmldir`.
3. After modifying startup chain, verify: QML import paths, `rootObjects()`, fallback error page, startup logs.
4. Every `CMakeLists.txt` change must document the target/source/resource changed and the reason.
5. Standard C++ backend/domain runtime is a first-class mainline, not QML glue or scripted temp implementation.
6. When modifying backend domain models, Runtime core, protocol adapters, data sources, or `ProjectDocument` deep models, must read `standard-cpp-backend-architecture.md`.
7. No GPL-only or Commercial-only dependencies.
8. Do not delete logs, tests, assertions, or error handling to mask build or test failures.

### 4.4 Design Principles

1. Model-driven, not UI-first: ProjectDocument/ProjectModel is the engineering fact source.
2. Local-first: Core engineering and Runtime verification works without cloud dependency.
3. Runtime First: A feature is not valuable unless Runtime can load, verify, or deliver it.
4. Data source isolation: External data access isolated behind services and adapters; QML does not directly access devices.
5. DataFlow + EventFlow: Data changes and actions are modeled as separate flows.
6. Industrial component model: Components are metadata-driven and reusable across projects.
7. Verifiable delivery: Product claims must map to release gates, examples, tests, or explicit follow-up items.

### 4.5 Tech Stack

| Layer | Technology |
|---|---|
| UI / QML | Qt 6.8.3+, QML, Qt Quick |
| Backend / Logic | C++20, Qt 6 Core |
| Build System | CMake 3.27+ |
| Protocol / Data | MQTT, ProtocolAdapter chain |
| Model | ProjectDocument (.hy), DataFlow, EventFlow |

---

## 5. Open Source Strategy

### 5.1 Purpose

Define Huayan's open source identity, licensing, and community boundaries.

### 5.2 License

Huayan is released under the [Apache License 2.0](LICENSE).

### 5.3 Current Status

- Open source, local-first, under active development.
- Current version suitable as foundational framework and experience release.
- NOT suitable for direct use in unverified production environments.
- Pre-built binaries are not yet distributed. Build from source.
- GitHub Actions quota is currently limited; local validation is the primary verification method.

### 5.4 Community Boundaries

- Local AI tooling checking script available: `python tools/ai-governance/check_local_ai_tooling.py`.
- CodeGraph is the default local Code Intelligence adapter (optional, local only).
- `.codegraph/` must stay local and untracked.

### 5.5 Roadmap Stages

| Version | Focus |
|---|---|
| V0.1.0.0 | Runtime minimum trusted loop |
| V0.1.1.0 | Dev infrastructure |
| V0.1.2.0 | Governance supplement |
| V0.2.0.0 | Engineering Core — IEC 61499 function block framework |
| V0.2.1.0 | Base block library |
| V0.2.2.0 | Model validator |
| V0.3.0.0 | Designer Tools — model editor |
| V0.3.1.0 | Canvas and component library |
| V0.3.2.0 | Project management |
| V0.4.0.0 | Microservices — real-time data service |
| V0.4.1.0 | MQTT bus and protocol gateways |
| V0.4.2.0 | Project management service |
| V0.4.3.0 | Designer online mode |
| V0.5.0.0 | Runtime Industrial — industrial deployment |
| V0.5.1.0 | Industrial display |
| V0.5.2.0 | Device control |
| V0.5.3.0 | Historical data and diagnostics |
| V0.6.0.0 | Security — user service and RBAC |
| V0.6.1.0 | i18n and audit |
| V0.7.0.0 | AI and Ecosystem — AI service |
| V0.7.1.0 | Model marketplace |
| V0.7.2.0 | External system integration |
| V0.8.0.0 | Platform Readiness — observability |
| V0.8.1.0 | Full testing and documentation |
| V0.8.2.0 | Release preparation |
| V1.0.0.0 | Production Release — K8S deployment and production readiness |
| V1.0.1.0 | Security audit and SDK |
| V1.0.2.0 | Integration acceptance |

### 5.6 V0.1 Quick Verification

```bash
python tools/validation/validate_v0_1.py --build-dir build
```

Validates: PR diff hygiene, text encoding, build + tests, smoke coverage.
