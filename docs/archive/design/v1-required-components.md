> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# 华颜 V1.0.0.0 基础控件覆盖清单

## 1. 覆盖目标
V1.0.0.0 重点是"开箱可用"的基础控件组合能力，不追求一次性覆盖全部高级控件。

## 2. 控件清单与状态
| 类型 | 代表组件 | 状态 | 资源接入 | 说明 |
| --- | --- | --- | --- | --- |
| 页面标题 / Header | `IndustrialOverviewHeaderSection`、`IndustrialVideoP0HeaderSection` | Done | 已接入 shared/resources/ | 主样例与场景样例可用 |
| 指标卡 / Metric Card | `IndustrialMetricCard` | Done | 已接入 shared/resources/ | 支持 `title/value/unit/status/trend/emphasis` |
| 状态卡 / Status Card | `IndustrialStatusCard` | Done | 已接入 shared/resources/ | 支持 `title/status/subtitle/severity` |
| 状态灯 / Status Light | `IndustrialStatusLight` | Done | 已接入 `ic_status_normal`、`ic_status_abnormal` | 基础状态反馈可用 |
| 告警表 / Alarm Table | `IndustrialAlarmTable` | Done | 已接入 `ic_alarm`、`ic_alarm_ack` | 支持 `array/object` 行数据输入 |
| 汇总条 / Summary Strip | `IndustrialSummaryStrip` | Done | 已接入 shared/resources/ | 支持 `array/object` 汇总项输入 |
| 信息面板 / Panel Surface | `IndustrialPanelSurface` | Done | 已接入 shared/resources/ | 作为基础容器可用 |
| 视频块 / Video Tile | `IndustrialVideoTile` | Done | 已接入 `ph_video`、`dev_camera`、`ic_alarm`、`ic_status_normal` | 支持标题、状态、告警数量、信号占位 |
| 设备块 / Equipment Block | `IndustrialEquipmentBlock` | Done | 已接入 `dev_crusher` | 可用，后续补场景覆盖 |
| 输送线 / Conveyor Segment | `IndustrialConveyorSegment` | Done | 已接入 `dev_conveyor` | 可用，后续补交互细节 |
| 料仓/罐体 / Silo Unit | `IndustrialSiloUnit` | Done | 已接入 `dev_silo` | 可用，后续补更多属性 |
| 流程连接 / Flow Connector | `IndustrialFlowConnector` | Done | 已接入 `proc_flow_arrow` | 可用，后续补模板覆盖 |
| 操作入口 / Action Entry | `HyActionEntry` | Done | 已接入 shared/resources/ | 支持 `actionId/actionName/disabled` |
| 趋势面板 / Trend Panel | `IndustrialTrendPanel` | Done | 已接入 `proc_flow_arrow`、`ph_trend_bg` | 趋势占位与摘要可用 |
| 数据字段对 / Labeled Value | `HyLabeledValue` | Done | 已接入 shared/resources/ | 支持 `label/value/unit/status/emphasis` |

## 3. 资源接入说明
所有组件使用的图标、占位图、背景等视觉资源均来自 `shared/resources/` 主路径，Designer 和 Runtime 共用同一套资源体系。具体资源映射见 `docs/06-design/resource-system-v1.md`。

## 4. 与 Designer 同步
1. metadata 可编辑字段覆盖以上关键属性。
2. Library 分类按"数据展示 / 状态反馈 / 操作入口 / 告警列表 / 视频监控 / 工业设备"展示。
3. Inspector 对关键字段支持编辑并回写工程文件。
