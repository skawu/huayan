# 华颜 V1.0.0.0 基础控件覆盖清单

## 1. 覆盖目标
V1.0.0.0 重点是“开箱可用”的基础控件组合能力，不追求一次性覆盖全部高级控件。

## 2. 控件清单与状态
| 类型 | 代表组件 | 状态 | 说明 |
| --- | --- | --- | --- |
| 页面标题 / Header | `IndustrialOverviewHeaderSection`、`IndustrialVideoP0HeaderSection` | Done | 主样例与场景样例可用 |
| 指标卡 / Metric Card | `IndustrialMetricCard` | Done | 支持 `title/value/unit/status/trend/emphasis` |
| 状态卡 / Status Card | `IndustrialStatusCard` | Done | 支持 `title/status/subtitle/severity` |
| 状态灯 / Status Light | `IndustrialStatusLight` | Done | 基础状态反馈可用 |
| 告警表 / Alarm Table | `IndustrialAlarmTable` | Done | 支持 `array/object` 行数据输入 |
| 汇总条 / Summary Strip | `IndustrialSummaryStrip` | Done | 支持 `array/object` 汇总项输入 |
| 信息面板 / Panel Surface | `IndustrialPanelSurface` | Done | 作为基础容器可用 |
| 视频块 / Video Tile | `IndustrialVideoTile` | Done | 支持标题、状态、告警数量、信号占位 |
| 设备块 / Equipment Block | `IndustrialEquipmentBlock` | In Progress | 可用，后续补场景覆盖 |
| 输送线 / Conveyor Segment | `IndustrialConveyorSegment` | In Progress | 可用，后续补交互细节 |
| 料仓/罐体 / Silo Unit | `IndustrialSiloUnit` | In Progress | 可用，后续补更多属性 |
| 流程连接 / Flow Connector | `IndustrialFlowConnector` | In Progress | 可用，后续补模板覆盖 |
| 操作入口 / Action Entry | `HyActionEntry` | Done | 支持 `actionId/actionName/disabled` |
| 趋势面板 / Trend Panel | `IndustrialTrendPanel` | Done | 趋势占位与摘要可用 |
| 数据字段对 / Labeled Value | `HyLabeledValue` | Done | 支持 `label/value/unit/status/emphasis` |

## 3. 本轮（PR-CE）增强
1. `IndustrialMetricCard`：补齐默认属性和状态/趋势展示。
2. `IndustrialStatusCard`：补齐状态、副标题、严重级别展示。
3. `IndustrialAlarmTable`：增强 `rows` 的 `array/object` 兼容。
4. `IndustrialSummaryStrip`：增强 `items` 的 `array/object` 兼容。
5. `IndustrialVideoTile`：补齐 `alarmCount` 与 `hasSignal` 行为。
6. `HyActionEntry`、`HyLabeledValue`：默认值与样例使用效果增强。

## 4. 与 Designer 同步
1. metadata 可编辑字段覆盖以上关键属性。
2. Library 分类按“数据展示 / 状态反馈 / 操作入口 / 告警列表 / 视频监控 / 工业设备”展示。
3. Inspector 对关键字段支持编辑并回写工程文件。
