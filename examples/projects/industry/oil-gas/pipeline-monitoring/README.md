# 油气站场监控模板

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 场景说明

油气站场监控模板适用于输油/输气管线、阀室、站场的实时监控。

## 最小工程结构

```
pipeline-monitoring/
├── README.md           # 本文件
└── checklist.md        # 验证项
```

## 页面边界

| 页面 | 说明 |
|------|------|
| 管线总览 | 管线拓扑、流量、压力总览 |
| 阀室监控 | 阀门状态、温度、泄漏检测 |
| 站场设备 | 压缩机、泵、加热炉状态 |
| SCADA 告警 | 压力异常、泄漏、设备故障 |

## 点位清单

| tag 名 | 类型 | 说明 |
|--------|------|------|
| pipeline_pressure | double | 管线压力 |
| pipeline_flow | double | 管线流量 |
| pipeline_temp | double | 管线温度 |
| valve_1_position | int | 阀门 1 开度 |
| valve_2_position | int | 阀门 2 开度 |
| compressor_speed | double | 压缩机转速 |
| compressor_vibration | double | 压缩机振动 |
| pump_status | string | 泵状态 |
| leak_detected | bool | 泄漏检测 |
| alarm_pressure_high | bool | 压力高报警 |
| alarm_leak | bool | 泄漏报警 |
| station_pressure | double | 站场压力 |
