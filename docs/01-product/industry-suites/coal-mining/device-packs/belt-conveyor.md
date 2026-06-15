# 皮带机 Device Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

皮带机设备包定义皮带机在 Huayan 中的组件、标签、绑定、报警、趋势和动作模板。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 皮带机图元 | ComponentModel |
| 运行、故障、速度、电流、温度 | TagModel |
| 动画、颜色、数值显示 | BindingModel |
| 详情、趋势、视频联动 | ActionModel |
| 跑偏、打滑、温度异常、通信异常 | AlarmModel |
| 速度、电流、温度曲线 | TrendModel |

## 2. 标签模板

| 标签 | 类型 |
|---|---|
| `belt.running` | bool |
| `belt.fault` | bool |
| `belt.speed` | number |
| `belt.current` | number |
| `belt.temperature` | number |
| `belt.deviation` | bool |
| `belt.quality` | enum |

## 3. 组件属性

| 属性 | 绑定 |
|---|---|
| `state` | `belt.running`、`belt.fault` |
| `animation` | `belt.running` |
| `temperature` | `belt.temperature` |
| `quality` | `belt.quality` |

## 4. 动作模板

- 打开皮带机详情。
- 打开趋势页面。
- 打开关联视频窗口。
