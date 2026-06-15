# 传感器 Device Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

传感器设备包定义环境量、设备量和数据质量在 Huayan 中的标签、绑定、报警和趋势模板。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 数值显示组件 | ComponentModel |
| 测量值、单位、量程、质量 | TagModel |
| 数值、颜色、状态、单位 | BindingModel |
| 打开趋势、打开详情、跳转区域 | ActionModel |
| 越限、数据异常、通信异常 | AlarmModel |
| 测量值趋势 | TrendModel |

## 2. 标签模板

| 标签 | 类型 |
|---|---|
| `sensor.value` | number |
| `sensor.unit` | string |
| `sensor.rangeMin` | number |
| `sensor.rangeMax` | number |
| `sensor.quality` | enum |
| `sensor.alarm` | bool |

## 3. 动作模板

- 打开传感器详情。
- 打开趋势曲线。
- 跳转所在场景页面。
