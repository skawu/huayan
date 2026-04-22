# 华颜 V1 仓库结构地图

## 1. 当前正式主路径

### 1.1 Designer

- `designer/src/`
  - Designer C++ 正式入口与控制器桥接。
- `designer/qml/app/`
  - Designer 正式 QML root。
- `designer/qml/components/`
  - Designer 活跃实现主路径。
  - 当前正式组件包含：
    - `DesignerHeaderToolBar.qml`
    - `DesignerStatusBar.qml`
    - `DesignerLeftPanel.qml`
    - `DesignerInspectorPanel.qml`
    - `DesignerCanvasPanel.qml`
    - `DesignerWorkspacePane.qml`
    - 其它拆出的工具栏、底部面板、模板入口与状态卡组件。

### 1.2 Runtime

- `runtime/src/`
  - Runtime C++ 正式入口。
- `runtime/qml/app/`
  - Runtime 正式 QML root 与模板解析入口。
- `runtime/qml/components/base/`
  - 产品化基础组件主路径。
- `runtime/qml/components/common/`
  - 总览页、视频页与旧模板共享的正式公共组件路径。
  - 本轮新增：
    - `IndustrialPageHeader.qml`
    - `IndustrialAlarmTable.qml`
- `runtime/qml/components/overview/`
  - 总览页正式组件路径。
- `runtime/qml/components/video/`
  - 视频页正式组件路径。
  - 本轮新增：
    - `IndustrialVideoTile.qml`
- `runtime/qml/components/legacy/`
  - 兼容迁移层，只减不增。

### 1.3 Shared / Tools / Examples

- `shared/`
  - ProjectDocument、BindingModel、ActionModel、Metadata Registry 与共享设计资源。
- `tools/product/`
  - configure / build / install / package / pipeline 正式产品链。
- `tools/validation/`
  - smoke / regression / encoding check 正式验证链。
- `examples/projects/regression/`
  - 正式回归样例路径。
- `examples/projects/v1/`
  - 正式 V1 交付样例路径。
- `examples/projects/experimental/`
  - 临时或实验样例路径。

## 2. 当前兼容保留路径

- `src/DesignerShell.qml`
  - 当前仍是 Designer 最外层兼容壳。
  - 仅允许继续缩薄，不允许再把活跃实现塞回 `src/`。
- `runtime/RuntimeShell.qml`
  - Runtime 兼容入口。
- `runtime/qml/components/legacy/`
  - 旧组件迁移缓冲层，当前仍有 `IndustrialStatusCard`、`IndustrialSummaryStrip`、`IndustrialMetricCard` 等待后续继续迁走。

## 3. 待退役路径

- `runtime/components/`
  - 明确为待退役旧路径。
  - 只减不增，不允许新增活跃组件。
- `src/`
  - 目标是只保留最薄入口与兼容桥接，不再承载活跃实现。

## 4. 本轮 PR-BQ 真实结构动作

### 4.1 `src/` 继续外层迁移

- 新增 `designer/qml/components/DesignerWorkspacePane.qml`
- 将 `src/DesignerShell.qml` 中原本直接承载的三栏工作区编排整体下沉到正式路径。
- `DesignerShell.qml` 继续缩成：
  - 顶层状态
  - 主流程函数
  - 兼容壳与连接桥接

### 4.2 legacy 退役 Phase 2

- 从 `runtime/qml/components/legacy/` 正式迁出：
  - `IndustrialPageHeader.qml`
  - `IndustrialAlarmTable.qml`
  - `IndustrialVideoTile.qml`
- 新的正式落点：
  - `runtime/qml/components/common/IndustrialPageHeader.qml`
  - `runtime/qml/components/common/IndustrialAlarmTable.qml`
  - `runtime/qml/components/video/IndustrialVideoTile.qml`
- 同步更新：
  - `resources.qrc`
  - `shared/core/metadata/componentmetadata.cpp`
  - `runtime/qml/components/legacy/qmldir`
  - overview / video 活跃组件与旧模板引用

### 4.3 overview / video 模块化导入推进

- `runtime/qml/components/common/qmldir` 已建立，形成公共组件模块边界。
- `runtime/qml/components/video/qmldir` 已补入 `IndustrialVideoTile`。
- overview / video 活跃组件开始改为：
  - `../common`
  - `video` 自身正式组件
- 减少了对 `legacy` 中表头、告警表、视频卡片的直接依赖。

### 4.4 正式 V1 样例工程继续提升

- 正式样例仍固定为：
  - `examples/projects/v1/huayan-v1-baseline.huayan.json`
- 本轮补强：
  - 更明确的项目标题、页面标题与角色说明
  - 更像正式工业场景的 tags
  - 更明确的结构化 `bindingModels`
  - 更明确的结构化 `actionModels`
  - Runtime install 后可直接加载验证

## 5. `src/` 当前剩余活跃负担

- `src/DesignerShell.qml`
  - 仍保留大量状态属性、主流程函数、工程文件与交互桥接。
  - 但三栏工作区编排已迁出，体量继续下降。

## 6. 当前拖慢 V1 交付的路径

1. `src/DesignerShell.qml`
   - 仍是最大历史负担，后续优先继续缩薄。
2. `runtime/components/`
   - 旧路径尚未清空。
3. `runtime/qml/components/legacy/`
   - 仍有一批组件需要继续正式化迁移。

## 7. 下一轮迁移优先级

1. 继续把 `src/DesignerShell.qml` 中剩余活跃区块下沉到 `designer/qml/components/`
2. 继续从 `runtime/qml/components/legacy/` 迁出 `IndustrialStatusCard`、`IndustrialSummaryStrip`、`IndustrialMetricCard`
3. 继续减少旧模板对 `runtime/components/` 的依赖
4. 继续提升 `examples/projects/v1/` 的正式交付属性
