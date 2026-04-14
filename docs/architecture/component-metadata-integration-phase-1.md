# 组件元数据接入阶段一

## 本轮接入了哪些组件

本轮已接入以下第一批活跃组件：

- `IndustrialConveyorSegment`
- `IndustrialEquipmentBlock`
- `IndustrialSiloUnit`
- `IndustrialVideoTile`
- `IndustrialMetricCard`
- `IndustrialAlarmTable`

## 元数据结构字段说明

当前最小元数据结构包含：

- `type`
- `title`
- `category`
- `designerGroup`
- `runtimeEntry`
- `defaultProperties`
- `editableProperties`
- `bindableProperties`
- `actions`

这组字段已经足够支撑第一版组件分类、标题、设计分组和后续运行时入口映射。

## Registry 第一版是怎么组织的

- `ComponentMetadataRegistry` 增加了 `builtins()` 内建注册入口
- 由 `registerBuiltins()` 统一注册第一批活跃组件元数据
- 通过 `allMetadata()` 对外输出可读取目录

这一版目标是先建立稳定注册位置，而不是一次性做完整元数据系统。

## Designer 哪一处开始读元数据

本轮已让 Designer 的 Library 目录开始读取元数据：

- 第一批活跃组件不再只依赖硬编码条目
- Library 构建时会先注入元数据驱动条目
- 其余未接入元数据的条目仍保留原有硬编码逻辑

## Runtime 后续怎么接 runtimeEntry

`runtimeEntry` 当前先作为运行时渲染入口占位字段存在。  
下一阶段会把它接到：

- Runtime 组件创建入口
- 页面模板或实例渲染入口
- 后续的组件元数据驱动渲染链

## 下一轮准备怎么扩到更多活跃组件

- 扩到 `IndustrialFlowConnector`
- 扩到 `IndustrialStatusCard`
- 扩到 `IndustrialOverviewSummaryRail`
- 扩到 `IndustrialSummaryStrip`
- 开始让 Designer Inspector 或插入项更多读取元数据字段
