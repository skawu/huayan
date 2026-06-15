# 通讯视频融合 Scenario Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

通讯视频融合场景包定义扩音电话、广播分区、摄像头、视频节点、通讯链路和告警联动的工程模型组合。

## 1. 技术映射

| 套件内容 | Huayan 技术对象 |
|---|---|
| 通讯视频总览页面 | PageModel |
| 电话、摄像头、区域节点组件 | ComponentModel |
| 在线、离线、码流、分区、链路状态 | TagModel |
| 状态、图标、视频窗口、区域颜色 | BindingModel |
| 视频弹窗、区域导航、告警联动 | ActionModel |
| 通讯异常、视频异常、链路异常 | AlarmModel |
| 在线率、码流状态、链路状态趋势 | TrendModel |
| 视频平台、语音平台、消息接入 | DataSourceModel |

## 2. 页面模板

1. 通讯视频总览。
2. 工作面视频分布。
3. 广播分区状态。
4. 摄像头详情。
5. 链路诊断。

## 3. 标签组

| 标签组 | 示例 |
|---|---|
| 摄像头 | `video.longwall.camera01.online`、`video.longwall.camera01.streamQuality` |
| 电话 | `voice.longwall.phone01.online`、`voice.longwall.phone01.zone` |
| 分区 | `voice.zone.longwall.active`、`voice.zone.belt.active` |
| 链路 | `comm.edge.node01.online`、`comm.edge.node01.quality` |

## 4. 设备包引用

- `device-packs/camera.md`
- `device-packs/speaker-phone.md`

## 5. 接入包引用

- `integration-packs/video-platform.md`
- `integration-packs/mqtt.md`

## 6. 交付物

- 通讯视频融合页面模板。
- 视频与语音设备模板。
- 链路诊断模板。
- 告警联动动作模板。
