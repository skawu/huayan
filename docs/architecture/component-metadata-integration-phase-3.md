# 组件元数据接线阶段三

## 本轮目标

- 让 Inspector 至少一小组真实字段开始由元数据驱动。
- 让 Runtime 在识别 `runtimeEntry` 的基础上，开始受元数据默认属性影响实例配置。
- 扩第三批活跃组件元数据，为后续更多页面块接线做准备。

## Inspector 已开始元数据化的字段组

本轮在 `DesignerShell.qml` 的选中对象 Inspector 中，先接入了一小组基础字段：

- `title`
- `label`
- `statusText`
- `subtitle`
- `sectionTag`
- `cardWidth`
- `cardHeight`
- `cardSpacing`

当前只接 `string / bool / int` 这类基础字段，仍保留旧的硬编码几何与通用编辑逻辑。

## Runtime 更深一层接了什么

本轮在 `RuntimeProjectScene.qml` 的 `createRuntimeWidget()` 中，把组件元数据的 `defaultProperties` 合并进运行时实例创建流程：

- 若元数据提供默认属性，先应用元数据默认属性
- 再应用工程实例自己的 `itemData.properties`
- 实例级显式配置优先，元数据默认配置提供兜底

这一轮还没有接到完整的绑定执行或动作执行链，只是先把实例默认配置链打通。

## 第三批接入了哪些组件

本轮新增接入：

- `IndustrialOverviewHeaderSection`
- `IndustrialOverviewKpiBand`
- `IndustrialOverviewMainRegion`
- `IndustrialVideoP0HeaderSection`
- `IndustrialVideoP0JointBand`

同时顺手校正了部分已有活跃组件元数据字段名，使其更贴近真实 QML 属性：

- `IndustrialVideoTile`
- `IndustrialMetricCard`
- `IndustrialStatusLight`

## 当前兼容策略

- 未接元数据的组件继续按旧逻辑工作
- Inspector 的元数据字段编辑只覆盖一小组基础字段，未覆盖的字段继续走原有硬编码逻辑
- Runtime 若没有可用的元数据默认属性，仍按旧实例属性配置逻辑工作

## 下一轮建议

- 把更多 Inspector 字段组接到元数据
- 把 `bindableProperties` 开始接到 Runtime 绑定准备链
- 扩更多总览页 / 视频页活跃组件进入元数据注册表
