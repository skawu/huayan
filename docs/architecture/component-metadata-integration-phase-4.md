# 组件元数据接线阶段四

## 本轮目标

- 让 Runtime 开始把 `bindableProperties` 接到绑定准备链。
- 让 Inspector 再支持一小批更丰富的字段类型。
- 扩第四批视频页和联合监控页主路径组件元数据。

## Runtime 哪一处开始读取 bindableProperties

本轮在 `RuntimeProjectScene.qml` 的 `registerBindings()` 中，开始读取组件元数据里的 `bindableProperties`：

- 如果组件元数据声明了某个属性可绑定，Runtime 会在绑定注册阶段识别它
- 若实例绑定没有显式声明 `valueType`，会优先从元数据里的 `bindableProperties` 推断
- 若组件已接元数据但某属性不在 `bindableProperties` 中，本轮会在绑定准备阶段跳过它

这表示 `bindableProperties` 已从“注册表静态字段”推进到“运行时绑定准备链参与者”。

## Inspector 新支持了哪些字段类型

在上一轮 `string / bool / int` 的基础上，本轮新增：

- `number / double`
- `array`

当前策略：

- `number / double` 通过基础数字输入框编辑
- `array` 通过 JSON 文本方式做最小编辑
- 未接入的复杂类型仍回退旧逻辑

## 第四批接入了哪些组件

本轮新增接入：

- `IndustrialVideoP0WallSection`
- `IndustrialVideoP0OperationsRail`
- `IndustrialTrendPanel`
- `IndustrialSideStatusPanel`

## 当前兼容策略

- 未接元数据的组件继续按旧逻辑工作
- 已接元数据但未进入深链的字段，继续按旧属性和旧绑定逻辑兜底
- 绑定准备链优先识别元数据，无法识别时仍保留旧实例绑定行为

## 下一轮建议

- 把 `actions` 开始推进到运行时动作准备链
- 扩更多 Inspector 字段类型和字段分组
- 继续扩大视频页、总览页、流程页主路径组件元数据覆盖面
