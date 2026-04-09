# Repository Structure Audit

## Scope

This audit covers the active repository layout used by the current Designer/Runtime product path, the short-path QML validation flow, and the accumulated validation/documentation material kept in the repo.

## Top-Level Directories

### Formal product paths

- [designer](/f:/workspace/scada/huayan/designer)
  - Designer C++ bootstrap, product-side entry registration, and Designer-specific controller code.
- [runtime](/f:/workspace/scada/huayan/runtime)
  - Runtime C++ bootstrap, runtime QML shell, runtime page templates, industrial components, and runtime asset packaging.
- [shared](/f:/workspace/scada/huayan/shared)
  - Shared QML building blocks, theme primitives, and common core/services intended to be reused across product modules.
- [src](/f:/workspace/scada/huayan/src)
  - Active Designer QML root and local Designer-only QML helpers.

### Development validation or support paths

- [tests](/f:/workspace/scada/huayan/tests)
  - Automated test entrypoints and QML test coverage.
- [tools](/f:/workspace/scada/huayan/tools)
  - Validation helpers and development support tooling.
- [examples](/f:/workspace/scada/huayan/examples)
  - Example QML scenes and usage samples.

### Documentation and validation material

- [docs](/f:/workspace/scada/huayan/docs)
  - Architecture, design, product planning, schema notes, and PR validation evidence.

### Historical or ambiguous legacy areas

- [qml](/f:/workspace/scada/huayan/qml)
  - Legacy or parallel QML tree that is not the current Designer/Runtime product root.
- [assets](/f:/workspace/scada/huayan/assets)
  - Mixed non-runtime assets; currently not as clearly owned as [runtime/assets](/f:/workspace/scada/huayan/runtime/assets).
- [schemas](/f:/workspace/scada/huayan/schemas)
  - Active JSON schemas, but ownership overlaps with [docs/schema](/f:/workspace/scada/huayan/docs/schema).

## Key Product Subdirectories

### Designer-side

- [designer/src](/f:/workspace/scada/huayan/designer/src)
  - Product entry and controller code for Designer.
- [designer/qml/components](/f:/workspace/scada/huayan/designer/qml/components)
  - 新的 Designer 自有 QML 小块归属区，正在逐步承接从 `src/` 周边迁出的 helper 块。
- [src/components](/f:/workspace/scada/huayan/src/components)
  - Former temporary Designer helper location; should no longer grow as helper QML migrates toward `designer/qml/components`.

### Runtime-side

- [runtime/components](/f:/workspace/scada/huayan/runtime/components)
  - Reusable industrial UI blocks and page composition units.
- [runtime/templates](/f:/workspace/scada/huayan/runtime/templates)
  - Runtime page templates, including frozen P0 page families.
- [runtime/assets](/f:/workspace/scada/huayan/runtime/assets)
  - Runtime-owned SVG and visual assets used by product pages.
- [runtime/assets/icons/monitoring](/f:/workspace/scada/huayan/runtime/assets/icons/monitoring)
  - Monitoring-only icons now formally grouped under runtime ownership for video/status/alarm usage instead of mixing with every other icon at one level.
- [runtime/src](/f:/workspace/scada/huayan/runtime/src)
  - Runtime C++ bootstrap.

### Documentation-side

- [docs/architecture](/f:/workspace/scada/huayan/docs/architecture)
  - Architecture, entry-path, naming, structure, and code-organization guidance.
- [docs/design](/f:/workspace/scada/huayan/docs/design)
  - Visual language and industrial UI baselines.
- [docs/product](/f:/workspace/scada/huayan/docs/product)
  - P0 page plans, gap checklists, freeze gates, and replication specs.
- [docs/validation](/f:/workspace/scada/huayan/docs/validation)
  - Per-PR screenshots and validation evidence.

## Key Files And Their Role

### Formal product entry files

