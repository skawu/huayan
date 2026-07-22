# Huayan

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> A model-driven industrial application platform for industrial sites and engineering delivery.

English | [简体中文](README_CN.md)

---

## What Huayan is

Huayan is a model-driven industrial application platform. It uses structured engineering models as the foundation for industrial application design, runtime execution, service integration, and engineering delivery.

## Repository map

| Path | Purpose |
|---|---|
| `apps/` | User-facing application entrypoints and UI adapters. |
| `services/` | Service process entrypoints, startup configuration, API exposure, and lifecycle assembly. |
| `src/` | Reusable platform source code: domain models, application ports, runtime, gateways, storage, protocols, and infrastructure adapters. |
| `schemas/` | Public contracts shared across modules, services, tools, and deployment adapters. |
| `deploy/` | Deployment and delivery artifacts. |
| `docs/` | Product, architecture, development, AI governance, and release documentation. |
| `tools/` | Repository governance, CI, and engineering tools. |
| `tests/` | Test suites and validation fixtures. |
| `assets/` | Shared resources and design assets. |

## Architecture entry

Huayan architecture documents explain the platform layers, source boundaries, service responsibilities, and vertical slice patterns. New development work should identify its boundary before changing code.

Main architecture entrypoints:

- [Technical architecture](docs/03-architecture/technical-architecture.md)
- [Architecture boundary index](docs/03-architecture/boundary-index.md)
- [AI agent governance entry](AGENTS.md)
- [Source tree guide](src/README.md)
- [Services guide](services/README.md)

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

## Build from source

Pre-built binaries are not published yet. A typical local build uses CMake and Qt 6.8 LTS:

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.x -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Applications

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

The exact demo project path depends on the currently maintained `examples/` set and release notes.

## Collaboration and governance

Huayan uses GitHub Issues and Pull Requests to manage tasks, reviews, validation records, and merges. AI tools may participate in development, but they must follow repository governance rules, architecture boundaries, validation requirements, and Chinese-primary metadata requirements.

Collaboration entrypoints:

- [AI agent entry](AGENTS.md)
- [AI Project OS](docs/05-ai-project-os/README.md)
- [Development docs](docs/04-development/)
- [Architecture docs](docs/03-architecture/)

## License

Huayan is released under the [Apache License 2.0](LICENSE).
