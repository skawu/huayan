# Coal Mining Longwall Demo Package

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: N/A
> Issue: #679

综采工作面演示包定义煤矿套件的样板工程规格，用于展示 Industry Suite、Scenario Pack、Device Pack 和 Integration Pack 的组合方式。

## 1. 工程结构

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

## 2. 页面清单

1. 工作面总览。
2. 采煤机详情。
3. 皮带运输。
4. 通讯视频融合。
5. 报警与趋势。
6. 运行诊断。

## 3. 样板数据

样板数据覆盖：

- 采煤机位置与状态。
- 皮带运行与温度。
- 泵房液位与水泵状态。
- 变电所电参量。
- 摄像头在线状态。
- 扩音电话在线状态。
- 传感器测量值。

## 4. 验证目标

- ProjectDocument 可加载。
- 页面模板可导航。
- Tag 可绑定到组件属性。
- Action 可完成页面跳转和视频弹窗。
- Alarm 可显示提示状态。
- Trend 可展示样板曲线。
- Diagnostics 可展示数据源和绑定问题。
