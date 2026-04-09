# Huayan SCADA System

Huayan is a Qt 6.8 LTS based SCADA project with a split Designer/Runtime architecture.

## Active Architecture

- Top-level build entry: `CMakeLists.txt`
- Shared library: `shared/`
- Designer executable: `designer/`
- Runtime executable: `runtime/`
- Active Designer shell: `src/DesignerShell.qml`
- Active Runtime shell: `runtime/RuntimeShell.qml`
- Runtime page assembly: `runtime/RuntimeProjectScene.qml`
- Shared project schemas: `schemas/`

## Repository Layout

```text
huayan/
鈹溾攢鈹€ CMakeLists.txt
鈹溾攢鈹€ designer/
鈹?  鈹溾攢鈹€ CMakeLists.txt
鈹?  鈹斺攢鈹€ src/designer_entry.cpp
鈹溾攢鈹€ runtime/
鈹?  鈹溾攢鈹€ CMakeLists.txt
鈹?  鈹溾攢鈹€ src/main.cpp
鈹?  鈹溾攢鈹€ RuntimeShell.qml
鈹?  鈹斺攢鈹€ RuntimeProjectScene.qml
鈹溾攢鈹€ shared/
鈹?  鈹溾攢鈹€ core/services/
鈹?  鈹溾攢鈹€ core/project/
鈹?  鈹溾攢鈹€ core/widgets/
鈹?  鈹斺攢鈹€ resources/
鈹溾攢鈹€ src/DesignerShell.qml
鈹溾攢鈹€ qml/plugins/
鈹溾攢鈹€ schemas/
鈹溾攢鈹€ docs/architecture/
鈹溾攢鈹€ docs/schema/
鈹溾攢鈹€ examples/
鈹斺攢鈹€ tests/qml/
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

