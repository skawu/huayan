# Huayan SCADA System

Huayan is a Qt 6.8 LTS based SCADA project with a split Designer/Runtime architecture.

## Active Architecture

- Top-level build entry: `CMakeLists.txt`
- Shared library: `shared/`
- Designer executable: `designer/`
- Runtime executable: `runtime/`
- Active Designer shell: `src/designer_shell.qml`
- Active Runtime shell: `runtime/runtime_shell.qml`
- Runtime page assembly: `runtime/RuntimeProjectScene.qml`
- Shared project schemas: `schemas/`

## Repository Layout

```text
huayan/
├── CMakeLists.txt
├── designer/
│   ├── CMakeLists.txt
│   └── src/designer_entry.cpp
├── runtime/
│   ├── CMakeLists.txt
│   ├── src/main.cpp
│   ├── runtime_shell.qml
│   └── RuntimeProjectScene.qml
├── shared/
│   ├── core/services/
│   ├── core/project/
│   ├── core/widgets/
│   └── resources/
├── src/designer_shell.qml
├── qml/plugins/
├── schemas/
├── docs/architecture/
├── docs/schema/
├── examples/
└── tests/qml/
```

## Current Capabilities

- Shared project model with JSON file IO
- Widget metadata registry and widget factory
- Runtime page assembly from `pages[].items[]`
- Minimal runtime bindings: `tag -> property`
- Minimal runtime actions: `writeTag`, `setProperty`, `switchPage`
- Designer save/load path aligned to the shared project model

## Build

Project configuration and build are driven from the active top-level CMake entry.

```bash
./build.sh
```

In this repository workflow, build and run are performed manually by the user.

## Documentation

- Documentation map: `docs/documentation-map.md`
- Architecture audit: `docs/architecture/current-state-audit.md`
- Final architecture state: `docs/architecture/final-state-summary.md`
- Legacy retirement summary: `docs/architecture/legacy-code-retirement.md`
- Project schema: `docs/schema/project-schema.md`
- Page schema: `docs/schema/page-schema.md`

## Tooling

- Active build helper: `build.sh`
- Active Windows build helper: `build.bat`
- Active launcher: `scada_launcher.sh`
- Active environment helper: `setup_env.sh`

## Status

Legacy monolith entrypoints, generated install output, stale C++ example/test scaffolding, disconnected shared legacy modules, and obsolete cleanup scripts have been retired from the active repository path.
