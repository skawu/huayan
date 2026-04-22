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

## 2. `src/` 当前只剩什么

- `src/DesignerShell.qml`
  - 当前只保留：
    - 编排
    - 状态连接
    - 主流程桥接
    - 最薄兼容壳
- 已迁出的活跃实现：
  - `DesignerHeaderToolBar`
  - `DesignerSideNavPanel`
  - `DesignerStatusBar`
  - `DesignerCanvasPanel`
  - `DesignerWorkspacePane`
  - `DesignerInspectorPanel`
  - `DesignerBottomPanel`

## 3. `runtime/components/` 当前只剩什么

- 仓库已不再保留活跃实现文件。
- 当前代码主链已经不再从 `runtime/components/` 取运行时组件。
- 该路径现在只应视为：
  - 已退役路径
  - 仅可能在历史文档中出现
  - 不再承担 V1 主实现

## 4. `runtime/qml/components/legacy/` 当前只剩什么

- 仓库已不再保留活跃主实现文件。
- 旧的 `runtime/qml/components/legacy/` 组件已进一步下沉到：
  - `runtime/qml/components/common/`
  - `runtime/qml/components/process/`
  - `runtime/qml/components/video/`
- `runtime/qml/components/legacy/` 现在只应被视为：
  - 已退役兼容路径
  - 历史文档中的说明对象
  - 不再是活跃主路径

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
