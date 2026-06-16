# 煤矿综采样板工程 ProjectDocument 说明

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Pair: N/A
> Issue: #703

本文说明 `examples/industry-suites/coal-mining/longwall-demo/coal-mining-longwall-demo.project.json` 的工程模型结构，以及该结构与 Huayan 技术对象之间的关系。

## 1. 文件定位

`examples/industry-suites/coal-mining/longwall-demo/coal-mining-longwall-demo.project.json` 是煤矿综采工作面 Demo Package 的样板工程资产。该文件用于指导后续实现工程加载、页面展示、数据绑定、动作联动、报警趋势和诊断输出。

该文件兼容现有最小 Project Schema 的顶层字段，并增加套件化扩展区。

## 2. 兼容现有最小 Project Schema

| 字段 | 来源 | 说明 |
|---|---|---|
| `schemaVersion` | Project Schema | 工程模型版本。 |
| `projectId` | Project Schema | 工程标识。 |
| `name` | Project Schema | 工程名称。 |
| `entryPageId` | Project Schema | Runtime 首个加载页面。 |
| `designResolution` | Project Schema | Designer 画布尺寸。 |
| `tags` | Project Schema | Runtime 标签列表。 |
| `pages` | Project Schema | 页面列表。 |
| `theme` | Project Schema | 视觉主题。 |

## 3. 兼容现有最小 Page Schema

每个 PageModel 使用以下字段：

| 字段 | 说明 |
|---|---|
| `id` | 页面标识。 |
| `title` | 页面标题。 |
| `width` | 页面宽度。 |
| `height` | 页面高度。 |
| `background` | 页面背景。 |
| `items` | 页面组件实例。 |

每个组件实例使用以下字段：

| 字段 | 说明 |
|---|---|
| `id` | 页面内组件标识。 |
| `type` | 组件类型。 |
| `x` / `y` | 组件位置。 |
| `width` / `height` | 组件尺寸。 |
| `properties` | 组件属性。 |

## 4. 套件扩展区

| 扩展区 | 技术对象 | 说明 |
|---|---|---|
| `suite` | Industry Suite | 记录套件、场景和版本。 |
| `dataSources` | DataSourceModel | 定义 Mock、Modbus、MQTT、视频平台等数据源。 |
| `bindings` | BindingModel | 定义 Tag 到组件属性的映射。 |
| `actions` | ActionModel | 定义页面跳转、弹窗和视频动作。 |
| `alarms` | AlarmModel | 定义状态提示和质量提示。 |
| `trends` | TrendModel | 定义曲线组和时间窗口。 |
| `diagnostics` | Diagnostics | 定义诊断输出范围。 |
| `delivery` | Delivery Package | 定义套件、场景和验证清单引用。 |

## 5. 套件映射关系

| ProjectDocument 区域 | 来源 |
|---|---|
| `suite` | `../suite.md` |
| `pages` | `../scenarios/longwall-face.md` |
| `components` | `../device-packs/shearer.md`、`../device-packs/belt-conveyor.md`、`../device-packs/camera.md`、`../device-packs/speaker-phone.md` |
| `tags` | `../tag-naming.md` |
| `dataSources` | `../integration-packs/mock.md`、`../integration-packs/video-platform.md` |
| `bindings` | Demo Package 内的样板绑定。 |
| `actions` | Demo Package 内的页面跳转、弹窗和视频动作。 |
| `alarms` | Demo Package 内的状态提示和质量提示。 |
| `trends` | Demo Package 内的趋势样板。 |
| `diagnostics` | `../delivery/validation-checklist.md` |

## 6. 样板页面

| PageModel | 说明 |
|---|---|
| `coal.longwall.overview` | 综采工作面总览。 |
| `coal.longwall.trends` | 综采趋势页面。 |
| `coal.diagnostics` | 运行诊断页面。 |

## 7. 样板组件

| 组件 | 组件类型 | 说明 |
|---|---|---|
| `item-shearer` | `CoalShearer` | 采煤机。 |
| `item-scraper-current` | `IndustrialMetricCard` | 刮板机电流。 |
| `item-belt` | `BeltConveyor` | 主运皮带。 |
| `item-camera01` | `CameraNode` | 工作面摄像头。 |
| `item-phone01` | `SpeakerPhoneNode` | 扩音电话。 |
| `item-ch4` | `IndustrialMetricCard` | 工作面气体浓度。 |
| `item-diagnostics` | `DiagnosticsPanel` | 诊断面板。 |

## 8. 样板 Tag

Tag 命名遵循 `../tag-naming.md`。

| Tag | 说明 |
|---|---|
| `coal.longwall.production.shearer.position` | 采煤机位置。 |
| `coal.longwall.production.shearer.running` | 采煤机运行状态。 |
| `coal.longwall.production.scraper.current` | 刮板机电流。 |
| `coal.belt.transport.main001.running` | 主运皮带运行状态。 |
| `coal.video.comm.camera01.online` | 摄像头在线状态。 |
| `coal.voice.comm.phone01.online` | 扩音电话在线状态。 |
| `coal.longwall.env.ch4.value` | 工作面气体浓度。 |
| `coal.longwall.production.shearer.quality` | 采煤机数据质量。 |

## 9. 实现约束

- Runtime 必须能读取最小 Project Schema 字段。
- Runtime 可按扩展区逐步实现 DataSource、Binding、Action、Alarm、Trend 和 Diagnostics。
- 未实现的扩展区不得影响最小页面加载。
- Binding、Action、Alarm、Trend 的实现应以本文样板结构为输入契约。

## 10. 交付关系

该样板工程引用：

- `../suite.md`
- `../scenarios/longwall-face.md`
- `../tag-naming.md`
- `../delivery/validation-checklist.md`
