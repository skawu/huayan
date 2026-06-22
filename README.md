# Huayan

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> Model-driven industrial application platform — Build, run, validate, and deliver industrial applications through structured engineering models.

English | [简体中文](README_CN.md)

---

## What is Huayan

Huayan is a model-driven industrial application platform. It provides a structured way to build, run, validate, and deliver industrial applications — from SCADA/HMI-style runtime visualization to IoT data pipelines and engineering delivery workflows.

The platform is built around **ProjectDocument (.hy)**, a structured engineering model that captures the full application definition: tags, pages, bindings, actions, data flows, event flows, and component configurations. This model is the single source of truth — Designer creates it, Runtime executes it, and services extend it.

---

## Features

| Layer | Capabilities |
|---|---|
| **Designer** | IEC 61499 function block model editor, canvas with drag-drop, component library, validation, project management |
| **Runtime** | Project loader, tag service, binding engine (tag → UI property), action executor, mock/static data |
| **IEC 61499** | Function block type system (BasicFunctionBlock, SIFB, CompositeFB), FB registry, runtime integration |
| **Messaging** | Embedded MQTT 5.0 bus, Sparkplug B topic model, protocol adapters (Modbus, OPC UA, CAN) |
| **Validation** | 7-rule model validator (ProjectValidator), text encoding check, CTest baseline |
| **Services** | Real-time data service (C++20), MQTT bridge, project management, Go user service (auth/RBAC/audit) |

---

## Architecture

```
┌────────────────────────────────────────────────────────────┐
│                        Designer                            │
│  (QML UI, model editor, canvas, component library, ...)   │
└──────────────┬─────────────────────────────────────────────┘
               │ creates / edits .hy project files
               ▼
┌────────────────────────────────────────────────────────────┐
│              ProjectDocument / ProjectModel                 │
│  (tags, pages, bindings, actions, FBNetworks, alarms, ...) │
└────┬───────────────────┬──────────────────┬────────────────┘
     │                   │                  │
     ▼                   ▼                  ▼
┌──────────┐   ┌──────────────────┐   ┌──────────────┐
│ Runtime  │   │    Services      │   │  Gateways    │
│ (C++20)  │   │  (C++20/Go/Py)   │   │ (C/C++20)    │
│          │   │                  │   │              │
│ TagSvc   │   │  Real-time Data  │   │  Modbus      │
│ BindEng  │   │  MQTT Bridge     │   │  OPC UA      │
│ ActionEx │   │  Project Mgmt    │   │  CAN         │
│ PageRender│  │  User/RBAC (Go)  │   │  MQTT Broker │
│          │   │  History (Py)    │   │              │
│ Single-  │   │  AI Service (Py) │   │              │
│ process  │   │                  │   │              │
└──────────┘   └──────────────────┘   └──────────────┘
     │                  │                    │
     └──────────────────┴────────────────────┘
                        │
                        ▼
              ╔════════════════╗
              ║  MQTT 5.0 Bus  ║  ← Sparkplug B + _sys/ topics
              ╚════════════════╝
```

The platform supports two deployment modes:
- **Monolithic** (single process, no external dependencies) — for development, testing, and small deployments
- **Distributed** (Docker Compose with microservices) — for production and multi-node deployments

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

Run the Runtime with the minimal demo project:

```bash
./build/bin/HuayanRuntime --project examples/runtime-minimal/minimal-demo.hy
```

Start the Designer:

```bash
./build/bin/HuayanDesigner
```

---

## Examples

| Directory | Description |
|---|---|
| `examples/runtime-minimal/` | Minimal demo project for Runtime validation |
| `examples/projects/v1/` | V1 baseline project with broader feature coverage |
| `examples/projects/industry/` | Industry scenario templates (in planning) |

---

## Project Status

Huayan is under active development. Current version baseline is **V0.3.x** (Designer tooling and platform foundations).

| Area | Status |
|---|---|
| IEC 61499 FB framework (V0.2.x) | ✅ Complete — type system, registry, validation, serialization, composite FB nesting |
| Runtime minimal loop (V0.1.x) | ✅ Complete — project load, tag service, binding engine, action executor, page render |
| Designer model editor (V0.3.0) | ✅ Complete — device model tree, FB canvas, property panel, validation, undo/redo |
| Canvas & component library (V0.3.1) | ✅ Complete — drag-drop FB placement, connection lines, component library panel |
| Project management (V0.3.2) | ✅ Complete — project tree, create/open/save workflows |
| Go user service (auth/RBAC) | ✅ Functional — register, login, JWT, RBAC, audit logging |
| MQTT bridge adapter | ✅ Functional — bidirectional data flow with Sparkplug B |
| Real-time data service (V0.4.x) | 🏗 In planning — pure C++20 service with tag subscription |
| Protocol gateways (V0.4.x) | 🏗 In planning — Modbus, OPC UA, CAN adapters |
| Docker Compose deployment (V0.5.x) | 🏗 In planning — multi-service orchestration |
| AI service / Model marketplace (V0.7.x) | 🏗 In planning — inference endpoint, model sharing |
| K8S deployment (V1.0.x) | 🔭 Future — production-grade orchestration |

Current development status: V0.2.x–V0.3.x complete. V0.4.x–V0.8.x active.

Live roadmap and release gates → `docs/02-roadmap/`

## Documentation

| Area | Location |
|---|---|
| Product & Business | `docs/01-product/` |
| Roadmap & Planning | `docs/02-roadmap/` |
| Architecture & Model | `docs/03-architecture/` |
| Development & Engineering | `docs/04-development/` |
| AI Project OS | `docs/05-ai-project-os/` |
| Design & UX | `docs/06-design/` |
| Release & QA | `docs/07-release/` |
| Governance | `docs/00-project/` |

---

## Contributing

This project uses AI-assisted workflow for development. The entry point for AI workers:

- `AGENTS.md` — Root entry point and governance rules
- `docs/05-ai-project-os/` — AI Project OS framework

Human contributors: see `docs/04-development/` for build and engineering conventions.

---

## License

Huayan is released under the [Apache License 2.0](LICENSE).
