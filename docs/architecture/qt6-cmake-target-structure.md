# Qt 6 / CMake 目标工程结构

## 文档目的

本文档定义 Huayan 项目向 Qt 6 / CMake / QML module 规范收口时的目标结构，并明确正式产品路径、开发验证路径、安装部署链和后续迁移优先级。

## 当前结构的主要问题

- `src/` 仍然承担 Designer 的活跃 QML 根，名称过泛，容易和正式模块路径混淆。
- `runtime/` 同时承担 Runtime 入口、QML 根、模板、组件、资源，职责边界还不够清晰。
- 顶层 `qml/` 与顶层 `assets/` 仍保留历史包袱，容易被误认为正式产品路径。
- `resources.qrc` 仍偏总装式收录，虽然已经开始收口，但模块边界还没有完全清晰。
- install / deploy / package 之前缺少统一策略，导致默认 install 前缀容易落入系统目录。

## 与 Qt 6 / CMake / QML module 规范的偏差

- 正式应用入口已经在 `designer/src/` 和 `runtime/src/`，但历史兼容壳仍停留在 `src/DesignerShell.qml` 与 `runtime/RuntimeShell.qml`。
- 活跃 QML root 已开始迁向 `designer/qml/app/` 与 `runtime/qml/app/`，但历史实现还未完全下沉到各自模块目录。
- Runtime 已有 `components/` 与 `templates/` 分层，但还需要继续把场景 helper、验证态块等职责拆出。
- 打包链刚进入第一版骨架阶段，尚未形成完整平台分发结构。

## 目标目录树建议

```text
designer/
  src/          # Designer C++ 启动与控制器
  qml/
    app/        # Designer 正式活跃 QML root
    components/ # Designer 活跃辅助组件

runtime/
  src/          # Runtime C++ 启动
  qml/
    app/        # Runtime 正式活跃 QML root
  components/   # Runtime 页面构成块
  templates/    # Runtime 页面模板
  assets/       # Runtime 正式资源

shared/
  components/   # 真正共享的 QML 组件
  resources/    # 真正共享的资源

docs/
  architecture/
  design/
  product/
  validation/
```

## 各区域最终职责

### app / C++ 入口

- `designer/src/designer_entry.cpp`
- `runtime/src/main.cpp`
- `shared/core/project/`
  - 当前工程模型代码骨架正式归属
- `shared/core/metadata/`
  - 当前组件元数据入口正式归属

### src

- 当前仅保留为 Designer 兼容壳与历史实现目录。
- 后续不应继续扩张为泛用活跃目录。

### qml

- 顶层 `qml/` 不应再视为正式产品根。
- 后续应明确标记为 `legacy/demo` 或逐步退役。

### assets

- 正式 Runtime 资源应收口到 `runtime/assets/`
- 真正共享资源应收口到 `shared/resources/`
- 顶层 `assets/` 后续应继续收口或退役。

### docs

- `docs/architecture/`：工程结构、入口、命名、拆分、安装部署与平台骨架
- `docs/design/`：产品视觉基线与工业语义规则
- `docs/product/`：P0 页面推进、收口、封板文档
- `docs/validation/`：验证材料与归档

## 正式产品路径 vs 开发验证路径

### 正式产品路径

- `designer/src/designer_entry.cpp -> qrc:/designer/qml/app/DesignerApp.qml`
- `runtime/src/main.cpp -> qrc:/runtime/qml/app/RuntimeApp.qml`
- 顶层 CMake 驱动 install / deploy / package

### 开发验证路径

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`

说明：

- `qml.exe` 路径只用于 smoke-test。
- 它不代表正式产品启动方式，也不应成为工程结构设计的依据。

## 已落地的收口动作

- `designer/qml/components/DesignerInfoCard.qml`
- `designer/qml/components/DesignerPresetStatusCards.qml`
- `designer/qml/components/DesignerTemplateEntryPanel.qml`
- `designer/qml/app/DesignerApp.qml`
- `runtime/qml/app/RuntimeApp.qml`
- `runtime/components/RuntimeValidationStage.qml`
- `runtime/components/RuntimeSceneViewport.qml`
- 监控类 SVG 已收口到 `runtime/assets/icons/monitoring/`
- 默认安装前缀已收口到 `build/install`
- Designer / Runtime 已接入第一版 deploy 脚本生成
- 顶层 CPack 骨架已建立
- `ProjectDocument / BindingModel / ActionModel` 已进入 `HuayanShared`

## 迁移优先级

### P0

- 继续拆分 `DesignerShell.qml`
- 继续拆分 `RuntimeProjectScene.qml`
- 继续把历史兼容壳逻辑从 `src/DesignerShell.qml` 和 `runtime/RuntimeShell.qml` 往正式 root 下沉
- 继续把 Designer 活跃小块迁入 `designer/qml/components/`
- 继续完善 install / deploy / package 主链
- 让工程模型从代码骨架进入 Designer / Runtime 接线阶段

### P1

- 推进 `src/` 到 `designer/qml/` 的正式根迁移
- 推进 Runtime 的 `qml/` 正式根设计
- 推进 `resources.qrc` 更清晰的模块化收录
- 推进 Windows / DEB / RPM 打包细化

### P2

- 处理顶层 `qml/`
- 处理顶层 `assets/`
- 继续收口历史 demo / example / 旧验证路径
