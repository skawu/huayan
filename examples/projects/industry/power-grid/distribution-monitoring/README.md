# 电力配电监控模板

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 场景说明

电力配电监控模板适用于变电站、配电室、环网柜等场景的实时监控。

## 最小工程结构

```text
distribution-monitoring/
├── README.md           # 本文件
└── checklist.md        # 验证项
```

## 页面边界

| 页面 | 说明 |
|------|------|
| 配电总览 | 一次接线图、母线电压、总负荷 |
| 馈线监控 | 各馈线电流、功率、开关状态 |
| 变压器监控 | 变压器温度、档位、负载率 |
| 告警列表 | 过流、过压、欠压、跳闸告警 |

## 点位清单

| tag 名 | 类型 | 说明 |
|--------|------|------|
| bus_voltage_u | double | 母线电压 U 相 |
| bus_voltage_v | double | 母线电压 V 相 |
| bus_voltage_w | double | 母线电压 W 相 |
| total_power | double | 总有功功率 |
| feeder_1_current | double | 馈线 1 电流 |
| feeder_2_current | double | 馈线 2 电流 |
| transformer_temp | double | 变压器温度 |
| transformer_tap | int | 变压器档位 |
| breaker_1_status | string | 断路器 1 状态 |
| breaker_2_status | string | 断路器 2 状态 |
| alarm_overcurrent | bool | 过流告警 |
| alarm_overvoltage | bool | 过压告警 |
| alarm_undervoltage | bool | 欠压告警 |
| alarm_trip | bool | 跳闸告警 |
