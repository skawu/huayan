# Huayan Developer Quickstart (V1.0.0.0)

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: docs/04-development/developer-quickstart.md

> Status: active
> Language: CN
> Last updated: 2026-05-25

## 1. Goal

This document provides the minimum viable developer onboarding path for Huayan V1.0.0.0. The default recommended workflow is `VSCode + CMake Tools`. The script workflow is used for automation and regression validation.

## 2. Official Entry Points

- Designer C++ entry: `designer/src/designer_entry.cpp`
- Designer QML root: `qrc:/designer/qml/app/HyDesignerApp.qml`
- Runtime C++ entry: `runtime/src/main.cpp`
- Runtime QML root: `qrc:/runtime/qml/app/HyRuntimeApp.qml`

## 3. VSCode Local Build (Recommended)

Prerequisites:

- VSCode installed
- CMake Tools extension installed
- Qt Kit recognized by CMake Tools (Qt 6.8.3 + MinGW 13.1.0)

In VSCode, press `Ctrl+Shift+P` and execute in order:

1. `CMake: Configure`
2. `CMake: Build`
3. `CMake: Install`
4. `CMake: Clean`

Constraints:

- Build directory is fixed to the top-level `build/`
- `build/xxx` subdirectories are not used as formal acceptance paths

## 4. Unified Build Entry (Automation and Regression)

- **The only public build entry: `build.cmd` (Windows).** It is the single public entry at the repository root; it only locates Python and forwards arguments to `tools/build/huayan_build.py`.
- On Linux / macOS, invoke the same Python module that `build.cmd` wraps (equivalent, no second public entry):
  ```bash
  python3 tools/build/huayan_build.py <command> --recipe <name> [--verbose]
  ```
- Common commands:
  - Dev pipeline: `build.cmd dev --recipe dev` (Windows) / `python3 tools/build/huayan_build.py dev --recipe dev` (Linux)
  - CI pipeline: `build.cmd ci --recipe ci-linux-gcc` (Linux) / `build.cmd ci --recipe ci-windows-msvc` (Windows) / `build.cmd ci --recipe ci-windows-mingw` (Windows MinGW)
  - Release pipeline: `build.cmd release --recipe release`
  - Static verify: `build.cmd verify`
  - Environment doctor: `build.cmd doctor`
- Validation script entry: `tools/validation/` (remaining Python validation scripts)
- Model execution rules: `docs/04-development/model-execution-rules.md`

Note: The script workflow does not replace the basic IDE workflow. It is used for batch validation, regression, and delivery chain checks.

## 5. Sample Projects

- Official V1 sample: `examples/projects/v1/huayan-v1-baseline.hy`
- Regression sample: `examples/projects/regression/mvp-configuration-loop.hy`

## 6. Related Documents

- `docs/04-development/cmake-build-and-install.md`
- `docs/04-development/vscode-cmake-workflow.md`
- `docs/archive/developer/v1-build-run-package-guide.md`
- `docs/archive/developer/secondary-development-guide-v1.md`
