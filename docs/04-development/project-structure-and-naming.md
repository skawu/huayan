# Project Structure And Naming

This document defines the first active naming and structure baseline for the Qt 6 / Qt Quick codebase. The goal is not a disruptive mass rename. The goal is to make the active paths consistent enough for long-term maintenance.

## Scope

This baseline applies first to the active paths:

- `src/`
- `runtime/`
- `runtime/components/`
- `runtime/templates/`
- `runtime/assets/`
- `shared/`
- `docs/`
- `docs/validation/`

Legacy or historical files can be migrated gradually, but new work should follow these rules immediately.

## Directory Responsibilities

### Top-Level Directories

- `src/`
  Designer QML shell and active design-time UI entry.
- `designer/`
  Designer C++ entry and app bootstrap.
- `runtime/`
  Runtime QML shell, validation templates, Runtime scene logic, and Runtime assets.
- `runtime/components/`
  Reusable Runtime QML components.
- `runtime/templates/`
  Reusable validation and page template assemblies.
- `runtime/assets/`
  Runtime visual assets, with `icons/` for reusable SVG iconography.
- `shared/`
  Cross-app C++ core, services, project model, and shared widget metadata.
- `docs/`
  Architecture, schema, design, and validation documentation.
- `docs/validation/`
  Phase-scoped validation artifacts organized as `pr-<phase>/`.
- `tests/`
  Active test entry points and test CMake integration.

### New Directory Rules

- Use lowercase directory names.
- Prefer singular responsibility per directory.
- Prefer nesting by function, not by historical ownership.
- Put Runtime-only QML pieces under `runtime/`, not under `src/`.

## File Naming Rules

### QML Type Files

- Use `PascalCase.qml`.
- A reusable QML type should have a file name that matches its exported type name.
- Examples:
  - `IndustrialPageHeader.qml`
  - `IndustrialVideoTile.qml`
  - `IndustrialOverviewTemplate.qml`

### QML Entry Shell Files

- Entry shells are still QML types and should use `PascalCase.qml`.
- Name them by role so the file name stays consistent with the exported entry type.
- Current active examples:
  - `DesignerShell.qml`
  - `RuntimeShell.qml`

### Documentation Files

- Use `kebab-case.md` for normal documents.
- Exception:
  - `README.md` is allowed at directory roots.
- New architecture and design docs should follow:
  - `component-catalog.md`
  - `project-structure-and-naming.md`

### JSON / Schema / Config Files

- Use lowercase `kebab-case` or established schema naming where ecosystem expectations matter.
- Examples:
  - `project.schema.json`
  - `page.schema.json`
  - `tag-service-config.schema.json`

### SVG Asset Files

- Use lowercase `kebab-case.svg`.
- File names should describe the industrial meaning, not a page-specific use.
- Examples:
  - `video-frame.svg`
  - `warning-triangle.svg`
  - `flow-arrow.svg`

## C++ Naming Rules

These rules align with common Qt 6 C++ style.

- Class names: `PascalCase`
- Public and private member functions: `lowerCamelCase`
- Local variables: `lowerCamelCase`
- Parameters: `lowerCamelCase`
- Private member variables: `m_memberName`
- Constants:
  - `constexpr` values may use `kCamelCase` or `kUpperCamelCase`
  - Qt enum values keep Qt or API-required style

## QML Naming Rules

- QML type file names: `PascalCase.qml`
- `id`: `lowerCamelCase`
- `property`: `lowerCamelCase`
- `function`: `lowerCamelCase`
- JavaScript locals inside QML: `lowerCamelCase`
- Do not mix:
  - ad-hoc abbreviations
  - snake_case ids or properties
  - kebab-case variable names

### Practical Guidance

- Prefer `currentPageTemplateKey`, not `current_page_template`.
- Prefer `assetCatalog`, not `asset-catalog`.
- Prefer `selectedLibraryLabel`, not `selected_library_label`.

## Resource Naming Rules

- Assets live under the runtime path that consumes them.
- SVG assets should be grouped by reusable family, starting with `runtime/assets/icons/`.
- Validation screenshots should use:
  - `docs/validation/pr-<phase>/<entry>-<view>.png`
- Template QML files should stay in `runtime/templates/`.
- Reusable component QML files should stay in `runtime/components/`.

## Validation Artifact Rules

- Organize validation materials by phase:
  - `docs/validation/pr-a/`
  - `docs/validation/pr-k/`
- Use concise, stable names that describe the captured view:
  - `designer-overview.png`
  - `runtime-video-page.png`
- Do not use machine-local absolute paths in validation docs.

## Refactoring Baseline Applied In This Phase

The following baseline starts in PR-L:

- Designer Library industrial entries now prefer the real Runtime component name where possible.
- New architecture docs use `kebab-case.md`.
- Active QML paths now explicitly target Qt 6 style with `pragma ComponentBehavior: Bound` in the Designer shell.
- Active inline QML control components are being rewritten to use explicit ids and qualified access instead of ambiguous `parent.*` assumptions.

## Deferred Work

- Historical Chinese docs still need a separate naming and localization policy pass.
- The Runtime template files still carry many qualified-access cleanup opportunities.
- A broader C++ naming sweep should happen in smaller active-path batches, not in one repository-wide rename.
