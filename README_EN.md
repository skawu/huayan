# Huayan

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

> An open-source, model-driven industrial application platform for industrial sites and engineering delivery.

[简体中文](README.md) | English

---

## What Huayan is

Huayan is a model-driven industrial application platform, not a conventional SCADA/HMI product. Structured engineering models drive application design, runtime execution, service integration, and engineering delivery.

## Repository map

| Path | Purpose |
|---|---|
| `apps/` | User-facing applications and UI adapters |
| `services/` | Service process entrypoints, configuration, APIs, and lifecycle assembly |
| `src/` | Reusable domain, application, runtime, gateway, storage, protocol, and infrastructure code |
| `schemas/` | Machine-readable contracts shared across modules and processes |
| `deploy/` | Deployment and delivery assets |
| `docs/` | Controlled lifecycle documentation and migration entrypoints |
| `tools/` | Repository governance, CI, and engineering tools |
| `tests/` | Test suites and validation fixtures |
| `assets/` | Shared design and product assets |

## Documentation

- [Documentation center](docs/README.md)
- [English documentation root](docs/en-US/README.md)
- [Source boundaries](src/README.md)
- [Services](services/README.md)
- [AI agent entry](AGENTS.md)

The documentation system is being migrated under [Issue #932](https://github.com/skawu/huayan/issues/932). During migration, only documents marked `effective` and registered as canonical are authoritative human-readable sources. Machine-readable contracts, code, CMake, and tests take precedence for field-level facts.

## Build

The current baseline uses CMake, Ninja, C++20, and Qt 6.8.3. A unified build entry is being established under [Issue #931](https://github.com/skawu/huayan/issues/931).

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -G Ninja -DCMAKE_PREFIX_PATH=/path/to/Qt/6.8.3 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## License

Huayan is released under the [Apache License 2.0](LICENSE).
