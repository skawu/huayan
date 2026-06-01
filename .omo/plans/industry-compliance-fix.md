# Industry Deliverables Compliance Fix

## TL;DR

> Fix documentation system + development system compliance issues in industry deliverables produced by the previous work plan.
>
> **Scope**: 12 industry plan docs, 19 QML scene files, 16 data.js mock files
> **Fix Categories**: Doc status headers, file naming, directory location, QDoc headers, section markers, mock data format, Qt.resolvedUrl()
>
> **Estimated Effort**: Medium
> **Parallel Execution**: YES - 3 waves

---

## Context

### Original Request

The user requires that all newly added industry materials conform to Huayan's project documentation system and development system standards.

### Compliance Audit Summary

**Documentation Issues:**
1. Status header `Status: 规范` (Chinese) → must be English `draft`
2. Missing `> Pair:` and `> Issue:` header fields
3. Missing `_CN.md` suffix in file names
4. `docs/industry-plans/` not a canonical numbered directory → must move to `docs/01-product/industry-plans/`

**Development Issues:**
5. All 19 QML files missing `/*! \qmltype ... \brief ... */` QDoc headers
6. All 19 QML files missing `/* ----- Section ----- */` structural markers
7. Missing `Qt.resolvedUrl()` for safe path resolution in QML
8. Mock data in `.js` (CommonJS) format instead of `.json` (XMLHttpRequest-compatible)

---

## Work Objectives

### Core Objective
Fix all compliance issues in industry deliverables to match Huayan's documentation system and development system standards.

### Concrete Deliverables
- 12 doc headers fixed with proper Status/Pair/Issue fields
- 12 docs renamed with `_CN.md` suffix
- 12 docs moved to `docs/01-product/industry-plans/`
- 19 QML files with QDoc headers + section markers + Qt.resolvedUrl()
- 16 data.js files converted to data.json

### Must Have
- Doc status values use proper English terms (`draft`)
- All docs have `> Pair:` and `> Issue:` fields
- File naming uses `_CN.md` suffix
- All docs located in `docs/01-product/industry-plans/`
- All QML files have `/*! \qmltype ... */` QDoc block after pragma
- All QML files have `/* ----- Section ----- */` markers
- Data loading uses `Qt.resolvedUrl()` for paths
- Mock data is `.json` format

### Must NOT Have
- No changes to doc content beyond headers and metadata
- No changes to QML logic or UI layout
- No changes to .omo/ tracking files
- No changes to resources.qrc or .hy files
- No changes outside industry-plans/ docs and industry QML/data files

---

## Execution Strategy

### Wave 1: Documentation Headers (parallel)
Fix all 12 doc headers, rename files to `_CN.md`, move to canonical directory.

### Wave 2: QML Code Compliance (parallel, 3 groups)
Add QDoc headers, section markers, and Qt.resolvedUrl() to all 19 QML files.

### Wave 3: Mock Data Format + Commit
Convert 16 data.js → data.json, commit all changes to feat/industry-biz-plan-prototype branch, push.

---

## TODOs

- [ ] 1. Fix 9 standard-format doc headers

  **What to do**:
  Files: coal-mining-biz-plan.md, cement-biz-plan.md, discrete-manufacturing-biz-plan.md, food-beverage-biz-plan.md, non-ferrous-biz-plan.md, oil-gas-biz-plan.md, pharma-biz-plan.md, transportation-biz-plan.md, water-biz-plan.md
  Replace the header block:
  ```
  > Status: 规范
  > Language: CN
  > Maintainer: Project Owner
  > Last updated: 2026-05-30
  ```
  With:
  ```
  > Status: draft
  > Language: CN
  > Maintainer: Project Owner
  > Last updated: 2026-05-30
  > Pair: N/A
  > Issue: N/A
  ```

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Can run all 9 in parallel. Wave 1.

- [ ] 2. Fix chemical-biz-plan.md custom header

  **What to do**: Replace the custom header (lines 3-7) with:
  ```
  > Status: draft
  > Language: CN
  > Maintainer: AI Agent
  > Last updated: 2026-05-30
  > Pair: N/A
  > Issue: N/A
  ```

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 1.

- [ ] 3. Fix power-grid-biz-plan.md partial header

  **What to do**: Replace:
  ```
  > Status: planning
  > Maintainer: Project Owner
  > Last updated: 2026-05-30
  > 数据来源: `examples/projects/industry/power-grid/` — PG-01 配电监控、PG-02 变电站/升压站监控
  ```
  With:
  ```
  > Status: draft
  > Language: CN
  > Maintainer: Project Owner
  > Last updated: 2026-05-30
  > Pair: N/A
  > Issue: N/A
  > 数据来源: `examples/projects/industry/power-grid/` — PG-01 配电监控、PG-02 变电站/升压站监控
  ```

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 1.

