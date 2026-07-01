# hy-service-intelligence-analysis 服务设计说明书

> Status: review-draft
> Service: `hy-service-intelligence-analysis`
> Category: `intelligence`
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责历史数据分析、运行趋势分析和诊断辅助分析。它不直接控制运行状态，不直接修改工程模型，不替代运行规则和告警服务。

## 2. 架构上下文

```text
storage-history / diagnostics-health
→ hy-service-intelligence-analysis
→ hy-designer / hy-runtime
```

## 3. 职责

历史分析、趋势分析、诊断摘要、分析任务管理、分析结果查询。

## 4. 边界

历史数据主责归 `storage-history`；工程事实归 `engineering-project`；运行判断归 runtime 服务；分析结果只能作为辅助信息。

## 5. 方法与事件

方法：`CreateAnalysisTask`、`GetAnalysisTask`、`QueryAnalysisResult`、`CancelAnalysisTask`、`ExplainTrend`。

事件：`AnalysisTaskCreated`、`AnalysisTaskCompleted`、`AnalysisTaskFailed`。

## 6. 数据对象

`AnalysisTask`、`AnalysisInput`、`AnalysisResult`、`TrendExplanation`。

## 7. 待评审问题

分析算法、任务调度、离线部署和结果可信度标注需后续评审。

## 8. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
