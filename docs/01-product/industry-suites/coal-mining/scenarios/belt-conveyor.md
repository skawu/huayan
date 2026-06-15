# 皮带运输 Scenario Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

皮带运输场景包定义主运、顺槽、转载点、煤仓和设备状态的工程模型组合。

## 1. 技术映射

| 套件内容 | Huayan 技术对象 |
|---|---|
| 运输系统总览 | PageModel |
| 皮带机、转载点、煤仓组件 | ComponentModel |
| 运行、故障、跑偏、停机、烟雾、温度 | TagModel |
| 状态显示、颜色、动画、数值显示 | BindingModel |
| 跳转、确认、详情弹窗、视频联动 | ActionModel |
| 跑偏、打滑、停机、温度异常、通信异常 | AlarmModel |
| 电流、温度、速度、煤仓料位 | TrendModel |

## 2. 页面模板

1. 运输系统总览。
2. 单条皮带详情。
3. 转载点详情。
4. 煤仓状态。
5. 报警与趋势。

## 3. 标签组

| 标签组 | 示例 |
|---|---|
| 皮带状态 | `belt.main.001.running`、`belt.main.001.fault` |
| 状态量 | `belt.main.001.deviation`、`belt.main.001.stopState` |
| 模拟量 | `belt.main.001.current`、`belt.main.001.temperature`、`belt.main.001.speed` |
| 视频 | `belt.main.001.camera.online` |

## 4. 设备包引用

- `device-packs/belt-conveyor.md`
- `device-packs/camera.md`
- `device-packs/sensor.md`

## 5. 交付物

- 运输系统页面模板。
- 皮带机设备模板。
- 设备状态报警模板。
- 趋势曲线模板。
- 视频联动动作模板。
