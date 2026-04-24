# 华颜 V1.0.0.0 基础控件覆盖清单

## 1. 覆盖目标
V1.0.0.0 目标不是补齐所有高级控件，而是覆盖常见工业监控页面的基础组合能力。

## 2. 控件清单与状态

| 类型 | 代表组件 | 状态 | 备注 |
| --- | --- | --- | --- |
| 页面标题 / Header | `IndustrialOverviewHeaderSection`、`IndustrialVideoP0HeaderSection` | Done | 主样例与场景样例已使用 |
| 指标卡 / Metric Card | `IndustrialMetricCard` | Done | 支持数值展示 |
| 状态卡 / Status Card | `IndustrialStatusCard` | Done | 支持状态文本展示 |
| 状态灯 / Status Light | `IndustrialStatusLight` | Done | 已在组件库可用 |
| 告警表 / Alarm Table | `IndustrialAlarmTable` | Done | 支持 `rows` 数组驱动 |
| 汇总条 / Summary Strip | `IndustrialSummaryStrip` | Done | 支持数组摘要项 |
| 信息面板 / Panel Surface | `IndustrialPanelSurface` | Done | 作为容器基类可用 |
| 视频块 / Video Tile | `IndustrialVideoTile` | Done | 视频联合场景已使用 |
| 设备块 / Equipment Block | `IndustrialEquipmentBlock` | In Progress | 已有组件，场景覆盖待增加 |
| 输送线 / Conveyor Segment | `IndustrialConveyorSegment` | In Progress | 已有组件，后续增强交互 |
| 料仓/罐体 / Silo Unit | `IndustrialSiloUnit` | In Progress | 已有组件，后续增强属性 |
| 流程连接 / Flow Connector | `IndustrialFlowConnector` | In Progress | 已有组件，后续补模板覆盖 |
| 操作按钮 / Action Entry | `HyActionEntry`（本轮新增） | Done | 最小可用交互入口 |
| 趋势/曲线占位 / Trend Panel | `IndustrialTrendPanel` | Done | 支持趋势占位与摘要值 |
| 数据字段对 / Labeled Value | `HyLabeledValue`（本轮新增） | Done | 最小字段对展示能力 |

## 3. 本轮补齐项（PR-CC）
1. `HyActionEntry` 完成可用化 Phase 1：
   - 支持 `label / statusText / actionId / actionName / disabled`
   - 支持 hover/pressed/disabled 基础反馈
2. `HyLabeledValue` 完成可用化 Phase 1：
   - 支持 `label / value / unit / status / emphasis`
   - 支持状态点颜色与数值强调显示
3. 两者已进入 `runtime/qml/components/common/` 正式路径并注册到 `ComponentMetadata`。
4. 场景样例已接入：
   - `conveyor-line-monitoring.huayan.json`
   - `pump-station-monitoring.huayan.json`
   - `power-environment-monitoring.huayan.json`
5. Designer Library 已可识别 `IndustrialActionEntry` 与 `IndustrialLabeledValue`。

## 4. 后续收口方向
1. 按场景样例持续提升 `Equipment/Conveyor/Silo/Connector` 的模板覆盖率。
2. 继续把常见字段编辑与操作模式映射到组件元数据。
