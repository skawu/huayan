# hy-service-runtime-state 服务设计说明书

> Status: review-draft  
> Service: `hy-service-runtime-state`  
> Category: `runtime`  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

定义运行状态服务的职责、交互、数据归属、状态生命周期、诊断和待评审问题。

## 2. 文档目标

明确实时值、质量码、时间戳、失效状态和状态变更事件的主责归属；明确本服务不管理工程模型、不归档长期历史、不直接接入协议。

## 3. 适用范围

适用于运行实时状态缓存、状态写入、状态读取、质量码处理、状态失效判断和状态事件发布。

## 4. 术语与缩略语

`RuntimeState`：运行实时状态；`StateValue`：实时值；`QualityCode`：质量码；`StateUpdate`：状态更新；`StateSnapshot`：状态快照。

## 5. 相关文档

微服务架构、模型与资产、接口与契约/runtime/state、服务框架。

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-runtime-state` |
| 服务中文名 | 运行状态服务 |
| 服务类别 | `runtime` |
| 服务类型 | 后台微服务 |
| 主要调用方 | adapter 服务、runtime-engine、runtime-rule、hy-runtime |
| 主要依赖服务 | runtime-engine、storage-history、diagnostics-health |
| 主要数据对象 | `RuntimeState`、`StateValue`、`StateSnapshot`、`QualityCode` |

## 7. 架构上下文

```text
hy-service-adapter-*
→ hy-service-runtime-state
→ runtime-rule / runtime-binding / runtime-alarm / runtime-trend / storage-history
```

## 8. 服务定位与设计目标

本服务负责保存运行时“现在是什么”的状态视图。目标是状态写入高效、读取稳定、质量码明确、失效可诊断、状态变更可发布。

## 9. 服务职责与边界

职责：状态写入、状态读取、状态快照、质量码处理、失效检测、状态变更事件发布。  
边界：不定义 TagModel，不接协议，不执行规则，不归档长期历史，不负责页面渲染。

## 10. 服务状态与生命周期

启动时加载运行上下文和点位索引；运行中维护状态缓存；运行实例停止时清理对应状态；依赖异常时进入降级。

## 11. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `UpdateState` | `StateUpdateRequest` | `StateUpdateResult` | 写入状态。 |
| `BatchUpdateState` | `BatchStateUpdateRequest` | `BatchStateUpdateResult` | 批量写入状态。 |
| `GetState` | `GetStateRequest` | `StateValue` | 读取状态。 |
| `GetStateSnapshot` | `GetStateSnapshotRequest` | `StateSnapshot` | 获取状态快照。 |
| `SubscribeStateChanges` | `StateSubscribeRequest` | `StateSubscription` | 订阅状态变化。 |

事件：`StateUpdated`、`StateQualityChanged`、`StateStale`、`StateRecovered`。

## 12. 数据设计

本服务拥有 `RuntimeState`、`StateValue`、`StateSnapshot`、质量码和失效状态；读取 TagModel 发布索引；发布状态变更；不得修改工程模型和历史数据。

## 13. 数据存储与迁移设计

实时状态以缓存为主，可按配置持久化最近状态快照；长期历史由 storage-history 管理。

## 14. 数据一致性与事务设计

单点位状态写入按时间戳和序列号处理；批量写入允许部分失败并返回明细；事件发布采用最终一致。

## 15. 功能设计

状态写入、批量写入、读取、快照、订阅、质量码转换、超时失效判断。

## 16. 核心流程设计

```text
Adapter 写入 StateUpdate
→ 校验 tagRef
→ 比较时间戳/序列号
→ 更新状态缓存
→ 发布 StateUpdated
→ 通知 rule/binding/alarm/trend
```

## 17. 服务依赖设计

依赖 runtime-engine 提供运行实例和点位索引；依赖 diagnostics-health 上报异常；可向 storage-history 发送归档数据。

## 18. 配置设计

`state.cache.max_count`、`state.stale.timeout.ms`、`state.batch.max_size`、`state.snapshot.enabled`。

## 19. 权限与安全设计

外部用户默认不能直接写状态；adapter 和 runtime 内部服务需服务间授权。

## 20. 审计设计

普通状态写入不审计；人工强制写入、状态清空、状态快照导出需审计。

## 21. 服务治理设计

高频写入需限流和背压；状态订阅需隔离慢消费者。

## 22. 弹性与故障隔离设计

状态写入队列与读取隔离；历史归档失败不阻断实时状态；慢订阅者可丢弃或降采样。

## 23. 可观测性设计

指标：写入速率、读取延迟、状态数量、质量异常数量、失效数量、订阅积压。

## 24. 健康检查与诊断设计

检查缓存、运行实例索引、状态写入队列、订阅队列。诊断事件：`StateUpdateRejected`、`StateStaleDetected`、`StateQueueBackpressure`。

## 25. 部署与运行环境设计

进程名 `hy-service-runtime-state`，数据目录 `/userdata/huayan/runtime/state`。

## 26. 服务实例与多实例策略

有状态服务；默认按运行实例单主；多实例需明确分片和状态路由。

## 27. 异常处理与可靠性设计

未知 tag、旧时间戳、质量码非法、队列满返回明确错误；历史归档失败不影响实时缓存。

## 28. 性能与容量要求

待评审，重点评估点位数量、写入频率、订阅数量和缓存占用。

## 29. 版本与兼容设计

状态事件、质量码枚举、状态值类型必须版本化。

## 30. 测试要求

覆盖状态写入、乱序丢弃、质量码变化、失效判断、批量写入、订阅和高频写入。

## 31. 运行手册

状态积压检查写入队列和订阅者；状态失效检查 adapter、网络和点位映射。

## 32. 设计约束

不得保存工程模型；不得直接连接设备；不得把实时状态写入工程事实源。

## 33. 待评审问题

| 问题 | 当前建议 |
|---|---|
| 状态缓存持久化策略 | 默认仅持久化最近快照。 |
| 多实例分片 | 按运行实例或 tag hash 分片评审。 |

## 34. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
