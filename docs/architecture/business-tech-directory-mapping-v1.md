# Business / Technical / Directory Mapping V1

## 1. Purpose

This document connects three views: Business Architecture, Technical Architecture, and Repository Directory Structure. The goal is to make it clear which business capability maps to which technical layer, and which directories serve which purpose.

## 2. Business Domain → Technical Layer Mapping

### 2.1 Engineering Configuration Domain

| Business Concept | Technical Layer | Description |
|-----------------|-----------------|-------------|
| Project creation/editing | Designer / DesignerApp.qml | Engineering editing入口 |
| Component insertion | ComponentMetadata / ComponentMetadataRegistry | Component library registration |
| Binding configuration | BindingModel / ProjectDocument | Binding data model |
| Action configuration | ActionModel / ProjectDocument | Action data model |
| Project save/load | ProjectDocument / JSON serialization | File I/O主链 |
| Sample projects | examples/projects/ | Sample engineering files |

### 2.2 Runtime Monitoring Domain

| Business Concept | Technical Layer | Description |
|-----------------|-----------------|-------------|
| Project loading | RuntimeProjectScene.qml / RuntimeApp.qml | Runtime入口 |
| Component rendering | runtime/qml/components/ + runtime/templates/ | QML component instantiation |
| Binding execution | RuntimeProjectScene / binding execution chain | Tag → expression → property |
| Action execution | RuntimeProjectScene / action execution chain | Event → trigger → payload |
| Status display | HyStatusBadge / IndustrialStatusLight | Visual status indicators |
| Alarm display | HyAlarmTableRow / IndustrialAlarmTable | Alarm list rendering |

### 2.3 Component & Page Domain

| Business Concept | Technical Layer | Description |
|-----------------|-----------------|-------------|
| Basic components | runtime/qml/components/base/ | HyPanelContainer, HyInfoCard, etc. |
| Phase 2 components | runtime/qml/components/phase2/ | HySectionHeader, HySummaryRailItem, etc. |
| Overview components | runtime/qml/components/overview/ | IndustrialOverviewHeaderSection, etc. |
| Video components | runtime/qml/components/video/ | IndustrialVideoP0HeaderSection, etc. |
| Legacy components | runtime/qml/components/legacy/ | Migrated from runtime/components/，含qmldir模块定义 |
| Legacy components (old) | runtime/components/ (DEPRECATED) | 旧路径，只减不增 |
| Design tokens | runtime/qml/theme/HyDesignTokens.qml | Runtime token entries |
| Shared tokens | shared/designtokens/HySharedDesignTokens.qml | Designer/Runtime shared tokens |

### 2.4 Data Binding & Action Domain

| Business Concept | Technical Layer | Description |
|-----------------|-----------------|-------------|
| Binding model | shared/core/binding/ | BindingModel, expression evaluation |
| Action model | shared/core/action/ | ActionModel, trigger/payload execution |
| Component metadata | shared/core/metadata/ | ComponentMetadata, metadata registry |

### 2.5 Delivery & Deployment Domain

| Business Concept | Technical Layer | Description |
|-----------------|-----------------|-------------|
| Build | CMake + tools/product/ | CMake configure/build/install |
| Smoke test | tools/validation/smoke/ | Designer/Runtime short verification |
| Regression | tools/validation/regression/ | Full regression validation |
| Encoding check | tools/validation/ | UTF-8 BOM validation |
| Package | tools/product/Invoke-Package.ps1 | ZIP artifact generation |

## 3. Technical Layer → Directory Mapping

### 3.1 Designer

| Technical Component | Directory | Status |
|--------------------|-----------|--------|
| Designer C++ entry | designer/src/ | Formal |
| Designer QML app root | designer/qml/app/ | Formal |
| Designer components | designer/qml/components/ | Formal |
| Designer header toolbar | designer/qml/components/DesignerHeaderToolBar.qml | Formal (PR-BM拆出) |
| Designer status bar | designer/qml/components/DesignerStatusBar.qml | Formal (PR-BM拆出) |
| Designer side nav panel | designer/qml/components/DesignerSideNavPanel.qml | Formal (PR-BM拆出) |
| Designer inspector panel | designer/qml/components/DesignerInspectorPanel.qml | Formal (PR-BO拆出) |
| Designer left panel | designer/qml/components/DesignerLeftPanel.qml | Formal (PR-BP拆出) |
| Designer template entry | designer/qml/components/DesignerTemplateEntryPanel.qml | Formal |
| Designer bindings/actions | designer/qml/components/DesignerBindingsActionsPanel.qml | Formal |
| Designer bottom panel | designer/qml/components/DesignerBottomPanel.qml | Formal |
| Designer canvas toolbar | designer/qml/components/DesignerCanvasToolbar.qml | Formal |
| Designer shell (legacy) | src/DesignerShell.qml | Legacy, shrinking |

