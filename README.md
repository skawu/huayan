# Huayan Software

> Huayan — a model-driven industrial application platform for industrial sites and engineering delivery.

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

English | [简体中文](README_CN.md)

---

## Contents

- [What is Huayan](#what-is-huayan)
- [Why Huayan](#why-huayan)
- [Design Principles](#design-principles)
- [Architecture](#architecture)
- [ProjectDocument Model](#projectdocument-model)
- [Quickstart](#quickstart)
- [Examples](#examples)
- [Current Validation Status](#current-validation-status)
- [What Is Not in the Current Version](#what-is-not-in-the-current-version)
- [Roadmap](#roadmap)
- [Documentation](#documentation)
- [License](#license)

---

## What is Huayan

Huayan is a **model-driven industrial application platform for industrial sites and engineering delivery**.

It provides the foundational capabilities for building, running, validating, and delivering industrial applications through a structured engineering model, a local Runtime, reusable components, data flow, event flow, and verifiable project assets.

Runtime visualization is one delivery form inside Huayan. The top-level product direction is model-driven industrial application construction and engineering delivery.

### Current Status

Huayan is open-source, local-first, and under active development. The current version is suitable as a foundational framework and experience release. It should not be used directly in unverified production environments.

---

## Why Huayan

- **Model-driven** — The engineering model is the single source of truth. UI, data flow, event flow, and delivery assets must be derived from or validated against the model.
- **Local-first** — Designer and Runtime run locally and do not require cloud services.
- **Runtime First** — Runtime is the carrier of delivery value. Designer is a model editor, and Runtime proves whether a project can run.
- **DataFlow + EventFlow** — Runtime separates data updates from user or system events.
- **Controlled data adaptation** — External data enters Runtime through controlled service boundaries. QML never connects directly to devices or external systems.
- **Delivery-oriented** — Validation, diagnostics, examples, and documents are treated as part of the product, not as afterthoughts.
- **Open-source** — Huayan is released under Apache License 2.0.

---

## Design Principles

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

> 注：上图为 V0.1 本地最小闭环架构示意。长期目标架构以 `docs/01-product/business-architecture.md`、`docs/03-architecture/technical-architecture.md` 和 `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` 三份 canonical 架构文档为准。

### Data Flow

```text
Mock / Static data or controlled data adapter
    → RuntimeDataBridge
    → TagService
    → BindingEngine
    → UI Property
```

### Event Flow

```text
UI Event
    → ActionModel
    → ActionExecutor
    → writeTag / switchPage / structured log
```

Concrete external data adapters may exist as technical exploration or follow-up inputs. They are not automatically part of the V0.1 product baseline unless explicitly listed in the release gate and approved by the Project Owner.

---

## ProjectDocument Model

Huayan projects use `.hy` files in JSON format. ProjectDocument / ProjectModel is the fact source for tags, pages, bindings, and actions.

Minimal example (current V0.1 schema):

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Runtime Minimal Demo",
  "entryPageId": "page-main",
  "designResolution": { "width": 1280, "height": 720 },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 23.5 },
    { "name": "motor_status", "dataType": "string", "value": "stopped" }
  ],
  "pages": [
    {
      "id": "page-main",
      "title": "Main",
      "items": [
        {
          "id": "card-temp",
          "type": "IndustrialMetricCard",
          "properties": { "title": "Temperature", "value": "23.5" },
          "bindingModels": [
            {
              "id": "bind-temp",
              "sourceType": "tag",
              "sourceRef": "temperature",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ]
        }
      ]
    }
  ]
}
```

Full spec: `docs/03-architecture/project-document-model.md`

---

## Quickstart

### For Evaluators

Pre-built binaries are not yet distributed. Build from source using the developer path below.

### For Developers

**Prerequisites:**

- CMake 3.22+
- Qt 6.8.3 on Linux or Qt 6.8+ on Windows
- C/C++ compiler: gcc, Clang, or MSVC
- Git submodules initialized when needed

**Build:**

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

**Run tests:**

```bash
ctest --test-dir build --output-on-failure
```

**Run Runtime with the minimal demo project:**

```bash
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

Detailed build guide: `docs/04-development/cmake-build-and-install.md`

---

## Examples

| Directory | Description |
|-----------|-------------|
| `examples/runtime-minimal/` | Minimal Runtime demo for the V0.1 validation baseline |
| `examples/projects/v1/` | V1 baseline project and broader feature examples |
| `examples/projects/industry/` | Industry scenario templates in planning stage |

Planned industry scenarios include coal mine, power grid, energy management, oil and gas, security surveillance, factory production line, steel, chemical, water, and transportation.

---

## Current Validation Status

**Local validation is the primary verification method.** GitHub Actions quota is currently limited.

| Check | Status | Method |
|-------|--------|--------|
| Runtime minimal release gate | ✅ Done, ready for demo / release review | `docs/02-roadmap/v0.1-runtime-release-gate.md` |
| Build | ✅ Passes in maintained local environments | Local |
| CTest | ✅ 7/7 test executables passed in latest local validation baseline | `ctest --output-on-failure` |
| Text encoding check | ✅ Passes in latest local validation baseline | `check_text_encoding.py` |
| CI | ⚠️ Limited quota | Critical PRs only |
| Pre-built binary distribution | ❌ Not yet | — |

Current CTest executables:

- **test_bindingengine** — binding registration, refresh, diagnostics, fallback
- **test_statictagservice** — tag CRUD, type validation, quality
- **test_runtimedatabridge** — tag read/write, snapshot, quality sync
- **test_datasourcenode** — serialization, error handling
- **test_tagquality** — enum mapping, signals, state transitions
- **test_actionexecutor** — writeTag, setProperty, switchPage, failure paths
- **test_projectfilereader** — document read/write, format compatibility

---

## What Is Not in the Current Version

- **Concrete external data adapter product baseline** — Adapter code or dependencies may exist as technical exploration, but V0.1 is validated by Mock / Static data unless a later release gate explicitly says otherwise.
- **Field commissioning or device-level stability validation** — Not part of the current release gate.
- **Complete event bus** — EventFlow actions such as `emitEvent` are still limited to structured logs.
- **Complete Designer binding/action editing UI** — Some editing may still require direct `.hy` JSON work.
- **Complete industry template assets** — Current industry directories are planning assets, not fully runnable template packages.
- **Production-grade alarm/trend/history services** — These remain follow-up capabilities.
- **Cross-platform CI/CD matrix** — CI is constrained by quota and is not the only release gate.

---

## Roadmap

- **V0.1.0.0**: Runtime minimal trusted loop — ProjectModel / ProjectDocument → DataFlow → EventFlow → Mock / Static validation → Diagnostics.
- **V0.2.0.0**: Engineering model and delivery capability enhancement — validation, diagnostics, logs, schema evolution, delivery package.
- **V0.3.0.0**: Industry templates and AI Engineering Assistant MVP — one primary industry deepening, external model API access, context builder, tool registry, validation, and human confirmation.
- **V1.0.0.0**: Demonstrable and trial-ready engineering delivery loop — Designer / Runtime experience, runnable industry template, delivery documents, runtime diagnostics, configurable AI API, audit and rollback.

Detailed release gate: `docs/02-roadmap/v0.1-runtime-release-gate.md`

---

## Documentation

| Audience | Document |
|----------|----------|
| Documentation center | `docs/README.md` |
| Product baseline | `docs/01-product/product-rebaseline.md` |
| Release gate | `docs/02-roadmap/v0.1-runtime-release-gate.md` |
| Architecture | `docs/03-architecture/project-document-model.md` |
| Build | `docs/04-development/cmake-build-and-install.md` |
| Developers | `docs/04-development/developer-quickstart.md` |
| Tests | `tests/README.md` |
| CI | `docs/04-development/ci-cost-and-trigger-strategy.md` |
| Architecture (canonical) | `docs/01-product/business-architecture.md` |
| | `docs/03-architecture/technical-architecture.md` |
| | `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` |
| Documentation Index | `docs/00-project/documentation-index.md` |
| Documentation Audit | `docs/00-project/documentation-cleanup-audit.md` |
| AI Development | `AGENTS.md`, `docs/05-ai-project-os/` |

---

## License

Huayan is released under the [Apache License 2.0](LICENSE).

Maintainer / AI workflow entry: `AGENTS.md`
