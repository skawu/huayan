# 变电所 Scenario Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

变电所场景包定义配电设备、电参量、环境量和设备状态的工程模型组合。

## 1. 技术映射

| 套件内容 | Huayan 技术对象 |
|---|---|
| 变电所总览页面 | PageModel |
| 柜体、馈线、变压器组件 | ComponentModel |
| 电压、电流、温度、设备状态 | TagModel |
| 数值、状态、颜色和提示显示 | BindingModel |
| 设备详情、趋势、确认、页面导航 | ActionModel |
| 电参量异常、设备故障、通信异常 | AlarmModel |
| 电压、电流、温度趋势 | TrendModel |

## 2. 页面模板

1. 变电所总览。
2. 系统示意图。
3. 设备详情。
4. 馈线状态。
5. 报警与趋势。

## 3. 标签组

| 标签组 | 示例 |
|---|---|
| 设备状态 | `substation.lv.device01.closed`、`substation.lv.device01.fault` |
| 电参量 | `substation.lv.feeder01.voltage`、`substation.lv.feeder01.current` |
| 环境量 | `substation.room.temperature`、`substation.room.humidity` |
| 数据质量 | `substation.source.quality` |

## 4. 设备包引用

- `device-packs/sensor.md`

## 5. 交付物

- 变电所页面模板。
- 系统示意组件组合。
- 电参量趋势模板。
- 告警和诊断模板。
