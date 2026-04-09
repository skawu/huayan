# Qt 6 / CMake 目标工程结构

## 文档目的

本文档说明项目当前工程结构与 Qt 6 / CMake / QML module 规范的差距，以及目标目录结构与迁移优先级。

## 当前主要问题

- 当前仓库同时暴露了多个看起来像 QML 根目录的路径：
  - `src/`
  - `runtime/`
  - `qml/`
- `resources.qrc` 仍偏向总装式收录，模块边界不够清楚。
- 大型 QML 文件仍然同时承担：
  - Shell 职责
  - 组装职责
  - 验证便利职责
- `qml.exe` 验证路径虽然已经文档化，但目录结构本身仍容易让人误解成正式产品路径。

## 当前与目标工程形态的偏差

### 已经具备的部分

- 顶层 [CMakeLists.txt](/f:/workspace/scada/huayan/CMakeLists.txt) 已经管理整个工作区。
- [designer/CMakeLists.txt](/f:/workspace/scada/huayan/designer/CMakeLists.txt) 和 [runtime/CMakeLists.txt](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) 已明确区分两个正式产品目标。
- Runtime 已经具备较清楚的 `templates / components / assets` 结构。

### 仍然偏离的部分

- `src/` 作为 Designer 活跃 QML 根，名称过于泛化。
- `runtime/` 同时承担运行时入口、QML 根、模板和组件，密度偏高。
- 顶层 `qml/` 仍保留“看起来像正式根”的误导性。
- 顶层 `assets/` 与 `runtime/assets/`、`shared/resources/` 的归属边界仍不够清楚。

## 目标目录树建议

- `designer/`
  - `src/`
    - Designer C++ 启动与控制器
  - `qml/`
    - Designer 自有 QML 根与辅助组件
- `runtime/`
  - `src/`
    - Runtime C++ 启动
  - `qml/`
    - 未来 Runtime 正式 QML 根
  - `components/`
    - Runtime 页面构成块
  - `templates/`
    - Runtime 页面模板
  - `assets/`
    - Runtime 正式资源
- `shared/`
  - 真正共享的 QML / C++ / 资源
- `docs/`
  - 架构、设计、产品、验证

## 各区域最终职责

### `designer/`

- Designer 正式产品路径
- Designer C++ 与 Designer 自有 QML 的最终归属方向

### `runtime/`

- Runtime 正式产品路径
- Runtime 页面、组件、资源的最终归属方向

### `src/`

- 当前仍是 Designer 临时活跃 QML 根
- 不应继续增长为泛用 QML 桶目录

### `qml/`

- 当前不应再视为正式产品根
- 后续应在 `legacy / demo / archive` 中明确归类

### `assets/`

- 当前顶层 `assets/` 归属不清
- 后续应明确退役、迁移到 `runtime/assets/`，或迁到 `shared/resources/`

### `docs/`

- `docs/architecture/`：工程结构、入口、命名、拆分计划
- `docs/design/`：视觉基线与语义规则
- `docs/product/`：P0 页面推进文档
- `docs/validation/`：验证材料

## 正式产品路径与验证路径

### 正式产品路径

- `designer/src/designer_entry.cpp -> qrc:/src/DesignerShell.qml`
- `runtime/src/main.cpp -> qrc:/runtime/RuntimeShell.qml`

### 开发验证路径

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`

`qml.exe` 路径仅用于 smoke-test，不代表正式产品架构。

## 当前已落地

- Designer 活跃小块已开始迁到 `designer/qml/components/`
  - [designer/qml/components/DesignerInfoCard.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerInfoCard.qml)
  - [designer/qml/components/DesignerPresetStatusCards.qml](/f:/workspace/scada/huayan/designer/qml/components/DesignerPresetStatusCards.qml)
- Runtime 活跃场景小块已开始从 `RuntimeProjectScene.qml` 迁出：
  - [runtime/components/RuntimeValidationStage.qml](/f:/workspace/scada/huayan/runtime/components/RuntimeValidationStage.qml)

## 迁移优先级

### P0

- 统一正式入口与验证入口的口径
- 继续拆分 `DesignerShell.qml`
- 继续拆分 `RuntimeProjectScene.qml`
- 不再让顶层 `qml/` 被误认为正式产品根

### P1

- 推进 `src/` 向 `designer/qml/` 的正式归属迁移
- 推进 Runtime 更明确的模块化打包
- 继续收口资源归属

### P2

- 处理顶层 `assets/`
- 处理 legacy/demo 目录
- 进一步评估 `qt_add_qml_module` 的正式落地路径