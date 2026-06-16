# Coal Mining Longwall Demo Package

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Pair: N/A
> Issue: #679、#703

综采工作面演示包定义煤矿套件的样板工程规格，用于展示 Industry Suite、Scenario Pack、Device Pack 和 Integration Pack 的组合方式。

## 1. 工程文件

| 文件 | 用途 |
|---|---|
| `../../../../../../examples/industry-suites/coal-mining/longwall-demo/coal-mining-longwall-demo.project.json` | 可实现的 ProjectDocument 样板工程资产。 |
| `coal-mining-longwall-demo-project.md` | 样板工程结构说明和技术对象映射。 |

## 2. 工程结构

| 内容 | 技术对象 |
|---|---|
| 样板工程 | ProjectDocument |
| 工作面总览 | PageModel |
| 采煤机、皮带、摄像头、电话、传感器 | ComponentModel |
| 样板点表 | TagModel |
| Mock 数据源 | DataSourceModel |
| 属性绑定 | BindingModel |
| 页面联动和视频弹窗 | ActionModel |
| 设备与环境提示 | AlarmModel |
| 电流、位置、温度、状态曲线 | TrendModel |

## 3. 页面清单

1. 工作面总览。
2. 综采趋势。
3. 运行诊断。

## 4. 样板数据

样板数据覆盖：

- 采煤机位置与状态。
- 刮板机电流。
- 皮带运行状态。
- 摄像头在线状态。
- 扩音电话在线状态。
- 传感器测量值。
- 数据质量状态。

## 5. 验证目标

- ProjectDocument 可加载。
- PageModel 可导航。
- TagModel 可被 Runtime 识别。
- BindingModel 可将标签值映射到组件属性。
- ActionModel 可完成页面跳转和视频弹窗。
- AlarmModel 可显示状态提示。
- TrendModel 可展示样板曲线。
- Diagnostics 可展示数据源、绑定、动作、报警和趋势问题。
