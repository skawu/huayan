# 华颜 V1 必需基础组件

## 1. 基础壳组件

- `HyPanelContainer`
- `HyInfoCard`
- `HyStatusBadge`
- `HyAlertStripItem`
- `HyMetricCardBase`

## 2. Runtime 公共组件

- `HyPageHeader`
- `HyMetricCard`
- `HyAlarmTable`
- `HyPanelSurface`
- `HyStatusCard`
- `HyStatusLight`
- `HySummaryStrip`

## 3. Designer 正式组件

- `DesignerWorkspacePane`
- `DesignerCanvasPanel`
- `DesignerInspectorPanel`
- `DesignerBindingsActionsPanel`

## 4. 命名收口策略

- 正式公共基础组件优先向 `Hy*` 收口
- 元数据与样例工程里的 `Industrial*` 暂时保留为兼容 kind
- 后续继续把核心活跃实现逐步迁到统一品牌命名
