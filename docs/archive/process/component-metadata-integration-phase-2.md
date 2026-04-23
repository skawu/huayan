# 组件元数据接入阶段二

## 第二批接入了哪些组件

本轮新增接入：

- `IndustrialFlowConnector`
- `IndustrialStatusCard`
- `IndustrialSummaryStrip`
- `IndustrialOverviewSummaryRail`
- `IndustrialOverviewBottomSummary`
- `IndustrialStatusLight`

## Inspector 哪一处开始读元数据

本轮 Designer 已在选中对象 Inspector 中开始读取元数据：

- 选中区标题开始显示 `designerGroup`
- 选中区摘要开始显示 `title / category`
- 绑定与动作区标题开始显示元数据组件标题

这一版仍是最小接入，不替换现有完整 Inspector 逻辑。

## Runtime 哪一处开始认 runtimeEntry

本轮 Runtime 已在 `RuntimeProjectScene.qml` 的组件创建入口开始识别 `runtimeEntry`：

- 若组件元数据提供 `runtimeEntry`
- 则优先按 `qrc:/` 路径创建对应运行时组件
- 若未提供或创建失败，仍回退到原有 `widgetMeta` 路径

## 当前兼容策略是什么

- Designer 未接元数据的组件继续按旧逻辑工作
- Runtime 未接元数据的组件继续按旧的 `widgetMeta` 逻辑工作
- 已接元数据的组件先走新链，失败时回退，不破坏现有链路

## 下一轮准备怎么继续扩到更多组件与更深链路

- 继续扩总览页和视频页活跃组件进入元数据
- 让 Inspector 至少一小组字段开始由元数据驱动
- 让 Runtime 进一步把 `runtimeEntry` 接到更明确的组件创建映射
