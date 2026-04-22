# 组件库 Phase 2

## 1. 正式组件路径

- Designer：`designer/qml/components/`
- Runtime 基础壳：`runtime/qml/components/base/`
- Runtime 通用组件：`runtime/qml/components/common/`
- Runtime 页面组件：`runtime/qml/components/overview/` `runtime/qml/components/process/` `runtime/qml/components/video/`

## 2. 已进入正式体系的关键组件

- `DesignerBindingsActionsPanel`
- `DesignerWorkspacePane`
- `HyAlarmTable`
- `HyMetricCard`
- `HyPageHeader`
- `HyPanelSurface`
- `HyStatusCard`
- `HyStatusLight`
- `HySummaryStrip`
- `IndustrialVideoP0OperationsRail`

## 3. 设计系统接入原则

- 先收口正式路径，再继续做 `Hy*` 命名统一。
- 页面块优先复用基础壳与正式公共组件。
- `runtime/components/` 与 `runtime/qml/components/legacy/` 已退出正式组件体系。