### 3.2 Runtime

| Technical Component | Directory | Status |
|--------------------|-----------|--------|
| Runtime C++ entry | runtime/src/ | Formal |
| Runtime QML app root | runtime/qml/app/ | Formal |
| Runtime base components | runtime/qml/components/base/ | Formal |
| Runtime Phase 2 components | runtime/qml/components/phase2/ | Formal |
| Runtime overview components | runtime/qml/components/overview/ | Formal |
| Runtime video components | runtime/qml/components/video/ | Formal |
| Runtime legacy components (migrated) | runtime/qml/components/legacy/ | Formal (含qmldir模块定义) |
| Runtime legacy components (old) | runtime/components/ | Legacy, DEPRECATED - only decrease |
| Runtime templates | runtime/templates/ | Formal |
| Runtime tokens | runtime/qml/theme/ | Formal |

### 3.3 Shared / Core

| Technical Component | Directory | Status |
|--------------------|-----------|--------|
| Shared design tokens | shared/designtokens/ | Formal |
| Component metadata | shared/core/metadata/ | Formal |
| Binding core | shared/core/binding/ | Formal |
| Action core | shared/core/action/ | Formal |
| Project document | shared/core/document/ | Formal |

### 3.4 Validation & Product

| Technical Component | Directory | Status |
|--------------------|-----------|--------|
| Build scripts | tools/product/ | Formal |
| Smoke validation | tools/validation/smoke/ | Formal |
| Regression validation | tools/validation/regression/ | Formal |
| Encoding validation | tools/validation/ | Formal |
| Core validation lib | tools/validation/core/ | Formal |

## 4. Directory Status Classification

### 4.1 Formal Paths (只增不减)

- `designer/src/`
- `designer/qml/app/`
- `designer/qml/components/`
- `runtime/src/`
- `runtime/qml/app/`
- `runtime/qml/components/base/`
- `runtime/qml/components/phase2/`
- `runtime/qml/components/overview/`
- `runtime/qml/components/video/`
- `runtime/qml/components/legacy/` (含qmldir模块定义)
- `runtime/qml/theme/`
- `runtime/templates/`
- `shared/designtokens/`
- `shared/core/metadata/`
- `shared/core/binding/`
- `shared/core/action/`
- `examples/projects/regression/` (formal regression samples)
- `examples/projects/v1/` (V1 baseline samples)
- `tools/product/`
- `tools/validation/`
- `build/` (顶层构建目录，唯一允许的构建目录)

### 4.2 Compatible Paths (只减不增)

- `src/DesignerShell.qml` - Designer legacy shell, being gradually extracted
- `runtime/RuntimeShell.qml` - Runtime legacy shell, preserved for compatibility
- `runtime/components/` - **DEPRECATED**: Active components being migrated to `runtime/qml/components/legacy/` and `runtime/qml/components/{subdir}/`

### 4.3 Legacy-Only Paths (待退役)

- `src/` (old QML/structure) - being compressed into `designer/qml/`
- `examples/projects/` root - now split into `regression/`, `v1/`, `experimental/`
- `tools/validation/Invoke-MvpRegression.ps1` (top-level wrapper) - implementation moved to `tools/validation/regression/`

## 5. PR-BO Migration Resolved Breakpoints

### 5.1 Build Directory Rule Enforcement

1. **Top-level build/ only**: All scripts now use only `build/` as the single build directory
2. **Build scripts updated**: `Invoke-LocalBuild.ps1`, `Invoke-ProductPipeline.ps1` now default to `build/`
3. **Validation scripts updated**: `Invoke-DesignerSmoke.ps1`, `Invoke-RuntimeSmoke.ps1`, `Invoke-MvpRegression.ps1` now use `build/install`
4. **Documentation updated**: `v1-build-run-package-guide.md` examples now use only `build/`
5. **No sub-build directories**: Forbidden: `build/pr-*`, `build/*-pipeline`, `build/product-*`, any other sub-build directories

