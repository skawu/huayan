# Huayan Project Brain：产品策略

## 1. 产品定位

Huayan V1.0.0.0 是开源 SCADA 基础框架与体验版，不是完整工业现场 SCADA。

Huayan 长期定位为：**模型驱动的分布式工业应用平台**。

## 2. 版本策略

### V1.0.0.0

目标：证明基础工程闭环。

必须成立：

- Designer / Runtime 可运行。
- `.hy` 工程文件可保存、打开、加载。
- RuntimeDataBridge 可驱动画面。
- 共享组件和资源体系可复用。
- 5 个样例工程可加载。
- install/package 可运行。
- 可视化启动验收可执行。

### V1.1.0.0

目标：建立模型驱动最小闭环。

核心能力：

- DataFlow：Binding UI / BindingEngine。
- EventFlow：Action UI / ActionExecutor。
- ProtocolAdapter：Modbus TCP / MQTT 数据源节点。
- AlarmState：规则驱动状态机。
- TrendService：数据流观察和时间序列采样。

### V1.2.0.0

目标：运行模型增强和工程治理。

核心能力：

- RuntimeGraph。
- ServiceGraph。
- 工程校验器。
- 工程迁移器。
- 权限审计。
- 运行诊断。

### V2.0.0.0+

目标：平台化和生态化。

核心能力：

- Distributed Runtime。
- Visual Flow Editor。
- 边缘协同。
- 模型驱动工业应用生态。
- 运行模型可观测。

## 3. 目标用户

| 用户 | 关注点 |
|---|---|
| 工业软件开发者 | Qt/QML 架构、模型可扩展性、二次开发 |
| 系统集成商 | 工程闭环、样例、协议数据源、Runtime 运行 |
| 设备厂商 | 本地优先、轻量、可嵌入、可定制 HMI |
| 学习者 | 开源、样例、工程结构、模型驱动思想 |
| AI 执行者 | 可接手上下文、按治理规则推进 PR |

## 4. 产品边界

明确不做：

- 不做 Web 重构。
- 不偏离 Qt 技术路线。
- 不把 V1.0.0.0 包装成完整现场 SCADA。
- 不承诺 V1.1.0.0 生产级协议、报警、趋势。
- 不绕过模型层直接实现私有 UI 逻辑。

## 5. 决策原则

任何需求进入排期前必须判断：

1. 是否符合模型驱动方向。
2. 是否属于当前目标版本。
3. 是否会回压 V1.0.0.0 发布稳定性。
4. 是否能通过 PRD / 设计 / 实现 / 验收闭环。
5. 是否需要宿主机 GUI 验收。

## 6. V1.1.0.0 产品表达

推荐表达：

> V1.1.0.0 建立 DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService 的最小闭环，使 Huayan 从“可运行的 HMI/SCADA 基础框架”迈向“模型驱动的工业应用平台”。

避免表达：

> V1.1.0.0 增加绑定、动作、Modbus、MQTT、告警、趋势功能。

因为后者会把项目重新拉回传统功能堆砌路线。
