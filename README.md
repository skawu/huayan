# Huayan Software

> 华颜软件 — 开源、轻量、本地优先的模型驱动工业应用平台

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

Huayan is an open-source, lightweight, local-first, **model-driven industrial application platform**.

It provides the foundational capabilities for building, running, and delivering industrial applications — from device monitoring and edge visualization to engineering validation and education.

Huayan is **not** a traditional SCADA/HMI platform, not a web dashboard, not an Electron app. SCADA/HMI is one runtime visualization and delivery form within Huayan, not its top-level definition.

### Current Status

Huayan is under active development. The current version is suitable as a foundational framework and experience release for the open-source model-driven industrial application platform. It should not be used directly in unverified production environments.

---

## Why Huayan

- **Model-driven, not UI-first** — The engineering model (ProjectDocument) is the single source of truth, not a visual designer file.
- **Local-first** — No cloud dependency. Designer and Runtime run locally.
- **Protocol-agnostic** — Data sources connect through ProtocolAdapter interfaces, not hard-coded drivers.
- **QML/C++ native** — Qt 6 / QML / C++ / CMake stack delivers native performance and cross-platform support.
- **Industry-ready schema** — Tags, bindings, actions, data sources, and pages are defined in a structured JSON model.
- **SCADA use case included** — Huayan can be used for SCADA/HMI visualization, but that's one application, not the platform definition.

---

## Design Principles

1. **Model-driven, not UI-first** — The engineering model (ProjectDocument) is the single source of truth. UI is derived from the model, not the reverse.
2. **Local-first** — No cloud dependency. Designer and Runtime run locally with full capability.
3. **Runtime First** — The Runtime is the ultimate carrier of product value. Designer is a model editor, not the primary delivery vehicle.
4. **Protocol isolation** — Data sources connect through a common ProtocolAdapter interface. QML never connects directly to devices.
5. **DataFlow + EventFlow** — Runtime is architected around two orthogonal flows: data (tag → binding → UI) and events (UI action → executor).
6. **Industrial component model** — UI components are metadata-driven, registered through a type system, and reusable across projects.

---

## Architecture

```
┌──────────────────────────────────────────────────────────┐
│                     Designer                              │
│         Creates and edits .hy project files               │
└──────────────────────┬───────────────────────────────────┘
                       │ .hy (ProjectDocument JSON)
                       ▼
┌──────────────────────────────────────────────────────────┐
│                     Runtime                                │
│                                                           │
│  ┌──────────────┐    ┌────────────────────────────────┐   │
│  │  Page Engine  │    │        Data Sources             │   │
│  │  (QML scene)  │    │  ┌──────────┐ ┌────────────┐  │   │
│  │               │    │  │ Modbus   │ │ Mock       │  │   │
│  │  bindings ────┼────┼──┤ Adapter  │ │ TagService │  │   │
│  │  actions ─────┼────┼──┤          │ │            │  │   │
│  │               │    │  └──────────┘ └────────────┘  │   │
│  └───────────────┘    └──────────┬─────────────────────┘   │
│                                  │                          │
│  ┌───────────────────────────────▼──────────────────────┐   │
│  │                 RuntimeDataBridge                     │   │
│  │        Routes tag values + quality to consumers       │   │
│  └───────────────────────┬──────────────────────────────┘   │
│                          │                                  │
│  ┌───────────────────────▼──────────────────────────────┐   │
│  │                 TagService                            │   │
│  │       Stores and manages tag values + quality         │   │
│  └───────────────────────┬──────────────────────────────┘   │
│                          │                                  │
│  ┌───────────────────────▼──────────────────────────────┐   │
│  │              BindingEngine                            │   │
│  │       Synchronizes tag values → UI properties         │   │
│  └───────────────────────────────────────────────────────┘   │
│                                                           │
│  ┌──────────────────────────────────────────────────────┐   │
│  │             ActionExecutor                            │   │
│  │       Executes setValue / navigate / emitEvent        │   │
│  └───────────────────────────────────────────────────────┘   │
└──────────────────────────────────────────────────────────────┘
```

