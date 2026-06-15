# 综采工作面 Scenario Pack

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

综采工作面场景包定义采煤机、液压支架、刮板输送机、转载机、破碎机、环境监测、通讯和视频对象的工程模型组合。

## 1. 技术映射

| 套件内容 | Huayan 技术对象 |
|---|---|
| 工作面总览页面 | PageModel |
| 采煤机、支架、刮板机组件 | ComponentModel |
| 位置、状态、压力、电流、环境量 | TagModel |
| 标签到组件属性 | BindingModel |
| 画面跳转、告警确认、视频弹窗 | ActionModel |
| 设备异常、环境异常、通信异常 | AlarmModel |
| 电流、压力、位置、环境参数曲线 | TrendModel |

## 2. 页面模板

1. 工作面总览。
2. 采煤机详情。
3. 支架状态矩阵。
4. 运输设备状态。
5. 环境与通讯视频。
6. 报警与趋势。

## 3. 标签组

| 标签组 | 示例 |
|---|---|
| 采煤机 | `longwall.shearer.position`、`longwall.shearer.running`、`longwall.shearer.fault` |
| 支架 | `longwall.support.001.pressure`、`longwall.support.001.state` |
| 刮板机 | `longwall.scraper.running`、`longwall.scraper.current`、`longwall.scraper.fault` |
| 环境 | `longwall.env.ch4`、`longwall.env.co`、`longwall.env.temperature` |
| 通讯视频 | `longwall.video.camera01.online`、`longwall.voice.phone01.online` |

## 4. 动作模板

| 触发 | 动作 |
|---|---|
| 点击采煤机 | 打开采煤机详情页。 |
| 点击支架 | 打开支架详情弹窗。 |
| 点击摄像头 | 打开视频窗口。 |
| 点击报警 | 跳转对应设备或区域。 |

## 5. 交付物

- PageModel 模板。
- TagModel 分组模板。
- BindingModel 模板。
- ActionModel 模板。
- AlarmModel 模板。
- TrendModel 模板。
