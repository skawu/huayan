# 工厂产线监控模板

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 场景说明

工厂产线监控模板适用于离散制造、流水线生产的实时监控与 OEE 分析。

## 最小工程结构

```
production-line/
├── README.md           # 本文件
└── checklist.md        # 验证项
```

## 页面边界

| 页面 | 说明 |
|------|------|
| 产线总览 | 产线拓扑、节拍、产出总览 |
| 设备状态 | 各工位设备状态、故障分布 |
| OEE 分析 | 可用率、性能、质量 OEE 仪表板 |
| 质量追溯 | 不良品统计、缺陷趋势 |

## 点位清单

| tag 名 | 类型 | 说明 |
|--------|------|------|
| line_speed | double | 产线速度 |
| cycle_time | double | 节拍时间 |
| total_output | int | 总产出 |
| good_count | int | 良品数 |
| defect_count | int | 不良品数 |
| station_1_status | string | 工位 1 状态 |
| station_2_status | string | 工位 2 状态 |
| machine_temp | double | 设备温度 |
| machine_vibration | double | 设备振动 |
| oee_availability | double | OEE 可用率 |
| oee_performance | double | OEE 性能 |
| oee_quality | double | OEE 质量 |
| alarm_machine_fault | bool | 设备故障告警 |
