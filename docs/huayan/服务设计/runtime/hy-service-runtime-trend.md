# hy-service-runtime-trend 服务设计说明书

> Status: review-draft
> Service: `hy-service-runtime-trend`
> Category: `runtime`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 文档目的

定义运行趋势服务的职责、边界、交互、数据和待评审问题。

## 2. 服务定位

`hy-service-runtime-trend` 负责运行期趋势采样、实时窗口缓存、趋势查询和历史归档协同。它不长期保存历史数据，不定义趋势模型字段，不直接接入外部协议。

## 3. 架构上下文

```text
hy-service-runtime-state
→ hy-service-runtime-trend
→ hy-runtime / hy-service-storage-history
```

## 4. 基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-runtime-trend` |
| 服务中文名 | 运行趋势服务 |
| 服务类别 | `runtime` |
| 主要调用方 | `hy-runtime`、`hy-service-runtime-engine` |
| 主要依赖服务 | `hy-service-runtime-state`、`hy-service-storage-history`、`hy-service-diagnostics-health` |
| 主要数据对象 | `TrendSeries`、`TrendSample`、`TrendWindow`、`TrendQueryResult` |

## 5. 职责与边界

| 职责 | 说明 |
|---|---|
| 趋势装载 | 装载发布包中的趋势定义。 |
| 趋势采样 | 按采样策略从运行状态服务读取数据。 |
| 实时窗口 | 保存短期趋势窗口。 |
| 趋势查询 | 为运行端提供趋势查询。 |
| 归档协同 | 将需要归档的数据发送给历史存储服务。 |

| 边界 | 归属 |
|---|---|
| 长期历史存储 | `hy-service-storage-history` |
| 实时状态主数据 | `hy-service-runtime-state` |
| 趋势模型定义 | 模型与资产文档体系 |
| 页面渲染 | `hy-runtime` |

## 6. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `LoadTrends` | `LoadTrendsRequest` | `LoadTrendsResult` | 装载趋势。 |
| `QueryRealtimeTrend` | `TrendQueryRequest` | `TrendQueryResult` | 查询实时趋势。 |
| `SubscribeTrend` | `TrendSubscribeRequest` | `TrendSubscription` | 订阅趋势。 |
| `FlushTrendWindow` | `FlushTrendWindowRequest` | `FlushResult` | 刷写趋势窗口。 |

事件：`TrendSampled`、`TrendWindowFlushed`、`TrendArchiveFailed`。

## 7. 数据设计

本服务拥有实时趋势窗口和采样任务状态；读取 `RuntimeState`；向 `hy-service-storage-history` 发布归档数据；不得修改工程模型和历史主存储。

## 8. 核心流程

```text
采样周期触发
→ 读取 RuntimeState
→ 生成 TrendSample
→ 更新 TrendWindow
→ 发布 TrendSampled
→ 按策略发送 storage-history
```

## 9. 运行与治理

配置项包括 `trend.window.max_points`、`trend.sample.concurrent`、`trend.archive.enabled`、`trend.subscribe.max_count`。服务需要支持订阅限流、慢消费者隔离、采样任务与查询请求隔离。

## 10. 可观测性与诊断

指标包括采样点数、趋势序列数、窗口大小、归档失败数、查询延迟、订阅积压。诊断事件包括 `TrendSampleMissed`、`TrendArchiveFailed`。

## 11. 部署与实例策略

进程名 `hy-service-runtime-trend`，数据目录 `/userdata/huayan/runtime/trend`。默认按运行实例单主，目标态可按趋势序列或运行实例分片。

## 12. 测试要求

覆盖采样、查询、窗口淘汰、归档失败、订阅、降采样和高频采样。

## 13. 设计约束

不得长期保存历史；不得直接接入外部协议；不得把趋势窗口写入工程事实源。

## 14. 待评审问题

趋势窗口持久化策略、降采样算法、趋势导出格式和多实例分片策略需后续评审。

## 15. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
