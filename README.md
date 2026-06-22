# Huayan

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> A model-driven industrial application platform for industrial sites and engineering delivery.

English | [简体中文](README_CN.md)

---

## What Huayan is

Huayan is a model-driven industrial application platform. It uses structured engineering models as the source of truth for industrial application design, runtime execution, service integration, and delivery.

Huayan is not defined as a SCADA-only project. SCADA/HMI is one delivery and runtime presentation form that can be built on top of the platform.

## Current focus

The current repository focus is platform architecture and engineering governance:

- `HuayanDesigner`: Qt/QML application entry for engineering design.
- `HuayanRuntime`: Qt/QML application entry for runtime presentation.
- `services/hy-*`: service entrypoints and process assembly.
- `src`: reusable platform source code and business boundaries.
- `schemas`: cross-module and cross-service contracts.
- `deploy`: deployment artifacts.

The first architecture landing set covers these boundaries:

- Tag
- Project
- RuntimeSession
- Gateway
- Storage
- Alarm

## Repository map

| Path | Purpose |
|---|---|
| `apps/` | User-facing application entrypoints and UI adapters. |
| `services/` | Process entrypoints, service startup, configuration, API and lifecycle assembly. |
| `src/` | Reusable platform source code: domain, application ports, runtime, gateways, storage, protocols and infrastructure adapters. |
| `schemas/` | Public contracts shared across modules, services, tools and deployment adapters. |
| `deploy/` | Deployment and delivery artifacts. |
| `docs/` | Product, architecture, development, AI governance and release documentation. |
| `tools/` | Repository governance, CI and engineering tools. |
| `tests/` | Test suites and validation fixtures. |
| `assets/` | Shared resources and design assets. |

## Architecture entry

Start with these files when working on architecture:

- `docs/architecture/technical-architecture.md`
- `docs/architecture/boundary-index.md`
- `AGENTS.md`
- `src/README.md`
- `services/README.md`

Main boundary direction:

```text
schemas/*
  -> src/domain
  -> src/application
  -> src/runtime | src/gateways | src/storage
  -> services/hy-*
  -> apps/*
```

Core rules:

- `services/hy-*` is process assembly only; do not put domain behavior there.
- Reusable business logic belongs in `src`.
- Cross-service contracts belong in `schemas`.
- Qt code belongs in `apps/*` or explicitly named Qt adapters.
- Qt types must not enter `src/domain` or `src/application`.
- New vertical slices should start from `schemas/*` and then move through the appropriate `src` boundaries.

## Build from source

Pre-built binaries are not published yet. A typical local build uses CMake and Qt 6.8 LTS:

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.x -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

For architecture-only or service-boundary validation, use the task-specific CMake options documented in the relevant PR or issue.

## Applications

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

The exact demo project path depends on the active sample set. See `examples/` and release notes for currently maintained samples.

## Development status

Huayan is under active development. The repository currently has a governed architecture skeleton and the first vertical boundary samples. Some historical modules and experimental services remain in the tree and should be migrated through explicit, reviewed tasks.

Use GitHub Issues and PRs as the source of truth for active work. Do not treat planned adapters, protocols or services as stable product capabilities until they have an accepted issue, merged implementation and validation record.

## AI-assisted workflow

Huayan uses AI-assisted development under repository governance.

AI agents must start from:

- `AGENTS.md`
- `.agents/README.md`
- `.agents/rules/`
- `docs/05-ai-project-os/`

Human contributors should start with:

- `docs/04-development/`
- `docs/architecture/`
- GitHub Issues for current tasks.

## License

Huayan is released under the [Apache License 2.0](LICENSE).