- [designer/src/designer_entry.cpp](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
  - Designer formal C++ entry.
- [runtime/src/main.cpp](/f:/workspace/scada/huayan/runtime/src/main.cpp)
  - Runtime formal C++ entry.
- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
  - Designer formal QML shell.
- [designer/qml/components/DesignerInfoCard.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerInfoCard.qml)
  - First landed Designer-owned helper QML moved out of the generic `src/components` bucket.
- [designer/qml/components/DesignerPresetStatusCards.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerPresetStatusCards.qml)
  - 本轮新落地的 Designer 预设状态说明卡片区组件，进一步降低 `DesignerShell.qml` 的职责密度。
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
  - Runtime formal QML shell.
- [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
  - Runtime scene assembly and template selection hub.
- [resources.qrc](/f:/workspace/scada/huayan/resources.qrc)
  - Central resource packaging for the active QML product path.
- [designer/CMakeLists.txt](/f:/workspace/scada/huayan/designer/CMakeLists.txt)
  - Formal Designer app target definition under Qt 6 / CMake.
- [runtime/CMakeLists.txt](/f:/workspace/scada/huayan/runtime/CMakeLists.txt)
  - Formal Runtime app target definition under Qt 6 / CMake.
- [CMakeLists.txt](/f:/workspace/scada/huayan/CMakeLists.txt)
  - Workspace-level target composition for shared, designer, and runtime.

### Active large or high-risk QML files

- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
  - Active Designer shell, still large and multi-responsibility.
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
  - Runtime shell and development switcher entry, still carrying both product and smoke-test concerns.
- [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
  - Scene composition and runtime glue, central but still heavy.
- [runtime/templates/IndustrialProcessTemplate.qml](/f:/workspace/scada/huayan/runtime/templates/IndustrialProcessTemplate.qml)
  - Frozen first P0 page template, visually mature but still large.

### Validation and evidence paths

- [docs/validation](/f:/workspace/scada/huayan/docs/validation)
  - Active screenshot evidence archive, growing every PR.

## Classification Summary

### Formal product paths

- `designer/src/designer_entry.cpp -> qrc:/src/DesignerShell.qml`
- `runtime/src/main.cpp -> qrc:/runtime/RuntimeShell.qml`
- `runtime/templates/*`
- `runtime/components/*`
- `runtime/assets/*`

### Development validation paths

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`
- `docs/validation/*`
- `tools/qml_validation`

### Historical or mixed-ownership areas

- `qml/`
- `assets/`
- some example/demo QML files under `examples/`

### Documentation and validation material

- `docs/architecture/*`
- `docs/design/*`
- `docs/product/*`
- `docs/schema/*`
- `docs/validation/*`

## Current Structural Problems

- The repo still contains multiple QML roots:
  - active product root under `src/` and `runtime/`
  - legacy or parallel root under `qml/`
- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml) is still too large for a stable shell file.
- Designer 侧已经完成两次真实 helper 迁移，但 `src/` 仍同时承担活跃 shell 根和临时 helper 根语义，后续还需要继续收口。
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml) and [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml) still combine product orchestration and development validation convenience.
- Validation evidence is well preserved, but [docs/validation](/f:/workspace/scada/huayan/docs/validation) will keep growing unless archival rules are defined.
- Asset ownership is split between [runtime/assets](/f:/workspace/scada/huayan/runtime/assets), [shared/resources](/f:/workspace/scada/huayan/shared/resources), and top-level [assets](/f:/workspace/scada/huayan/assets), which makes provenance less clear than it should be.
- The top-level [qml](/f:/workspace/scada/huayan/qml) tree looks like a product root even though it is no longer the primary product entry path.
- Qt 6 / CMake formal targets exist, but the directory naming still under-expresses that `designer/` and `runtime/` are the real app roots while `qml.exe` paths are only validation shortcuts.

## 本轮新增审计结论

- `DesignerShell.qml` 中“预设状态说明卡片区”已经可以独立归类为 Designer 侧辅助面板组件，不适合继续内联堆在 shell 中。
- `designer/qml/components/` 已经开始形成 Designer 自有 helper 目录雏形，可以继续作为后续小块迁移落点。
