# 第一阶段组态 MVP 冲刺

## 1. 本轮 MVP 能力包

本轮把项目从“结构化闭环最小验证”推进到“第一批可用组态能力包”：

- Runtime 结构化绑定继续扩层，文本类与数值/状态类字段都可以进入运行时更新。
- Runtime 结构化动作继续扩层，`setProperty`、`switchPage`、`writeTag` 进入最小可用动作链。
- Designer Inspector 新增最小可见绑定配置入口。
- Designer Inspector 新增最小可见动作配置入口。
- 最小工程样例正式落地，可作为回归与演示样例。

## 2. Designer 可见编辑链新增内容

- 选中已接元数据的组件后，Inspector 继续显示分组化字段。
- 新增“绑定与动作”面板：
  - 可选择可绑定属性
  - 可输入标签名并应用绑定
  - 可选择动作触发信号
  - 可选择动作类型
  - 可配置目标、属性和值
- 这些操作会真实回写到 `ProjectDocument` 当前页实例，不再只是临时 UI 状态。

## 3. Runtime 结构化执行链比上一轮多了什么

- 结构化 `bindingModels` 现在不只影响单一字段，而是可以持续驱动：
  - 文本字段，如 `statusText`
  - 状态/可见性字段，如 `visible`
  - 数值字段，如 `value`
- 结构化 `actionModels` 现在不只执行 `toggleVisible`，还可执行：
  - `setProperty`
  - `switchPage`
  - `writeTag`
- 结构化 binding/action 的执行结果继续输出最小可追踪日志，便于 MVP 调试。

## 4. 最小工程样例

- 样例路径：`examples/projects/mvp-configuration-loop.huayan.json`
- 样例内容：
  - `IndustrialStatusCard`
  - `IndustrialVideoTile`
  - 结构化 `bindingModels`
  - 结构化 `actionModels`
- 样例验证目标：
  - Designer 能生成或保存工程
  - Runtime 能直接加载工程
  - 至少一个属性编辑生效
  - 至少一个 binding 生效
  - 至少一个 action 生效

## 5. 本轮真实工程结构收口

- 从 `DesignerShell.qml` 中拆出了最小绑定/动作编辑面板：
  - `designer/qml/components/DesignerBindingsActionsPanel.qml`
- 这一步让 Inspector 的绑定/动作可见编辑能力不再继续堆在单一 Shell 文件里。

## 6. 下一轮进入 phase 2 的准备

下一轮优先推进：

1. 让 binding/action 编辑从“最小入口”走向“更完整字段编辑链”。
2. 扩大闭环覆盖的活跃组件范围。
3. 继续把 Runtime 的绑定/动作执行链向更深层推进。
4. 继续做一处真实工程结构收口，降低 Shell 文件复杂度。
