# Qt 6 / CMake Target Structure

## Why This Exists

The repo already runs on Qt 6 and CMake, but its active tree still looks like a QML-first prototype repo instead of a product-oriented Qt application workspace.

This document defines the target structure to move the project toward:

- formal Qt 6 application targets
- clearer QML ownership
- clearer product-path versus validation-path boundaries
- future `qt_add_qml_module` adoption without a disruptive rewrite

## Current Structural Problems

- The formal Designer and Runtime app targets exist, but the tree still exposes multiple QML roots:
  - active product roots in `src/` and `runtime/`
  - legacy or plugin-oriented tree in `qml/`
- `resources.qrc` is still a central catch-all package instead of module-scoped packaging.
- Large QML shells still carry more than one responsibility:
  - product shell behavior
  - validation convenience
  - starter or assembly helper UI
- Top-level `assets/` and `qml/` still look first-class even though they are not the formal product launch path.
- Active runtime assets are grouped by file type more than by ownership domain.

## Where The Repo Diverges From A Qt 6 / CMake Product Shape

### Formal Qt target shape that already exists

- top-level `CMakeLists.txt` owns the workspace build
- `designer/CMakeLists.txt` builds `SCADADesigner`
- `runtime/CMakeLists.txt` builds `SCADARuntime`

### Main deviations

- QML is not yet organized around product-owned module roots.
- `src/` is effectively the Designer QML root, but the name `src/` is too generic for long-term module scaling.
- `runtime/` contains both runtime app bootstrapping and runtime QML tree, which is acceptable now but still dense.
- `qml/plugins/*` looks like a future module system, but it is not the primary active product path.
- validation still often runs by directly loading QML files instead of the compiled app targets.

## Recommended Target Directory Tree

- `designer/`
  - `src/`
    - Designer C++ bootstrap and controllers
  - `qml/`
    - future formal Designer QML root and Designer-only module tree
- `runtime/`
  - `src/`
    - Runtime C++ bootstrap
  - `qml/`
    - future formal Runtime QML root, templates, components, presets
  - `assets/`
    - runtime-owned assets only
- `shared/`
  - shared C++ helpers, theme primitives, shared QML or future shared QML modules
- `docs/`
  - architecture, design, product, validation evidence
- `tools/`
  - development-only support tools
- `tests/`
  - automated verification

## Final Responsibility By Area

### `app`

No top-level `app/` directory should be introduced right now.

Instead:

- `designer/` is the formal Designer app target root
- `runtime/` is the formal Runtime app target root

### `src`

Current `src/` should be treated as:

- active Designer QML root
- temporary until a clearer `designer/qml/` migration happens

It should not keep growing as a generic project-wide QML bucket.

First landed step:

- Designer-owned helper QML has started moving into `designer/qml/components/`
- landed example:
  - [designer/qml/components/DesignerInfoCard.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerInfoCard.qml)
  - [designer/qml/components/DesignerPresetStatusCards.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerPresetStatusCards.qml)

### `qml`

Current top-level `qml/` should not be treated as the formal app root.

Its future should be one of:

- legacy/plugin-owned
- demo-only
- archived after formal module migration

### `assets`

- `runtime/assets/` = active runtime-owned product assets
- top-level `assets/` = ambiguous, should be reclassified or retired later

### `docs`

- `docs/architecture/` = structure and entry rules
- `docs/design/` = visual/product rules
- `docs/product/` = page execution and freeze docs
- `docs/validation/` = evidence only

## Formal Product Paths Vs Development Validation Paths

### Formal product paths

- `designer/src/designer_entry.cpp -> qrc:/src/DesignerShell.qml`
- `runtime/src/main.cpp -> qrc:/runtime/RuntimeShell.qml`

These are the only formal application launch paths right now.

### Development validation paths

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`

These are smoke-test paths only.

They are not the product launch architecture and should never be described as equivalent to the formal app targets.

## Migration Priority

### P0

- keep formal entry-path language consistent everywhere
- keep active assets under clear runtime ownership
- keep splitting oversized shells and templates by responsibility
- stop treating top-level `qml/` as a peer of the formal app roots

### P1

- move active Designer QML root from `src/` toward `designer/qml/`
- introduce module-scoped QML packaging instead of one shared catch-all qrc
- split the heaviest active shells and scene glue further
- continue migrating Designer-owned helper QML from `src/components/` into `designer/qml/components/`

## 当前已落地

- 正式产品入口与 `qml.exe` smoke-test 路径已经区分清楚。
- `DesignerInfoCard.qml` 已迁到 `designer/qml/components/`。
- 本轮继续把 `DesignerShell.qml` 中的“预设状态说明卡片区”拆到：
  - [designer/qml/components/DesignerPresetStatusCards.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerPresetStatusCards.qml)

## 下一步迁移重点

- 继续从 [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml) 抽离模板入口区、资源浏览区或预设参数区。
- 继续把 Designer 侧活跃 helper QML 从 `src/` 周边迁到 `designer/qml/`。
- 在保持当前正式入口稳定的前提下，逐步为未来 `designer/qml/` 正式根迁移做准备。

### P2

- retire or archive top-level legacy `qml/`
- reclassify top-level `assets/`
- adopt a more formal shared-QML-module layout if product modules stabilize
