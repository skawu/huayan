# 华颜 V1 仓库结构地图

## 1. 当前正式主路径

- `designer/qml/app/`
  - Designer 正式 QML root。
- `designer/qml/components/`
  - Designer 活跃实现主路径。
  - 当前已经承载工具栏、侧栏、状态栏、画布区、工作区容器等活跃区块。
- `runtime/qml/app/`
  - Runtime 正式 QML root。
- `runtime/qml/components/base/`
  - 基础产品化壳层与样式组件。
- `runtime/qml/components/common/`
  - 总览、视频、详情、流程共用组件主路径。
  - 当前已经承载 `IndustrialPageHeader`、`IndustrialAlarmTable`、`IndustrialMetricCard`、`IndustrialPanelSurface`、`IndustrialRegionPanel`、`IndustrialStatusCard`、`IndustrialSummaryStrip`、`IndustrialSideStatusPanel`、`IndustrialTrendPanel`、`IndustrialStatusLight`。
- `runtime/qml/components/process/`
  - 流程类正式组件主路径。
  - 当前承载 `IndustrialConveyorSegment`、`IndustrialEquipmentBlock`、`IndustrialFlowConnector`、`IndustrialSiloUnit`。
- `runtime/qml/components/overview/`
  - 总览页正式组件主路径。
- `runtime/qml/components/video/`
  - 视频页正式组件主路径。
- `shared/core/`
  - `ProjectDocument`、Binding / Action、Metadata Registry 主路径。
- `examples/projects/regression/`
  - 正式 regression 样例主路径。
- `examples/projects/v1/`
  - 正式 V1 交付样例主路径。
- `tools/product/`
  - 产品构建、install、package、pipeline 主路径。
- `tools/validation/`
  - smoke、regression、encoding 检查主路径。

## 2. `src/` PR-BV 收官结果

### 2.1 src/ 现在只剩什么

- `src/DesignerShell.qml`
  - **现状**：最薄入口壳
  - **职责**：
    - 主应用窗口容器
    - 编排与状态管理
    - 状态连接与信号转发
    - 主流程与生命周期编排
  - **关键特性**：仅承载 ApplicationWindow、主状态属性、生命周期函数
  - **已不再包含**：
    - 大段活跃 UI 实现（已迁至 designer/qml/components/）
    - 数据目录定义（templateCatalog, libraryCatalog 等）
    - 组件工厂函数（已模块化）

### 2.2 已迁出的活跃实现块

所有以下实现块已完全迁出到 `designer/qml/components/`：

- `DesignerHeaderToolBar` → 顶部工具栏
- `DesignerSideNavPanel` → 左侧导航面板
- `DesignerStatusBar` → 底部状态栏
- `DesignerCanvasPanel` → 画布主区域
- `DesignerWorkspacePane` → 工作区三栏容器
- `DesignerInspectorPanel` → 右侧检查器面板
- `DesignerBottomPanel` → 底部输出面板
- `DesignerLibraryPanel` → 库存列表
- `DesignerProjectPanel` → 项目设置
- `DesignerPropertiesPanel` → 属性编辑
- `DesignerBindingsActionsPanel` → 绑定与动作编辑
- 其他活跃区块

### 2.3 src/components/ 当前状态

- **已清空**：不再保留任何活跃实现或兼容文件
- **定位**：已完全退役
- **说明**：所有曾经在此的实现均已迁往 designer/qml/components/

## 3. `runtime/components/` PR-BV 收官结果

### 3.1 当前状态

- **已清空**：不再保留任何活跃实现文件
- **定位**：已完全退役
- **说明**：所有曾经在此的实现均已迁往 `runtime/qml/components/` 下的正式子目录

### 3.2 迁移目标

所有 `runtime/components/` 下的历史实现已迁往：
- `runtime/qml/components/base/` - 基础产品壳
- `runtime/qml/components/common/` - 通用组件
- `runtime/qml/components/process/` - 流程类组件
- `runtime/qml/components/overview/` - 总览类组件
- `runtime/qml/components/video/` - 视频类组件

## 4. `runtime/qml/components/legacy/` PR-BV 收官结果

### 4.1 当前状态

- **已清空**：不再保留任何活跃实现文件
- **定位**：已完全退役
- **说明**：所有曾经在此的实现均已下沉到正式主路径

### 4.2 迁移完毕

旧的 `runtime/qml/components/legacy/` 组件已完全下沉到：
- `runtime/qml/components/common/` - 共用组件
- `runtime/qml/components/process/` - 流程类组件
- `runtime/qml/components/overview/` - 总览类组件
- `runtime/qml/components/video/` - 视频类组件

## 5. 本轮 PR-BS-FIX 真实收口结果

### 5.1 Designer

- `src/DesignerShell.qml` 继续维持薄壳。
- 活跃三栏工作区已经落在 `designer/qml/components/DesignerWorkspacePane.qml`。

### 5.2 Runtime

- 从旧路径和 legacy 继续迁出：
  - `IndustrialMetricCard`
  - `IndustrialPanelSurface`
  - `IndustrialRegionPanel`
  - `IndustrialEventList`
  - `IndustrialStatusCard`
  - `IndustrialStatusLight`
  - `IndustrialSummaryStrip`
  - `IndustrialSideStatusPanel`
  - `IndustrialTrendPanel`
- overview / video / detail / process 模板已改为直接使用正式 `common / process / video` 路径。

### 5.3 样例与交付

- `examples/projects/v1/huayan-v1-baseline.huayan.json` 继续作为正式 V1 样例。
- `examples/projects/regression/` 继续作为 regression 主路径。

## 6. 哪些已经不再是活跃主路径

- `src/` 中除 `DesignerShell.qml` 以外的外层活跃实现
- `runtime/components/`
- `runtime/qml/components/legacy/`

## 7. 当前最后遗留项

1. `src/DesignerShell.qml` 仍需继续缩薄，但已不是大块实现承载点。
2. 仍有部分历史文档引用 `runtime/components/`、`runtime/qml/components/legacy/`，需要后续统一修订。
3. deploy 链仍有 `dxcompiler/dxil` 告警，需要后续补齐。

## 8. 下一轮优先级

1. 继续削薄 `src/DesignerShell.qml`
2. 继续清理历史文档中的旧路径表述
3. 继续提升 `examples/projects/v1/` 正式样例的交付质量
