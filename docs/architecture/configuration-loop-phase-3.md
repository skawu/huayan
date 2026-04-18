# 组态闭环第三轮

## 1. 本轮目标

在 phase 2 的基础上，把结构化 `BindingModel / ActionModel` 从“准备链”推进到第一段真实执行链，同时让 Inspector 开始形成最小分组化编辑。

## 2. BindingModel 哪一处开始真实执行

- `runtime/RuntimeProjectScene.qml` 的 `registerBindings()` 继续优先消费 `bindingModels`
- 结构化绑定在 `applyBindingValue()` 中直接驱动运行时实例属性更新
- `tagValueChanged` 到运行时实例字段更新这一段，已经开始由结构化绑定主链承接

## 3. ActionModel 哪一处开始真实执行

- `runtime/RuntimeProjectScene.qml` 的 `registerActions()` 继续优先消费 `actionModels`
- 结构化动作已开始通过 `executeAction()` 执行
- 本轮先接通 `toggleVisible` 这一类最小动作执行链，并保留旧动作链兼容

## 4. Inspector 哪一组字段开始分组显示

- 当前已支持的基础字段开始按最小分组显示：
  - `基础`
  - `文本`
  - `布局`
  - `状态`
- 这一轮仍保持旧字段编辑逻辑兼容，不做整套 Inspector 重写

## 5. 当前兼容策略

- 若实例只有旧 `bindings / actions`，Runtime 仍可继续回退消费
- 若实例已带 `bindingModels / actionModels`，Runtime 优先走结构化主链
- Inspector 仍兼容旧字段编辑，不要求全部字段一次性元数据化

## 6. 本轮比 phase 2 多了什么

- 结构化绑定已开始影响运行中实例字段
- 结构化动作已开始影响运行中实例行为
- Inspector 已不再只是平铺字段，而是出现最小分组化编辑形态

## 7. 下一轮准备

1. 继续把更多字段类型纳入分组化编辑
2. 继续把更多动作类型推进到结构化执行链
3. 继续把绑定与动作执行链扩到更多活跃组件