- [ ] 4. Fix steel-biz-plan.md custom header

  **What to do**: Replace the custom header (lines 3-7) with:
  ```
  > Status: draft
  > Language: CN
  > Maintainer: Project Owner
  > Last updated: 2026-05-30
  > Pair: N/A
  > Issue: N/A
  ```

  Note: The original contained 行业分类, 优先级, 前缀 info. These are already covered in the doc body (§1.1), so safe to remove from header.

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 1.

- [ ] 5. Rename all 12 docs with _CN.md suffix + move to docs/01-product/industry-plans/

  **What to do**:
  - Create directory: docs/01-product/industry-plans/
  - For each file in docs/industry-plans/, copy to new name: `{name}_CN.md` in docs/01-product/industry-plans/
  - Then delete the old docs/industry-plans/ directory
  
  File mapping:
  - docs/industry-plans/coal-mining-biz-plan.md → docs/01-product/industry-plans/coal-mining-biz-plan_CN.md
  - docs/industry-plans/chemical-biz-plan.md → docs/01-product/industry-plans/chemical-biz-plan_CN.md
  - docs/industry-plans/steel-biz-plan.md → docs/01-product/industry-plans/steel-biz-plan_CN.md
  - docs/industry-plans/power-grid-biz-plan.md → docs/01-product/industry-plans/power-grid-biz-plan_CN.md
  - docs/industry-plans/cement-biz-plan.md → docs/01-product/industry-plans/cement-biz-plan_CN.md
  - docs/industry-plans/discrete-manufacturing-biz-plan.md → docs/01-product/industry-plans/discrete-manufacturing-biz-plan_CN.md
  - docs/industry-plans/food-beverage-biz-plan.md → docs/01-product/industry-plans/food-beverage-biz-plan_CN.md
  - docs/industry-plans/non-ferrous-biz-plan.md → docs/01-product/industry-plans/non-ferrous-biz-plan_CN.md
  - docs/industry-plans/oil-gas-biz-plan.md → docs/01-product/industry-plans/oil-gas-biz-plan_CN.md
  - docs/industry-plans/pharma-biz-plan.md → docs/01-product/industry-plans/pharma-biz-plan_CN.md
  - docs/industry-plans/transportation-biz-plan.md → docs/01-product/industry-plans/transportation-biz-plan_CN.md
  - docs/industry-plans/water-biz-plan.md → docs/01-product/industry-plans/water-biz-plan_CN.md
  - docs/industry-plans/review-report.md → docs/01-product/industry-plans/review-report_CN.md
  - docs/industry-plans/final-review-report.md → docs/01-product/industry-plans/final-review-report_CN.md
  
  Update all internal cross-references in the docs to point to new paths.
  Delete old docs/industry-plans/ directory after copy.

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: NO - depends on tasks 1-4 completing first (header fixes must be done pre-move). Wave 1 (sequential after 1-4).

- [ ] 6. Add QDoc headers to QML files (Group A: 5 coal-mining + 2 chemical)

  **What to do**: For each `*Scene.qml` file, after the `pragma ComponentBehavior: Bound` line and before `import` lines, insert a QDoc documentation header:
  
  ```qml
  /*!
      \qmltype GasMonitoringScene
      \brief 煤矿瓦斯安全监控场景 - Gas monitoring overview with CH4, CO, wind speed, etc.
      
      Multi-page industry prototype scene for coal mining gas safety monitoring (AQ 1029-2019).
      Displays real-time sensor data for CH4 concentration, CO, wind speed, temperature,
      negative pressure, and feed/interlock status.
      
      Pages: Overview (P0) → Process (P1) → Detail (P2)
      Data source: mock/data.json loaded via XMLHttpRequest
  */
  ```
  
  Customize each QDoc header with the correct scene name, industry, description, and pages.
  
  Files:
  - coal-mining/gas-monitoring/GasMonitoringScene.qml
  - coal-mining/ventilation/VentilationScene.qml
  - coal-mining/drainage/DrainageScene.qml
  - coal-mining/safety-monitoring/SafetyMonitoringScene.qml
  - coal-mining/belt-conveyor/BeltConveyorScene.qml
  - chemical/reactor-monitoring/ReactorScene.qml

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 2.

- [ ] 7. Add QDoc headers to QML files (Group B: steel + power-grid + water)

  **What to do**: Same pattern as task 6. Add QDoc headers.
  
  Files:
  - steel/rolling-monitoring/RollingMonitoringScene.qml
  - steel/production-line/ProductionLineScene.qml
  - power-grid/substation-monitoring/SubstationScene.qml
  - water/water-treatment/WaterScene.qml

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 2.

