# 采煤机 Device Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

采煤机设备包定义采煤机在 Huayan 中的组件、标签、绑定、趋势和诊断模板。

## 1. 技术映射

| 内容 | 技术对象 |
|---|---|
| 采煤机图元 | ComponentModel |
| 位置、方向、速度、状态、电流 | TagModel |
| 位置显示、颜色、动画 | BindingModel |
| 详情、趋势、视频联动 | ActionModel |
| 状态异常、通信异常 | AlarmModel |
| 位置、速度、电流曲线 | TrendModel |

## 2. 标签模板

| 标签 | 类型 |
|---|---|
| `shearer.position` | number |
| `shearer.running` | bool |
| `shearer.direction` | enum |
| `shearer.speed` | number |
| `shearer.current` | number |
| `shearer.fault` | bool |
| `shearer.quality` | enum |

## 3. 组件属性

| 属性 | 绑定 |
|---|---|
| `x` | `shearer.position` |
| `state` | `shearer.running`、`shearer.fault` |
| `direction` | `shearer.direction` |
| `quality` | `shearer.quality` |

## 4. 动作模板

- 打开采煤机详情。
- 打开采煤机趋势。
- 打开关联视频窗口。
