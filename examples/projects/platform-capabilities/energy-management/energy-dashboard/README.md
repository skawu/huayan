# 能源管理监控模板

> Status: planning
> Maintainer: Project Owner
> Last updated: 2026-05-18

## 场景说明

能源管理监控模板适用于工厂、园区、建筑等场景的能源消耗实时监控与分析。

## 最小工程结构

```text
energy-dashboard/
├── README.md           # 本文件
└── checklist.md        # 验证项
```

## 页面边界

| 页面 | 说明 |
|------|------|
| 能源总览 | 总能耗、电耗、水耗、气耗趋势 |
| 分项能耗 | 各产线/区域能耗对比 |
| 电力质量 | 电压、电流、功率因数、谐波 |
| 碳排放 | 折算碳排放趋势 |

## 点位清单

| tag 名 | 类型 | 说明 |
|--------|------|------|
| total_power_consumption | double | 总有功电耗 |
| total_water_consumption | double | 总水耗 |
| total_gas_consumption | double | 总气耗 |
| line_1_power | double | 产线 1 功率 |
| line_2_power | double | 产线 2 功率 |
| voltage_phase_a | double | A 相电压 |
| current_phase_a | double | A 相电流 |
| power_factor | double | 功率因数 |
| thd_voltage | double | 电压谐波畸变率 |
| co2_emission | double | 折算碳排放 |
| energy_cost | double | 能源成本 |
| peak_demand | double | 尖峰需量 |
