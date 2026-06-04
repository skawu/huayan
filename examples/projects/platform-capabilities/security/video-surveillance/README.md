# 安防视频监控联动模板

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 场景说明

安防视频监控联动模板适用于工厂、园区、矿区的视频监控与 SCADA 联动场景。

## 最小工程结构

```
video-surveillance/
├── README.md           # 本文件
└── checklist.md        # 验证项
```

## 页面边界

| 页面 | 说明 |
|------|------|
| 视频总览 | 多路视频流、设备状态总览 |
| 告警联动 | 告警触发 → 关联视频弹出 |
| 设备控制 | 云台控制、录像回放 |
| 事件检索 | 告警事件列表与视频关联回放 |

## 点位清单

| tag 名 | 类型 | 说明 |
|--------|------|------|
| camera_1_status | string | 摄像头 1 状态 |
| camera_2_status | string | 摄像头 2 状态 |
| camera_1_stream | string | 摄像头 1 视频流 URL |
| camera_2_stream | string | 摄像头 2 视频流 URL |
| alarm_video_motion | bool | 视频移动侦测 |
| alarm_video_loss | bool | 视频信号丢失 |
| ptz_pan | int | 云台水平转角 |
| ptz_tilt | int | 云台垂直转角 |
| ptz_zoom | int | 云台变焦倍数 |
| record_status | string | 录像状态 |
| event_count | int | 当前事件数 |
| storage_usage | double | 存储使用率 |
