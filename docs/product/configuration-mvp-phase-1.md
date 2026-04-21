# 第一阶段组态 MVP 冲刺

## 1. 本轮 MVP 能力包

- Runtime 结构化 binding 扩到文本类、数值/状态类字段
- Runtime 结构化 action 扩到 `setProperty`、`switchPage`、`writeTag`
- Designer Inspector 增加最小可见 binding/action 配置入口
- 样例工程进入仓库，作为正式回归基础

## 2. Designer 可见编辑链新增内容

- 选中组件后，Inspector 继续显示分组化字段
- 新增“绑定与动作”面板
- 可以选择属性、标签、动作触发器、动作类型以及动作值
- 这些配置会真实回写到 `ProjectDocument`

## 3. Runtime 结构化执行链比上一轮多了什么

- `bindingModels` 不再只做准备链，而是可以驱动文本、数值和可见性字段
- `actionModels` 不再只执行 `toggleVisible`，而是支持最小动作集
- 结构化 binding/action 执行结果有最小可追踪日志

## 4. 最小工程样例

- 路径：`examples/projects/regression/mvp-configuration-loop.huayan.json`
- 内容：
  - `IndustrialStatusCard`
  - `IndustrialVideoTile`
  - `IndustrialSummaryStrip`
  - 结构化 `bindingModels`
  - 结构化 `actionModels`

## 5. 本轮真实工程结构收口

- 从 `DesignerShell.qml` 中拆出 `designer/qml/components/DesignerBindingsActionsPanel.qml`
- 让 binding/action 的最小可见配置链不再继续堆在单一 Shell 文件里

## 6. 下一轮准备

1. 扩闭环覆盖组件范围
2. 扩 Inspector 可见编辑链
3. 扩 Runtime binding/action 执行深度
4. 把验证链进一步固化成脚本入口
