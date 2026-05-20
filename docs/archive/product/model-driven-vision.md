# Huayan 模型驱动分布式工业应用平台愿景

## 1. 愿景定义

Huayan 的长期目标是成为：

**模型驱动的分布式工业应用平台。**

这意味着 Huayan 不再把产品能力理解为传统 SCADA 功能列表的堆叠，而是把工业应用拆解为一组可描述、可校验、可运行、可分布式部署的模型对象。

核心模型包括：

- DataFlow：数据从哪里来、如何变换、驱动哪个目标。
- EventFlow：事件如何触发、如何分发、如何反馈。
- ProtocolAdapter：外部协议如何作为统一数据源节点接入。
- AlarmState：规则如何驱动状态机，而不是静态告警列表。
- TrendService：数据流如何进入时间序列采样和展示。
- ServiceGraph：运行时服务之间如何依赖和协同。
- RuntimeModel：工程加载后形成的可诊断运行模型。

## 2. 为什么要模型驱动

传统 SCADA 往往围绕页面、控件、协议、告警、趋势逐项建设，短期容易展示，长期容易形成孤立功能。

模型驱动路线要求：

- Designer 编辑的是工程模型，不只是 UI 属性。
- Runtime 执行的是运行模型，不只是加载 QML 页面。
- 协议接入成为数据源节点，不直接侵入 UI。
- 告警、趋势、动作、权限都围绕数据流和事件流展开。
- 后续分布式部署时，模型可以拆分、校验、发布和观测。

## 3. V1.1.0.0 的模型闭环

V1.1.0.0 是模型驱动路线的第一批最小闭环版本：

| 模型能力 | 对应功能 | V1.1.0.0 目标 |
|---|---|---|
| DataFlow | Binding UI / BindingEngine | 定义 tag/sourcePath 到组件属性的数据流 |
| EventFlow | Action UI / ActionExecutor | 定义触发事件到动作执行的事件链 |
| ProtocolAdapter | Modbus TCP / MQTT | 把外部协议变成统一数据源节点 |
| AlarmState | AlarmService | 由规则驱动 active / acknowledged / cleared 状态机 |
| TrendService | Trend sampling | 从 DataFlow 采样形成时间序列 |

## 4. V1.2.0.0 的运行模型增强

V1.2.0.0 应把 V1.1.0.0 的多个最小闭环组合成可治理的运行模型：

- ServiceGraph：描述各服务节点依赖关系。
- 工程校验器：在运行前发现缺失 tag、断裂数据流、无效 action、错误 alarm rule。
- 运行模型诊断：Runtime 展示当前数据源、事件流、告警状态、趋势采样状态。
- 权限审计：围绕 EventFlow 与 AlarmState 建立操作权限和审计日志。

## 5. V2.0.0.0+ 的平台化方向

V2.0.0.0+ 面向分布式工业应用平台：

- Distributed Runtime：多个 Runtime 节点协同运行同一工业应用模型。
- Visual Flow Editor：可视化编辑 DataFlow、EventFlow、AlarmState、ServiceGraph。
- 边缘协同：工程师工作站设计，边缘网关或工控机运行。
- 模型驱动生态：协议适配器、服务节点、组件库、行业模板可扩展。
- 可观测运行：数据流、事件流、状态机和服务图可追踪。

## 6. 长期兼容方向

Huayan 当前不把某个工业标准作为产品卖点。

未来可研究工业标准模型导入/导出能力，以提升与外部工程工具、工业建模系统和行业生态的互操作性。

该方向属于长期研究，不作为 V1.1.0.0 或 V1.2.0.0 发布承诺。
