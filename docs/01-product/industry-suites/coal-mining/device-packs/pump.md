# 水泵 Device Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

水泵设备包定义水泵在 Huayan 中的组件、标签、绑定、报警、趋势和动作模板。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 水泵图元 | ComponentModel |
| 运行、故障、电流、压力、流量 | TagModel |
| 状态颜色、动画、数值显示 | BindingModel |
| 详情、趋势、页面导航 | ActionModel |
| 液位异常、压力异常、设备故障 | AlarmModel |
| 电流、压力、流量曲线 | TrendModel |

## 2. 标签模板

| 标签 | 类型 |
|---|---|
| `pump.running` | bool |
| `pump.fault` | bool |
| `pump.current` | number |
| `pump.pressure` | number |
| `pump.flow` | number |
| `pump.quality` | enum |

## 3. 组件属性

| 属性 | 绑定 |
|---|---|
| `state` | `pump.running`、`pump.fault` |
| `current` | `pump.current` |
| `pressure` | `pump.pressure` |
| `flow` | `pump.flow` |
| `quality` | `pump.quality` |

## 4. 动作模板

- 打开水泵详情。
- 打开水泵趋势。
- 打开泵房页面。
