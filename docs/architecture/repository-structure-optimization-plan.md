# Repository Structure Optimization Plan

## What Is Already Reasonable

- The formal product split between [designer](/f:/workspace/scada/huayan/designer) and [runtime](/f:/workspace/scada/huayan/runtime) is directionally correct.
- Runtime page code is already separated into:
  - [runtime/templates](/f:/workspace/scada/huayan/runtime/templates)
  - [runtime/components](/f:/workspace/scada/huayan/runtime/components)
  - [runtime/assets](/f:/workspace/scada/huayan/runtime/assets)
- Documentation is already grouped by architecture, design, product, schema, and validation.
- Formal shell naming is now aligned:
  - [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
  - [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)

## What Is Not Reasonable Yet

- The repo still exposes more than one apparent QML app root.
- Some shell/template files are still too large and mix layout, orchestration, and helper UI.
- Validation paths and product paths are documented now, but the directory tree still visually suggests both are equally primary.
- Top-level [assets](/f:/workspace/scada/huayan/assets) and [qml](/f:/workspace/scada/huayan/qml) have ambiguous ownership relative to the active product path.
- [docs/validation](/f:/workspace/scada/huayan/docs/validation) has no structural archive boundary yet.

## Recommended Target Structure

- `designer/`
  - C++ product entry and Designer-specific controller code
  - future Designer-owned QML root and helper location under `designer/qml/`
- `runtime/`
  - C++ product entry, runtime shell, page templates, runtime components, runtime assets
- `shared/`
  - truly shared QML, services, and theme primitives
- `src/`
  - temporary active Designer QML root while helper QML migrates toward `designer/qml/`
- `docs/architecture/`
  - entry-path, structure, naming, split plans
- `docs/design/`
  - visual baseline and semantic rules
- `docs/product/`
  - P0 execution, gap, freeze, and readiness docs
- `docs/validation/active/` and `docs/validation/archive/`
  - future recommended split for active versus historical evidence

## Recommended File Actions

### Suggested migrations

- Review whether top-level [qml](/f:/workspace/scada/huayan/qml) should be retired, archived, or clearly relabeled as legacy/demo-only.
- Review whether top-level [assets](/f:/workspace/scada/huayan/assets) should move into either:
  - runtime-owned assets
  - shared-owned resources
  - or explicit demo-only assets
- Continue grouping runtime-owned assets by ownership domain where the usage is stable.
  - Landed example:
    - monitoring-only SVGs moved under [runtime/assets/icons/monitoring](/f:/workspace/scada/huayan/runtime/assets/icons/monitoring)
- Continue moving Designer-owned helper QML out of the generic `src/components/` bucket.
  - Landed example:
    - [designer/qml/components/DesignerInfoCard.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerInfoCard.qml)
    - [designer/qml/components/DesignerPresetStatusCards.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerPresetStatusCards.qml)

### Suggested splits

- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
  - continue extracting repeatable inspector/help/panel blocks
- [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
  - separate template selection and scene bootstrap helpers where safe
- [runtime/templates/IndustrialProcessTemplate.qml](/f:/workspace/scada/huayan/runtime/templates/IndustrialProcessTemplate.qml)
  - extract section-level support structures, not micro-geometry
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
  - keep shell orchestration, move repeated helper UI when stable

### Suggested renames

- No new large-scale renaming should happen before split and ownership clarity improve.
- Future renames should prefer ownership clarity:
  - Shell
  - Template
  - Component
  - Preset
  - Asset

## Recommended Directory Actions

### Keep

- `designer/`
- `runtime/`
- `shared/`
- `src/`
- `docs/architecture/`
- `docs/design/`
- `docs/product/`

### Merge or tighten

- tighten ownership between `runtime/assets/`, `shared/resources/`, and top-level `assets/`
- tighten ownership between active product QML and top-level `qml/`

### Future archive or retirement candidates

- `qml/` if confirmed legacy/demo-only
- unowned or duplicated top-level assets after classification
- old validation materials if active/archive separation is introduced

## Priority

### P0: must handle first

- Continue splitting [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- Clarify ownership of top-level [qml](/f:/workspace/scada/huayan/qml)
- Clarify product-path versus validation-path language across repo docs
- Keep Shell / Template / Component / Preset boundaries explicit in new code
- Keep formal runtime monitoring assets under explicit runtime-owned subgroups instead of one flat icon root
- Continue moving Designer-owned helper QML from `src/components/` to `designer/qml/components/`

## 已完成的真实迁移动作

- `DesignerInfoCard.qml`
  - 已从 `src/components/` 迁到 `designer/qml/components/`
- `DesignerPresetStatusCards.qml`
  - 本轮新建在 `designer/qml/components/`
  - 承接 `DesignerShell.qml` 中的预设状态说明卡片区

## 下一步建议

- 继续优先从 `DesignerShell.qml` 抽离资源浏览区、模板入口区或预设参数区。
- 当 `designer/qml/components/` 形成稳定 helper 集后，再评估 `src/` 向 `designer/qml/` 的正式根迁移节奏。
- `RuntimeProjectScene.qml` 暂保持现状，待 Designer 侧迁移再推进下一处小拆分。

### P1: should handle soon

- Split [runtime/RuntimeProjectScene.qml](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)
- Split the largest remaining frozen page templates at section level
- Introduce active/archive policy for [docs/validation](/f:/workspace/scada/huayan/docs/validation)
- Clarify asset ownership between `runtime/assets`, `shared/resources`, and top-level `assets`

### P2: later cleanup

- Reclassify or archive legacy demo/example trees
- Reduce remaining duplicate or weakly-owned documentation
- Revisit directory naming for deeper consistency after the major active files are smaller

## First Ongoing Governance Rule

Each normal feature or page round should land one small governance action alongside product work.

Examples:

- extract one repeated helper block from an oversized shell
- update one architecture doc to reflect the real entry path
- move one obviously misplaced validation or asset file into a clearer home
