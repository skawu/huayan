# 泵房 Scenario Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

泵房场景包定义水泵、液位、压力、流量、电机状态和排水工况的工程模型组合。

## 1. 技术映射

| 套件内容 | Huayan 技术对象 |
|---|---|
| 泵房总览页面 | PageModel |
| 水泵、电机、水仓、管路组件 | ComponentModel |
| 液位、压力、流量、电流、运行状态 | TagModel |
| 数值、颜色、动画、状态绑定 | BindingModel |
| 详情、趋势、确认、页面导航 | ActionModel |
| 液位异常、压力异常、设备故障 | AlarmModel |
| 液位、压力、流量、电流曲线 | TrendModel |

## 2. 页面模板

1. 泵房总览。
2. 水泵详情。
3. 水仓液位。
4. 管路状态。
5. 报警与趋势。

## 3. 标签组

| 标签组 | 示例 |
|---|---|
| 水泵状态 | `pump.room1.pump01.running`、`pump.room1.pump01.fault` |
| 模拟量 | `pump.room1.pump01.current`、`pump.room1.level`、`pump.room1.flow` |
| 质量 | `pump.room1.source.quality` |

## 4. 设备包引用

- `device-packs/pump.md`
- `device-packs/sensor.md`

## 5. 交付物

- 泵房页面模板。
- 水泵设备模板。
- 液位与压力报警模板。
- 趋势曲线模板。
