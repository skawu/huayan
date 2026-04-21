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
| Legacy components | runtime/components/ (deprecated) | Old components being migrated |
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
| Runtime legacy components | runtime/components/ | Legacy, DEPRECATED - only decrease |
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

### 4.2 Compatible Paths (只减不增)

- `src/DesignerShell.qml` - Designer legacy shell, being gradually extracted
- `runtime/RuntimeShell.qml` - Runtime legacy shell, preserved for compatibility
- `runtime/components/` - **DEPRECATED**: Active components being migrated to `runtime/qml/components/legacy/` and `runtime/qml/components/{subdir}/`

### 4.3 Legacy-Only Paths (待退役)

- `src/` (old QML/structure) - being compressed into `designer/qml/`
- `examples/projects/` root - now split into `regression/`, `v1/`, `experimental/`
- `tools/validation/Invoke-MvpRegression.ps1` (top-level wrapper) - implementation moved to `tools/validation/regression/`

## 5. Why Current Directory Structure Is Not Yet Fully Compliant

### Remaining Mapping Breakpoints

1. **`runtime/components/` is still actively used**: Templates import from `../components` which points to `runtime/components/`. Phase 2 migration partially addressed this, but 17 legacy components remain in active use.

2. **Deep relative path imports**: QML files use `../../../components` style imports instead of module imports via qmldir. This creates refactoring risk.

3. **DesignerShell.qml is still too large**: Despite extraction of `DesignerBottomPanel` and `DesignerCanvasToolbar`, it still contains significant inline implementation.

4. **examples/projects/ boundary clarification**: Previous phases only added README-level boundary definitions. PR-BL adds real V1 baseline sample files.

## 6. PR-BL Phase 2 Migration Resolved Breakpoints

1. **IndustrialStatusCard migrated**: `runtime/components/IndustrialStatusCard.qml` → `runtime/qml/components/legacy/`
2. **IndustrialRegionPanel already migrated**: existed in `runtime/qml/components/legacy/` from earlier phase
3. **Import path updated**: `IndustrialOverviewMainRegion.qml` now imports from `../../../qml/components/legacy` instead of `../../../components`
4. **V1 baseline sample created**: `examples/projects/v1/huayan-v1-baseline.huayan.json` - real file with 3 P0 pages
5. **Legacy-only constraint documented**: `runtime/components/` is now officially DEPRECATED, only-decrease

## 7. Import Stability Improvements (Phase 1)

### Before PR-BL

```
IndustrialOverviewMainRegion.qml:
import "../../../components" as IndustrialComponents

IndustrialTemplates:
import "../components" as IndustrialComponents

IndustrialDetailTemplate.qml:
import "../components" as IndustrialComponents
```

### After PR-BL

```
IndustrialOverviewMainRegion.qml:
import "../../../qml/components/legacy" as LegacyComponents   (for IndustrialRegionPanel)
import "../../../components" as IndustrialComponents          (for IndustrialStatusCard)

runtime/qml/components/legacy/IndustrialStatusCard.qml  (new location)
runtime/qml/components/legacy/IndustrialRegionPanel.qml (already existed)
```

## 8. Next Phase Priorities

1. Continue migrating remaining `runtime/components/` items to `runtime/qml/components/{subdir}/` based on active usage frequency
2. Create qmldir modules for `runtime/qml/components/{subdir}/` to enable module imports instead of relative paths
3. Continue extracting blocks from `DesignerShell.qml` into `designer/qml/components/`
4. Add more V1 sample pages to `examples/projects/v1/`
