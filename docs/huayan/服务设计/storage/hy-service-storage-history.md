# hy-service-storage-history 服务设计说明书

> Status: review-draft
> Service: `hy-service-storage-history`
> Category: `storage`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 服务定位

本服务负责运行历史数据、趋势归档、事件归档和动作结果归档的统一写入、查询和保留策略。

## 2. 架构上下文

```text
runtime-state / runtime-trend / runtime-alarm / runtime-action
→ hy-service-storage-history
→ hy-runtime / diagnostics / report tools
```

## 3. 职责

历史写入、批量写入、查询、归档策略、保留周期、存储诊断。

## 4. 边界

实时状态归 `runtime-state`；实时趋势窗口归 `runtime-trend`；资源文件归 `storage-resource`；工程模型归 `engineering-project`。

## 5. 方法与事件

方法：`WriteHistory`、`BatchWriteHistory`、`QueryHistory`、`QueryEventHistory`、`ApplyRetentionPolicy`。

事件：`HistoryWritten`、`HistoryWriteFailed`、`RetentionApplied`、`HistoryStorageDegraded`。

## 6. 数据对象

`HistoryRecord`、`TrendHistoryRecord`、`EventHistoryRecord`、`RetentionPolicy`、`HistoryQueryResult`。

## 7. 治理与诊断

支持写入队列、限流、批量写入、保留策略和存储水位告警。

## 8. 部署与实例策略

进程名 `hy-service-storage-history`。可按数据类型或工程实例分片。

## 9. 测试要求

覆盖历史写入、批量失败、查询、保留策略、存储不可用、重启恢复和大数据量查询。

## 10. 待评审问题

时序库选型、索引策略、压缩策略、归档保留周期和查询分页规范需后续评审。

## 11. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