- [ ] 8. Add QDoc headers to QML files (Group C: remaining 9 files)

  **What to do**: Same pattern as task 6. Add QDoc headers.
  
  Files:
  - transportation/tunnel-monitoring/TunnelScene.qml
  - discrete-manufacturing/production-line/ProductionLineScene.qml
  - oil-gas/pipeline-monitoring/PipelineScene.qml
  - pharmaceutical/reactor-monitoring/PharmaScene.qml
  - food-beverage/FoodBeverageScene.qml
  - building-materials-cement/CementScene.qml
  - non-ferrous-metals/NonFerrousScene.qml
  - coal-mining/ventilation-gas/VentilationScene.qml (old path, skip if duplicate)
  - coal-mining/pump-station/DrainageScene.qml (old path, skip if duplicate)

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 2.

- [ ] 9. Add section markers to QML files (Group A + B: 10 files from tasks 6-7)

  **What to do**: After QDoc header and imports, add structural markers throughout each file:
  
  After imports, before root Item:
  ```
  /* ----- Scene root ----- */
  ```
  
  Before data model properties:
  ```
  /* ----- Data model ----- */
  ```
  
  Before UI layout components:
  ```
  /* ----- Appearance ----- */
  ```
  
  Before data loading section:
  ```
  /* ----- Data loading ----- */
  ```
  
  Before Component.onCompleted or page navigation:
  ```
  /* ----- Page navigation ----- */
  ```

  Files: Same 10 as tasks 6 + 7.

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 2 (can be combined with tasks 6-7 into same agent dispatch).

- [ ] 10. Add section markers to QML files (Group C: remaining files)

  **What to do**: Same as task 9, for remaining QML files.
  
  Files: Same as task 8.

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 2.

- [ ] 11. Add Qt.resolvedUrl() to QML data loading paths

  **What to do**: In each QML file, find property declarations that reference JSON/data file paths and wrap them with `Qt.resolvedUrl()`.
  
  Pattern to find: `property string .*Path: ".*\.(json|data)"` or similar data path properties.
  
  Change from:
  ```qml
  property string sceneJsonPath: "gas-monitoring-scene.json"
  ```
  To:
  ```qml
  property string sceneJsonPath: Qt.resolvedUrl("gas-monitoring-scene.json")
  ```
  
  Also fix any XMLHttpRequest usage from plain path to use the resolved property.

  Files: All 19 QML files.

  **Recommended Agent Profile**: deep

  **Parallelization**: YES - Wave 2 (can be combined with QDoc/section tasks).

- [ ] 12. Convert data.js → data.json (16 files)

  **What to do**: For each data.js file:
  1. Read the JS file
  2. Extract the `module.exports = { ... }` object
  3. Convert to pure JSON (remove JS syntax: module.exports, comments, trailing commas, function calls like Date.now())
  4. Write as data.json in the same directory
  
  Key conversions needed:
  - `module.exports = { data: { ... } }` → `{ "data": { ... } }`
  - `Date.now()` → fixed timestamp
  - Remove JS comments `//` 
  - Remove trailing commas
  
  Files (16):
  - coal-mining/gas-monitoring/mock/data.js
  - coal-mining/ventilation/mock/data.js
  - coal-mining/drainage/mock/data.js
  - coal-mining/safety-monitoring/mock/data.js
  - steel/rolling-monitoring/mock/data.js
  - steel/production-line/mock/data.js
  - power-grid/substation-monitoring/mock/data.js
  - chemical/reactor-monitoring/mock/data.js
  - water/water-treatment/mock/data.js
  - transportation/tunnel-monitoring/mock/data.js
  - discrete-manufacturing/production-line/mock/data.js
  - oil-gas/pipeline-monitoring/mock/data.js
  - building-materials-cement/data.js
  - food-beverage/data.js
  - non-ferrous-metals/data.js
  - pharmaceutical/data.js

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: YES - Wave 3.

- [ ] 13. Commit and push all changes

  **What to do**:
  1. `git status` to verify all changed files
  2. `git add` all modified/new files (excluding .omo/)
  3. `git commit -m "fix(industry): 合规修正 - 文档体系 + 开发体系合规"`
  4. `git push origin feat/industry-biz-plan-prototype`

  **Recommended Agent Profile**: unspecified-high

  **Parallelization**: NO - depends on all previous tasks. Wave 3 (final).

---

## Final Verification

- [ ] F1. Verify all 12 doc headers have correct Status/Pair/Issue
- [ ] F2. Verify all files moved to docs/01-product/industry-plans/ with _CN.md suffix
- [ ] F3. Verify all 19 QML files have QDoc headers + section markers
- [ ] F4. Verify all 16 data.json files are valid JSON
- [ ] F5. Verify git diff shows no unintended changes
