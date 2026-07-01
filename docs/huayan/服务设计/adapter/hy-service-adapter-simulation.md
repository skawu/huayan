# hy-service-adapter-simulation 服务设计说明书

> Status: review-draft
> Service: `hy-service-adapter-simulation`
> Category: `adapter`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责模拟接入能力，用于无现场设备时为运行状态、规则、绑定、告警和趋势提供可控输入。它不替代真实协议服务，不保存工程事实源，不进入正式运行主链路的默认路径。

## 2. 架构上下文

```text
simulation scenario
→ hy-service-adapter-simulation
→ hy-service-runtime-state
```

## 3. 职责

模拟点位数据、模拟质量码、模拟状态变化、模拟动作响应、测试场景装载、诊断和测试辅助。

## 4. 边界

工程模型归 engineering-project；真实协议接入归对应 adapter；历史归 storage-history；测试场景不应污染正式工程事实。

## 5. 方法与事件

方法：`LoadSimulationScenario`、`StartSimulation`、`StopSimulation`、`SetSimulatedValue`、`GetSimulationState`。

事件：`SimulationStarted`、`SimulationStopped`、`SimulationValueChanged`、`SimulationScenarioFailed`。

## 6. 数据对象

`SimulationScenario`、`SimulationPoint`、`SimulationRuntimeState`、`SimulationActionResponse`。

## 7. 治理与诊断

支持限速、场景隔离、运行实例隔离和测试标识。指标包括模拟点位数、更新速率、场景运行时长和失败数。

## 8. 部署与实例策略

进程名 `hy-service-adapter-simulation`。生产部署默认可禁用；测试环境可按运行实例启用。

## 9. 测试要求

覆盖场景装载、模拟状态输出、动作响应、停止恢复和异常场景。

## 10. 设计约束

不得在正式运行中默认启用；不得覆盖真实 adapter 状态；不得写入工程事实源。

## 11. 待评审问题

模拟场景文件格式、与测试框架的关系、是否支持随机波形和故障注入需后续评审。

## 12. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
