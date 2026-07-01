# hy-service-diagnostics-health 服务设计说明书

> Status: review-draft
> Service: `hy-service-diagnostics-health`
> Category: `diagnostics`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责服务健康状态、依赖状态、诊断事件、关键指标和故障摘要的统一收集与查询。它不代替审计服务，不保存业务主数据。

## 2. 架构上下文

```text
hy-service-*
→ hy-service-diagnostics-health
→ hy-designer / hy-runtime / ops tools
```

## 3. 职责

健康状态收集、依赖状态聚合、诊断事件接收、指标摘要、故障查询、服务运行画像。

## 4. 边界

审计追溯归 `governance-audit`；历史业务数据归 `storage-history`；服务启动和日志规范归服务框架。

## 5. 方法与事件

方法：`ReportHealth`、`ReportDiagnosticEvent`、`GetServiceHealth`、`ListDiagnostics`、`GetDependencyGraph`。

事件：`ServiceHealthChanged`、`DependencyDegraded`、`DiagnosticEventRaised`。

## 6. 数据对象

`ServiceHealth`、`DependencyHealth`、`DiagnosticEvent`、`HealthSnapshot`、`MetricSummary`。

## 7. 治理与诊断

支持事件分级、重复事件聚合、依赖图查询和健康状态过期判断。

## 8. 部署与实例策略

进程名 `hy-service-diagnostics-health`。目标态可多实例，但诊断事件需统一聚合。

## 9. 测试要求

覆盖健康上报、依赖降级、诊断事件、事件聚合、健康过期和查询。

## 10. 待评审问题

指标存储周期、诊断事件分级、告警联动和可视化展示方式需后续评审。

## 11. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