### 5.2 Designer Shell Extraction

1. **DesignerInspectorPanel**: Extracted from DesignerShell.qml → `designer/qml/components/DesignerInspectorPanel.qml`
2. **DesignerShell.qml**: Now uses `DesignerComponents.DesignerInspectorPanel` instead of inline code

### 5.3 Runtime Legacy Migration

1. **IndustrialMetricCard**: `runtime/components/` → `runtime/qml/components/legacy/IndustrialMetricCard.qml`
2. **IndustrialSummaryStrip**: `runtime/components/` → `runtime/qml/components/legacy/IndustrialSummaryStrip.qml`
3. **IndustrialTrendPanel**: `runtime/components/` → `runtime/qml/components/legacy/IndustrialTrendPanel.qml`
4. **IndustrialVideoP0JointBand**: `runtime/components/` → `runtime/qml/components/legacy/IndustrialVideoP0JointBand.qml`
5. **legacy/qmldir**: Expanded to include all 17 migrated components with module definition
6. **resources.qrc**: Updated to use only `runtime/qml/components/legacy/` paths, removed all `runtime/components/` references

### 5.4 V1 Sample Project Enhancement

1. **Unified naming**: 统一项目标题/页面标题/标签命名（中文正式命名）
2. **Page roles defined**: 3 张 P0 页角色明确（role 字段）
3. **Enhanced bindingModels**: 15+ 个 binding models 分布在 overview/video/detail 页面
4. **Enhanced actionModels**: 8+ 个 action models（switchPage, showDetail）
5. **Expanded tags**: 9 个项目标签（plant_status, alarm_count, motor_speed, valve_position, tank_level, energy_kwh, temperature, humidity, pressure）

### 5.5 Clean Repository Enforcement

1. **Final git status requirement**: Must show clean working tree
2. **Build directory cleanup**: Old build subdirectories removed
3. **No temporary files**: All temporary/debug files removed

## 6. PR-BP Migration Resolved Breakpoints

### 6.1 Designer Shell Extraction

1. **DesignerLeftPanel**: Extracted from DesignerShell.qml → `designer/qml/components/DesignerLeftPanel.qml`
2. **DesignerShell.qml**: Now uses `DesignerComponents.DesignerLeftPanel` instead of inline code

### 6.2 Overview/Video QMLDIR Module Imports

1. **QMLDIR updates**: Updated `runtime/qml/components/overview/qmldir` and `runtime/qml/components/video/qmldir`
2. **Template imports**: Modified `IndustrialOverviewP0Template.qml` and `IndustrialVideoP0Template.qml` to use module imports instead of relative paths

### 6.3 Clean Repository Check Scripting

1. **Pipeline integration**: Added git status check at the end of `tools/product/Invoke-ProductPipeline.ps1`
2. **Automated verification**: Ensures clean repository status after pipeline execution

### 6.4 V1 Sample Project Further Enhancement

1. **Additional tags**: Added `production_rate`, `efficiency`, `uptime_hours` to enrich bindingModels

### 6.5 Runtime Legacy Reduction

1. **IndustrialVideoP0JointBand**: Migrated from `runtime/qml/components/legacy/` → `runtime/qml/components/video/IndustrialVideoP0JointBand.qml`
2. **QMLDIR update**: Added IndustrialVideoP0JointBand to `runtime/qml/components/video/qmldir`
3. **Template update**: Modified `IndustrialVideoP0Template.qml` to use VideoComponents import instead of IndustrialComponents

## 7. Import Stability Improvements

### Before PR-BO

```
resources.qrc contained references to runtime/components/
```

### After PR-BO

```
All runtime components now referenced via runtime/qml/components/legacy/
legacy/qmldir defines module Huayan.Runtime.Legacy with 17 components
```

## 7. Next Phase Priorities

1. Continue compressing `src/DesignerShell.qml` by extracting remaining inline blocks
2. Complete migration of any remaining `runtime/components/` items
3. Enable module imports via qmldir for overview/video components
4. Continue expanding V1 sample project with more binding/action scenarios
5. Enforce clean repository status in CI/CD pipeline
