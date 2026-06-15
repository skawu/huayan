# Video Platform Integration Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

视频平台接入包定义摄像头、码流、录像状态和画面联动在 Huayan 中的接入规格。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 视频平台连接 | DataSourceModel |
| 摄像头状态 | TagModel |
| 视频窗口 | ComponentModel |
| 打开画面 | ActionModel |
| 在线状态 | AlarmModel |
| 码流状态趋势 | TrendModel |
| 接入诊断 | Diagnostics |

## 2. 标签模板

| 标签 | 类型 |
|---|---|
| `video.camera.online` | bool |
| `video.camera.streamQuality` | enum |
| `video.camera.recording` | bool |
| `video.camera.url` | string |
| `video.camera.quality` | enum |

## 3. 交付物

- DataSourceModel 模板。
- 摄像头 Tag 模板。
- 视频窗口动作模板。
- 接入诊断模板。
