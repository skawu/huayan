# 华颜 V1 仓库结构地图

## 1. 已正式路径

### 1.1 Designer

- `designer/src/`
  - Designer C++ 入口与桥接控制器。
- `designer/qml/app/`
  - Designer 正式活跃 QML root。
- `designer/qml/components/`
  - Designer 正式活跃组件目录。
  - 当前主路径包含：
    - `DesignerHeaderToolBar.qml`
    - `DesignerStatusBar.qml`
    - `DesignerSideNavPanel.qml`
    - `DesignerLeftPanel.qml`
    - `DesignerInspectorPanel.qml`
    - `DesignerCanvasPanel.qml`
    - `DesignerCanvasToolbar.qml`
    - `DesignerBottomPanel.qml`
    - `DesignerTemplateEntryPanel.qml`
    - `DesignerBindingsActionsPanel.qml`

### 1.2 Runtime

- `runtime/src/`
  - Runtime C++ 入口。
- `runtime/qml/app/`
  - Runtime 正式活跃 QML root 与场景分发。
- `runtime/qml/components/base/`
  - 基础产品化组件。
- `runtime/qml/components/overview/`
  - 总览页正式组件。
- `runtime/qml/components/video/`
  - 视频页正式组件。
  - 当前明确主路径包含：
    - `IndustrialVideoP0HeaderSection.qml`
    - `IndustrialVideoP0WallSection.qml`
    - `IndustrialVideoP0OperationsRail.qml`
    - `IndustrialVideoP0JointBand.qml`
- `runtime/qml/components/legacy/`
  - 迁移缓冲层，只减不增。

### 1.3 Shared / Tools / Examples

- `shared/`
  - 共享设计令牌、ProjectDocument、BindingModel、ActionModel、Metadata Registry。
- `tools/product/`
  - configure / build / install / package / pipeline。
- `tools/validation/`
  - smoke / regression / encoding check。
- `examples/projects/regression/`
  - 正式回归样例。
- `examples/projects/v1/`
  - 正式 V1 交付样例。
- `examples/projects/experimental/`
  - 临时或实验样例。

## 2. 兼容保留路径

- `src/DesignerShell.qml`
  - 当前仍是 Designer 兼容壳。
  - 本轮继续缩薄，但还没有退役。
- `runtime/RuntimeShell.qml`
  - Runtime 兼容入口。
- `tools/validation/Invoke-MvpRegression.ps1`
  - 顶层兼容 wrapper，真实实现已在 `tools/validation/regression/`。

## 3. 待退役路径

- `runtime/components/`
  - 明确 DEPRECATED。
  - 禁止新增活跃组件。
  - 目标是后续轮次继续清空。
- `src/`
  - 目标是只保留最薄兼容层。
  - 活跃实现继续下沉到 `designer/qml/`。

## 4. 本轮 PR-BP-FIX 真实结构动作

### 4.1 `src/` 继续外层迁移

本轮新增：

- `designer/qml/components/DesignerCanvasPanel.qml`

本轮效果：

1. 中央视图区块从 `src/DesignerShell.qml` 下沉到正式路径。
2. `src/DesignerShell.qml` 不再直接承载页面标签栏、画布工具栏、画布视口和底部输出面板的大段实现。
3. `src/DesignerShell.qml` 进一步接近“编排/连接壳”。

### 4.2 Runtime 活跃链路继续脱 legacy

本轮调整：

1. `IndustrialVideoP0JointBand.qml`
   - 从 `runtime/qml/components/legacy/` 清出
   - 以 `runtime/qml/components/video/IndustrialVideoP0JointBand.qml` 为唯一正式主路径
2. `resources.qrc` 与 `shared/core/metadata/componentmetadata.cpp`
   - 已同步改到 `runtime/qml/components/video/IndustrialVideoP0JointBand.qml`

### 4.3 导入链与资源链稳定化

本轮继续收口：

1. 一批活跃 Runtime 组件资源路径改为 `qrc:/runtime/assets/...`
2. 减少 `runtime/qml/components/legacy/` 中对深层相对路径的依赖
3. 让 overview / video 活跃链路的正式路径更稳定

### 4.4 正式 V1 样例路径

正式 V1 样例仍固定为：

- `examples/projects/v1/huayan-v1-baseline.huayan.json`

它与回归样例的边界：

- `examples/projects/regression/`：用于自动回归
- `examples/projects/v1/`：用于正式交付样例和演示基线
- `examples/projects/experimental/`：用于临时实验

## 5. `src/` 当前剩余内容与优先级

### 当前仍留在 `src/` 的活跃/半活跃内容

- `DesignerShell.qml`
  - 仍保留大量状态、函数和连接逻辑
  - 仍是当前最大历史负担

### 当前已迁出的主块

- 头部工具栏
- 左侧导航栏
- 左侧面板
- 右侧检查器
- 底部状态栏
- 中央视图区块

### 下一轮优先迁移顺序

1. `DesignerShell.qml` 内剩余画布辅助逻辑
2. `DesignerShell.qml` 内剩余 Inspector / Project 连接逻辑
3. 继续把壳层内联行为改成组件信号编排

## 6. 下一轮整体迁移优先级

1. 继续压缩 `src/DesignerShell.qml`
2. 继续清理 `runtime/components/`
3. 继续扩大正式模块目录对活跃模板的覆盖
4. 继续提升 `examples/projects/v1/` 的正式交付含量
