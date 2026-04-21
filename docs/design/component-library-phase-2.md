# 组件库 Phase 2

## 1. 目标
组件库不再停留在“页面里能复用一点的块”，而是服务于华颜 V1 商业化工业 SCADA 的统一产品化组件体系。

## 2. 当前基础层
- 共享令牌：`shared/designtokens/HySharedDesignTokens.qml`
- Runtime 令牌：`runtime/qml/theme/HyDesignTokens.qml`
- 基础组件：
  - `HyPanelContainer`
  - `HyInfoCard`
  - `HyStatusBadge`
  - `HyAlertStripItem`
  - `HyMetricCardBase`

## 3. 本轮新增/收口
- `DesignerBottomPanel`：接入共享令牌，替换硬编码边框、圆角、文字层级。
- `DesignerCanvasToolbar`：接入共享令牌，统一工具栏面板与按钮壳层。
- `IndustrialVideoP0JointBand`：接入运行时令牌，开始摆脱页面内硬编码视觉块。
- `IndustrialOverviewSummaryRail`、`IndustrialOverviewBottomSummary`：迁入 `runtime/qml/components/overview/`，进入正式活跃路径。

## 4. 活跃接入路径
- Designer 侧：优先接入 Inspector、工具栏、底部状态区。
- Runtime 侧：优先接入总览页、视频页中的摘要区、侧栏、联合监控带。

## 5. 下一步
1. 把更多活跃区块切到统一令牌。
2. 扩出 V1 必须组件清单。
3. 减少模板内直接写视觉块的比例。