> 注：上图为 V0.1 本地最小闭环架构示意。长期目标架构以 `docs/01-product/business-architecture.md`、`docs/03-architecture/technical-architecture.md` 和 `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` 三份 canonical 架构文档为准。

### Data Flow

```
Tag / Protocol Adapter → tagValueReceived
    → RuntimeDataBridge → TagService (tag + quality)
    → BindingEngine → UI Property (DataFlow)

UI Event (click / change) → ActionModel → ActionExecutor
    → writeTag / switchPage / structured log (EventFlow)
```

---

## ProjectDocument Model

Huayan projects use `.hy` files in JSON format. The ProjectDocument is the single source of truth describing tags, pages, bindings, and actions.

Minimal example (current schema V0.1):

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Runtime Minimal Demo",
  "entryPageId": "page-main",
  "designResolution": { "width": 1280, "height": 720 },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 23.5 },
    { "name": "motor_status", "dataType": "string", "value": "停止" }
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

### For Evaluators (pre-built binary)

```bash
# Linux (requires Qt 6.8+)
./build/install/bin/SCADADesigner
./build/install/bin/SCADARuntime --project examples/projects/v1/huayan-v1-baseline.hy
```

> Note: Pre-built binaries are not yet distributed. Build from source using the Developer Quickstart below.

### For Developers

**Prerequisites:**
- CMake 3.22+
- Qt 6.8.3 (Linux) or Qt 6.8+ (Windows)
- C/C++ compiler (gcc / Clang / MSVC)
- libmodbus v3.1.12 (included as git submodule)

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

**Run Runtime with demo project:**
```bash
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

Detailed build guide: `docs/developer/cmake-build-and-install.md`

---

## Examples

| Directory | Description |
|-----------|-------------|
| `examples/projects/v1/` | V1 baseline project (full feature demo) |
| `examples/runtime-minimal/` | Minimal Runtime demo (V0.1 schema) |
| `examples/projects/industry/` | Industry scenario templates (planning stage) |

Industry scenarios covered (planning stage): coal mine, power grid, energy management, oil & gas, security surveillance, factory production line, steel, chemical, water, transportation.

---

## Current Validation Status

**Local validation is the primary verification method.** GitHub Actions quota is currently limited.

| Check | Status | Method |
|-------|--------|--------|
| Build (cmake --build) | ✅ Passes (on Linux, Qt 6.8.3) | Local |
| CTest | ✅ 7/7 test executables passed | `ctest --output-on-failure` |
| Text encoding check | ✅ Passes | `check_text_encoding.py` |
| CI (GitHub Actions) | ⚠️ Limited quota | Only critical PRs |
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

- **Real protocol connections** — ModbusAdapter code exists but no real device testing. Protocol integration requires the DataSourceNode → ProtocolAdapter → RuntimeDataBridge pipeline.
- **Event bus** — EventFlow actions (emitEvent) currently output structured logs only.
- **Designer action/binding editing UI** — Bindings and actions are edited in the .hy JSON file directly.
- **High-fidelity industry UI components** — Basic industrial widgets (MetricCard, StatusCard) exist. Full industry template libraries are in planning.
- **Web/Electron/React frontends** — Native Qt/QML only. No plans for web-based runtime.
- **Production-grade alarm/trend/history services** — AlarmState and TrendService are defined as interfaces only.
- **Cross-platform CI/CD** — Linux build verified; Windows and macOS builds are not CI-tested.

---

## Roadmap

- **V0.1.0.0** (current focus): Runtime First minimal closed loop — ProjectDocument → DataFlow → EventFlow → ProtocolAdapter → Diagnostics
- **V0.2.0.0**: Designer binding/action UI, alarm service, trend service
- **V0.3.0.0**: Industry template library, advanced data sources
- **V1.0.0.0**: Production-ready release with deployment, audit, role management

Detailed roadmap: `docs/02-roadmap/v0.1-runtime-release-gate.md`

---

## Documentation

| Audience | Document |
|----------|----------|
| All | `README.md` (this file) |
| Evaluators | `docs/user/quick-start-from-package-v1.md` |
| Developers | `docs/developer/developer-quickstart.md` |
| Architecture | `docs/03-architecture/project-document-model.md` |
| Build | `docs/developer/cmake-build-and-install.md` |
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
