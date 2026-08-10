# Huayan

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> A model-driven industrial application platform for industrial sites and engineering delivery.

[简体中文](README.md) | English

---

## What Huayan is

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

Huayan builds the user interaction interfaces of industrial applications through configuration, and provides two forms: the Designer and the Runtime. The Designer is oriented to the design, configuration, validation, and release preparation of industrial applications; the Runtime is oriented to the loading, execution, and on-site interaction of released industrial applications.

The Designer and the Runtime share unified model, engineering, release, and runtime semantics, and together constitute the complete lifecycle of industrial applications from design to operation.

Structured engineering models drive application design, runtime execution, service integration, and engineering delivery.

## Repository map

| Path | Purpose |
|---|---|
| `apps/` | User-facing applications and UI adapters |
| `services/` | Service process entrypoints, configuration, APIs, and lifecycle assembly |
| `src/` | Reusable domain, application, runtime, gateway, storage, protocol, and infrastructure code |
| `schemas/` | Machine-readable contracts shared across modules and processes |
| `deploy/` | Deployment and delivery assets |
| `docs/` | Controlled lifecycle documentation and multilingual entrypoints |
| `tools/` | Repository governance, CI, and engineering tools |
| `tests/` | Test suites and validation fixtures |
| `assets/` | Shared design and product assets |

## Documentation

- [Documentation center](docs/README.md)
- [English documentation root](docs/en-US/README.md)
- [Source boundaries](src/README.md)
- [Services](services/README.md)
- [AI agent entry](AGENTS.md)

The Chinese canonical documentation tree is the sole current human-readable source. Only documents marked `effective` and registered as canonical are authoritative. Machine-readable contracts, code, CMake, and tests take precedence for field-level facts; dynamic work and validation evidence belong in GitHub Issues and Pull Requests.

## Build

Use the [unified build guide](docs/zh-CN/07-开发指南/统一构建使用指南.md) and the current CMake configuration as the build source of truth.

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## License

Huayan is released under the [Apache License 2.0](LICENSE).
