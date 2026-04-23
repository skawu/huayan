# 组态闭环第二轮

## 1. 本轮目标

在 phase 1 的基础上，把闭环继续推进到结构化 `BindingModel / ActionModel` 主链。

## 2. BindingModel 哪一处开始接主链

- Designer 保存链开始把弱结构 `bindings` 同步转换为 `bindingModels`
- Runtime 读取链开始优先消费 `bindingModels`
- 若结构化绑定不存在，继续回退旧 `bindings`

## 3. ActionModel 哪一处开始接主链

- Designer 保存链开始把弱结构 `actions` 同步转换为 `actionModels`
- Runtime 读取链开始优先消费 `actionModels`
- 若结构化动作不存在，继续回退旧 `actions`

## 4. 当前兼容策略

- 旧工程仍可继续只包含 `bindings / actions`
- 新工程可同时携带弱结构与结构化模型
- Runtime 先认结构化模型，再回退旧链
- Designer 仍保持旧 UI 编辑链可用

## 5. 本轮比 phase 1 多了什么

- `BindingModel` 已不再只是代码骨架，而是进入保存链与读取链
- `ActionModel` 已不再只是代码骨架，而是进入保存链与读取链
- 闭环从“实例与属性”扩大到“绑定与动作准备信息”

## 6. 下一轮准备

1. 继续扩更多组件进入完整结构化闭环
2. 让 Runtime 更深层消费结构化绑定和动作
3. 让 Inspector 与工程模型的字段编辑继续扩大覆盖范围

## 7. 进入 phase 3 的收口点

- `BindingModel` 已准备进入真实执行链
- `ActionModel` 已准备进入第一类真实运行时动作
- Inspector 下一轮重点不再只是字段类型，而是最小分组化编辑
