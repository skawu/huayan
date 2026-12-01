# Huayan Project Facts

## Repository

- GitHub: `skawu/huayan`
- Local default clone path: `<workspace>/huayan`
- Default branch: `main`
- Project type: Qt/QML + C++20 + CMake

## Build Environment (Windows)

- Qt: `C:/Qt/6.8.3/mingw_64`
- MinGW: `C:/Qt/Tools/mingw1310_64/bin`
- Ninja: `C:/Qt/Tools/Ninja/ninja.exe`
- CMake: system or Qt bundled

## Key Executables

- `build/bin/HuayanDesigner.exe` — main designer
- `build/bin/HuayanPrototypeReview.exe` — prototype review app

## Designer Modules by Priority

| Module | Priority | Baseline Path | Current Prototype Path |
|--------|----------|--------------|----------------------|
| overview | P0 | `docs/06-design/visual-baseline/designer/overview/` | `apps/designer/qml/app/HyDesignerOverviewPage.qml` |
| page-editor | P0 | `docs/06-design/visual-baseline/designer/page-editor/` | **missing** |
| binding-action | P0 | `docs/06-design/visual-baseline/designer/binding-action/` | `apps/designer/qml/components/DesignerBindingActionPrototype.qml` |
| device-model | P0 | `docs/06-design/visual-baseline/designer/device-model/` | `apps/designer/qml/components/DesignerDeviceModelPrototype.qml` |
| point-import | P0 | `docs/06-design/visual-baseline/designer/point-import/` | `apps/designer/qml/components/DesignerPointImportPrototype.qml` |
| device-library | P1 | `docs/06-design/visual-baseline/designer/device-library/` | `apps/designer/qml/app/HyDeviceLibraryPage.qml` |
| template-market | P2 | `docs/06-design/visual-baseline/designer/template-market/` | `apps/designer/qml/app/HyTemplateMarketPage.qml` |

## Prototype Review App

File: `apps/designer/qml/app/HyPrototypeReviewApp.qml`
Tabs: 设计器总览, 设备模型编辑器, 点表导入映射, 绑定与动作编辑器, Runtime 总览
