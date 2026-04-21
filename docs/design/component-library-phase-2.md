# 组件库 Phase 2

## 1. 目标
组件库继续从“页面内可复用块”推进到“华颜 V1 商业化工业 SCADA 的正式组件体系”。

## 2. 当前基础层
- 共享令牌：`shared/designtokens/HySharedDesignTokens.qml`
- Runtime 令牌：`runtime/qml/theme/HyDesignTokens.qml`
- 基础组件：
  - `HyPanelContainer`
  - `HyInfoCard`
  - `HyStatusBadge`
  - `HyAlertStripItem`
  - `HyMetricCardBase`

## 3. 本轮前进
- Designer 活跃区块：`DesignerBindingsActionsPanel` 接入共享令牌，开始统一面板、边框、分组区块和输入壳层。
- Runtime 活跃区块：`IndustrialVideoP0OperationsRail` 接入 Runtime 令牌，减少手写颜色和硬编码边框。
- 路径收口：
  - `IndustrialOverviewHeaderSection`
  - `IndustrialOverviewKpiBand`
  - `IndustrialOverviewMainRegion`
  - `IndustrialVideoP0HeaderSection`
  - `IndustrialVideoP0WallSection`
  - `IndustrialVideoP0OperationsRail`
  已迁入正式 `runtime/qml/components/overview/` 与 `runtime/qml/components/video/`。

## 4. 当前活跃接入路径
- Designer：Inspector / 模板入口 / 工具栏 / 底部面板
- Runtime：总览页头部 / KPI / Main Region / Summary Rail / 视频页 Header / Wall / Operations Rail / Joint Band

## 5. 下一步
1. 继续让更多 Designer 活跃区块接入共享令牌。
2. 继续让 Runtime 活跃区块从 `runtime/components/` 下沉到正式路径。
3. 把 V1 必需组件清单继续转成真实基础组件与业务壳层。
