# Huayan Software

> Huayan — a model-driven industrial application platform for industrial sites and engineering delivery.

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

English | [简体中文](README_CN.md)

---

## What is Huayan

Huayan is a **model-driven industrial application platform for industrial sites and engineering delivery**.

It provides foundational capabilities for building, running, validating, and delivering industrial applications through structured engineering models, a local Runtime, reusable components, data flow, event flow, and verifiable project assets.

Runtime visualization is one delivery form inside Huayan. The top-level product direction is model-driven industrial application construction and engineering delivery.

Huayan is open-source, local-first, and under active development. The current version is suitable as a foundational framework and experience release. It should not be used directly in unverified production environments.

---

## Start by role

| Audience | Start here | Purpose |
|---|---|---|
| Evaluator | [What is Huayan](#what-is-huayan), [Roadmap](#roadmap), [Documentation](#documentation) | Understand positioning, maturity, and release boundary |
| User | [Quickstart](#quickstart), [Examples](#examples), `docs/07-release/` | Build, run examples, and understand current limitations |
| Product / PO / Business owner | `docs/01-product/`, `docs/02-roadmap/` | Product baseline, business architecture, roadmap, release gate |
| Architect | `docs/03-architecture/` | Technical architecture, model, Runtime / Designer boundaries |
| Developer / Contributor | [Quickstart](#quickstart), [Local AI Tooling](#local-ai-tooling), `docs/04-development/`, `tests/README.md` | Build, test, dependency, local AI tooling, security, and CI guidance |
| Designer / UI/UX | `docs/06-design/` | Design system, UI/UX, visual assets |
| QA / Release Manager | `docs/07-release/`, `docs/02-roadmap/` | Release checklist, validation, known limitations |
| AI Worker / PO Agent | `AGENTS.md`, `docs/05-ai-project-os/` | Handoff, task execution, Batch, PO / worker coordination |
| Maintainer / Governance | `docs/00-project/` | Documentation governance, decision records, archive rules |

### AI Project OS

AI Project OS 是围绕 GitHub 事实源、Issue 任务池、PR 门禁、审计归档、本地验证、源分支清理和人工确认建立的轻量治理框架。AI Worker / PO Agent 必须先读 `AGENTS.md`，再按以下流程执行：

```text
读取 Issue / PR → Atomic Task Gate → 检查标签、范围、验收标准
→ 判断 Owner Gate → 回写执行计划 → 创建独立分支
→ 执行修改与本地验证 → 创建或更新 PR → 回写本地验证结果
→ Review / Owner Gate → merged-main → source branch deleted → completed
```

完整治理规范见 `docs/05-ai-project-os/`。

### Local AI Tooling

<<<<<<< HEAD
A developer should be able to clone Huayan, install local AI tooling, initialize CodeGraph locally, let the tool initialize itself from project rules, and then ask the AI to work on a GitHub Issue.
=======
A developer should be able to clone Huayan, install local AI tooling, let the tool initialize itself from project rules, and then ask the AI to work on a GitHub Issue.
>>>>>>> origin/docs/local-ai-tooling-onboarding

Start here:

- `docs/05-ai-project-os/local-ai-tooling-quickstart.md`
- `AGENTS.md`
- `docs/05-ai-project-os/README.md`

<<<<<<< HEAD
<<<<<<< HEAD
=======
>>>>>>> origin/tools/local-ai-tooling-check
Read-only local check:

```bash
python tools/ai-governance/check_local_ai_tooling.py
```

<<<<<<< HEAD
CodeGraph is the default local Code Intelligence / Impact Analysis adapter. After installing CodeGraph CLI, initialize the local index in repository root:

```bash
codegraph init -i
python tools/ai-governance/check_local_ai_tooling.py --strict-codegraph
```

=======
>>>>>>> origin/tools/local-ai-tooling-check
Use strict mode when onboarding requires at least one local AI CLI candidate to be available:

```bash
python tools/ai-governance/check_local_ai_tooling.py --strict-ai-cli
```

<<<<<<< HEAD
=======
>>>>>>> origin/docs/local-ai-tooling-onboarding
=======
>>>>>>> origin/tools/local-ai-tooling-check
Expected local flow:

```text
git clone
  -> README
<<<<<<< HEAD
<<<<<<< HEAD
  -> run local AI tooling check
  -> install local AI tool and CodeGraph when needed
  -> initialize local CodeGraph index
=======
  -> install local AI tool
>>>>>>> origin/docs/local-ai-tooling-onboarding
=======
  -> run local AI tooling check
  -> install local AI tool when needed
>>>>>>> origin/tools/local-ai-tooling-check
  -> start tool in repository root
  -> tool reads AGENTS.md and docs/05-ai-project-os/
  -> developer provides GitHub Issue number
  -> AI works through Issue / Branch / PR / Validation
```

<<<<<<< HEAD
Local AI tooling must not enable MCP, hooks, webhook, external Skill Pack, auto-fix loop, auto-merge, or auto-close by default. `.codegraph/` must stay local and untracked.
=======
Local AI tooling must not enable MCP, hooks, webhook, external Skill Pack, CodeGraph index, auto-fix loop, auto-merge, or auto-close by default.
>>>>>>> origin/docs/local-ai-tooling-onboarding

---

## Design principles

1. **Model-driven, not UI-first** — ProjectDocument / ProjectModel is the engineering fact source.
2. **Local-first** — Core engineering and Runtime verification should work without cloud dependency.
3. **Runtime First** — A feature is not considered valuable unless Runtime can load, verify, or deliver it.
4. **Data source isolation** — External data access is isolated behind services and adapters. QML does not directly access devices.
5. **DataFlow + EventFlow** — Data changes and actions are modeled as separate flows.
6. **Industrial component model** — Components are metadata-driven and reusable across projects.
7. **Verifiable delivery** — Product claims must map to release gates, examples, tests, or explicit follow-up items.

---

## Architecture

```text
Designer
  └─ creates / edits .hy project files
        ↓
ProjectDocument / ProjectModel
  ├─ tags
  ├─ pages / components
  ├─ bindingModels
  ├─ actionModels
  └─ planned extensions: dataSources / alarms / trends
        ↓
Runtime
  ├─ Project loader
  ├─ RuntimeDataBridge
  ├─ TagService
  ├─ BindingEngine       tag value → UI property
  ├─ ActionExecutor      UI event → action execution
  └─ Mock / Static data  V0.1 validation baseline
```

Long-term architecture is defined by:

- `docs/01-product/business-architecture.md`
- `docs/03-architecture/technical-architecture.md`
- `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`
- `docs/03-architecture/project-document-model.md`

---

## Quickstart

Pre-built binaries are not yet distributed. Build from source:

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Run Runtime with the minimal demo project:

```bash
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

Developer documentation is being migrated to `docs/04-development/`. Existing transitional build documents may still exist under `docs/developer/` during the docs clean-room migration.

---

## Examples

| Directory | Description |
|---|---|
| `examples/runtime-minimal/` | Minimal Runtime demo for the V0.1 validation baseline |
| `examples/v0.1/minimal-runtime-project/` | V0.1 fixed validation project used by smoke tests |
| `examples/projects/v1/` | V1 baseline project and broader feature examples |
| `examples/projects/industry/` | Industry scenario templates in planning stage |

---

## Current validation status

Local validation is the primary verification method. GitHub Actions quota is currently limited.

| Check | Status | Method |
|---|---|---|
| Runtime minimal release gate | Done, ready for demo / release review | `docs/02-roadmap/v0.1-runtime-release-gate.md` |
| Build | Passes in maintained local environments | Local |
| CTest | 9/9 passed in latest V0.1 local validation baseline | `ctest --test-dir build --output-on-failure` |
| Text encoding check | Passes in latest local validation baseline | `python tools/ai-governance/check_text_encoding.py` |
| CI | Limited quota | Critical PRs only |
| Pre-built binary distribution | Not yet | — |

---

## V0.1 quick verification

After building, run the unified V0.1 validation to quickly verify the release baseline:

```bash
python tools/validation/validate_v0_1.py --build-dir build
```

This validates:

- **PR diff hygiene** — `git diff origin/main...HEAD --check`.
- **Text encoding** — `python tools/ai-governance/check_text_encoding.py`.
- **Build + tests** — `cmake --build build --parallel` and `ctest --test-dir build --output-on-failure`.
- **Smoke coverage** — the Runtime smoke test loads `examples/v0.1/minimal-runtime-project/`.

### Related resources

| Resource | Description |
|---|---|
| `tools/validation/validate_v0_1.py` | Unified validation script (see #474) |
| `examples/v0.1/minimal-runtime-project/` | V0.1 fixed validation project (6 tags, 1 page — see #472) |
| `docs/07-release/v0.1-release-readiness-checklist.md` | Release readiness checklist (#490) |
| `docs/07-release/v0.1-manual-acceptance.md` | Designer/Runtime manual acceptance guide (#491) |

For full details, see [docs/07-release/](docs/07-release/).

---

## What is not in the current version

- Concrete external data adapter product baseline.
- Field commissioning or device-level stability validation.
- Complete event bus.
- Complete Designer binding/action editing UI.
- Complete industry template assets.
- Production-grade alarm/trend/history services.
- Cross-platform CI/CD matrix.

---

## Roadmap

- **V0.1.0.0**: Runtime minimal trusted loop.
- **V0.2.0.0**: Engineering model and delivery capability enhancement.
- **V0.3.0.0**: Industry templates and AI Engineering Assistant MVP.
- **V1.0.0.0**: Demonstrable and trial-ready engineering delivery loop.

Detailed release gate: `docs/02-roadmap/v0.1-runtime-release-gate.md`

---

## Documentation

The documentation center is here:

- English: `docs/README.md`
- Chinese: `docs/README_CN.md`

Current documentation governance and bilingual structure:

- `docs/00-project/documentation-information-architecture_EN.md`
- `docs/00-project/documentation-information-architecture_CN.md`
- `docs/00-project/documentation-governance-standard.md`
- `docs/00-project/documentation-target-tree.md`
- `docs/00-project/documentation-migration-plan.md`

Key documentation classes:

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
| Archive / Historical | `docs/archive/` |

---

## License

Huayan is released under the [Apache License 2.0](LICENSE).

Maintainer / AI workflow entry: `AGENTS.md`
