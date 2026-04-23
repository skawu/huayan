# 组件元数据接线阶段五

## 本轮目标

- 让 Runtime 开始把 `actions` 接到动作准备链。
- 让 Inspector 增加一项结构能力，本轮选择“枚举/选项字段支持”。
- 继续扩总览页、视频页和摘要区主路径组件元数据。

## Runtime 哪一处开始读取 actions

本轮在 `RuntimeProjectScene.qml` 的 `registerActions()` 中，开始读取组件元数据里的 `actions`：

- 若实例动作对象未显式声明 `type`
- Runtime 会先查询元数据里同名信号的动作定义
- 再用元数据动作定义补齐实例动作的准备信息
- 若元数据没有声明，则继续回退到旧实例动作逻辑

当前先做到“动作类型推断和准备链补齐”，还没有扩到完整动作执行系统重构。

## Inspector 本轮新增的是字段分组还是枚举支持

本轮新增的是“枚举/选项字段支持”。

当前实现方式：

- 当元数据字段类型为 `choice:...` 时
- Inspector 用 `ComboBox` 做最小枚举编辑入口
- 其余未覆盖字段继续走旧逻辑或上一轮的基础字段逻辑

## 第五批接入了哪些组件

本轮重点补强并接入：

- `IndustrialAlarmTable`
- `IndustrialVideoTile`
- `IndustrialOverviewSummaryRail`
- `IndustrialOverviewBottomSummary`
- `IndustrialStatusCard`
- `IndustrialSummaryStrip`

这批组件覆盖了视频页主视频块、总览页侧栏、底部摘要带和告警摘要主路径。

## 当前兼容策略

- 未接元数据的组件继续按旧逻辑工作
- 已接元数据但实例动作未完整声明时，先用元数据补齐动作准备信息
- 若元数据里没有动作定义，仍回退旧实例动作逻辑
- Inspector 只对少量 `choice` 字段启用枚举支持，不影响其他旧字段编辑逻辑

## 下一轮建议

- 把 `actions` 从“准备链推断”继续推进到更深动作执行链
- 扩更多 `choice / array / number` 字段到更多活跃组件
- 继续扩大总览页、视频页、流程页关键组件的元数据覆盖面
