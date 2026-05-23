# Epic：V1.1.0.0 Industrial UI 与设计系统

## 1. Epic 目标

建立 Huayan V1.1.0.0 的 Industrial Design System 最小闭环。

Industrial UI 不是单纯增加控件，而是建立能表达 DataFlow、EventFlow、AlarmState、TrendService 的工业设计语言。

## 2. 产品价值

- 让 Designer 和 Runtime 视觉语言一致。
- 让模型对象可视化，而不是隐藏在 JSON 中。
- 支撑触控、大屏、本地运行和工业现场可读性。

## 3. 范围

P0：

- DataFlow 可视化卡片和连线表达。
- EventFlow 事件链表达。
- AlarmState 状态机表达。
- 基础工业状态组件：normal、warning、alarm、offline、disabled。
- Qt/QML shared components 复用。

P1：

- 趋势预览组件。
- 工业仪表增强。
- 工业主题 token。
- 错误状态和模型校验结果可视化。

不做：

- Web UI 重构。
- 以截图替代组件。
- 提交字体文件。
- 大量设计源文件入库。

## 4. 依赖

- shared QML components。
- Qt 6.8.3 / QML。
- DataFlow / EventFlow / AlarmState PRD。
- 设计语言文档。

## 5. Owner 建议

- UI/UX Owner：定义页面结构、状态、字段和交互。
- Trae Owner：实现 QML 组件和 Designer/Runtime 接线。
- PM Owner：验收是否符合模型驱动表达。

## 6. 验收标准

- Designer/Runtime 使用统一工业视觉语言。
- 模型对象不是纯表单，而能以节点、边、状态、卡片表达。
- GUI 宿主机验收通过。
- CI success。
- 不提交字体、构建产物、无关截图。
