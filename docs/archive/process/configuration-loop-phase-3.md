# 组态闭环第三轮

## 1. 阶段目标

在 phase 2 的基础上，把结构化 `BindingModel / ActionModel` 从准备链推进到第一段真实执行链，并让 Inspector 形成最小分组化编辑。

## 2. BindingModel 已接到哪里

- Runtime 的 `registerBindings()` 已优先读取结构化 `bindingModels`
- `applyBindingValue()` 已直接驱动运行中实例字段更新
- `tagValueChanged` 到实例字段更新这段链路，已由结构化 binding 主链承接

## 3. ActionModel 已接到哪里

- Runtime 的 `registerActions()` 已优先读取结构化 `actionModels`
- `executeAction()` 已开始真实执行结构化动作
- 当前最小动作已覆盖：
  - `toggleVisible`
  - `setProperty`
  - `switchPage`
  - `writeTag`

## 4. Inspector 当前形态

- 已支持最小字段分组：
  - `Basic`
  - `Text`
  - `Layout`
  - `Status`
- 已支持最小字段类型：
  - `string`
  - `bool`
  - `int`
  - `number / double`
  - `array`
  - `choice`

## 5. 进入 MVP 冲刺后的变化

- Designer 不再只做字段编辑，还要提供最小 binding/action 可见配置
- Runtime 不再只做最小动作验证，而是形成最小可用执行能力包
- 仓库内需要正式保留可演示样例工程，作为后续回归基线

## 6. 下一步重点

1. 扩大闭环覆盖的组件范围
2. 扩大 Inspector 可见编辑链
3. 扩大 Runtime binding/action 的最小可用执行能力
4. 固化正式 MVP 样例与回归路径
