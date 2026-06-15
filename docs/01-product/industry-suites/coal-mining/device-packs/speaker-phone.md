# 扩音电话 Device Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

扩音电话设备包定义语音终端在 Huayan 中的组件、标签、绑定、动作和接入模板。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 电话图元 | ComponentModel |
| 在线、分区、广播状态、链路质量 | TagModel |
| 图标、颜色、分区状态 | BindingModel |
| 打开详情、跳转分区、联动画面 | ActionModel |
| 通讯状态异常、数据源异常 | AlarmModel |
| 在线率、分区状态趋势 | TrendModel |
| 语音平台接入 | DataSourceModel |

## 2. 标签模板

| 标签 | 类型 |
|---|---|
| `phone.online` | bool |
| `phone.zone` | string |
| `phone.broadcastState` | enum |
| `phone.linkQuality` | enum |
| `phone.quality` | enum |

## 3. 动作模板

- 打开电话详情。
- 跳转广播分区。
- 打开关联视频页面。
