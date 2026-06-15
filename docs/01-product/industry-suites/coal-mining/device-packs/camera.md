# 摄像头 Device Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

摄像头设备包定义摄像头在 Huayan 中的组件、标签、绑定、动作和接入模板。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 摄像头图元 | ComponentModel |
| 在线、码流、录像状态 | TagModel |
| 图标、颜色、窗口状态 | BindingModel |
| 打开视频、跳转区域、查看详情 | ActionModel |
| 视频状态异常、数据源异常 | AlarmModel |
| 在线率、码流状态趋势 | TrendModel |
| 视频平台接入 | DataSourceModel |

## 2. 标签模板

| 标签 | 类型 |
|---|---|
| `camera.online` | bool |
| `camera.streamQuality` | enum |
| `camera.recording` | bool |
| `camera.quality` | enum |

## 3. 动作模板

- 打开视频窗口。
- 打开摄像头详情。
- 跳转关联场景页面。
