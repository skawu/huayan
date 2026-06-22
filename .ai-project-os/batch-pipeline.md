# Batch Pipeline: 批量执行管线

> Status: canonical-draft
> Language: CN
> Source: openspec/changes/v0-1-1-0-supplement
> Maintainer: Project Owner
> Last updated: 2026-06-05
> 关联：openspec/changes/v0-1-1-0-supplement/specs/batch-pipeline/spec.md, openspec/changes/v0-1-1-0-supplement/design.md §4

## 概述

Batch Pipeline 是 Huayan AI Project OS 中用于**批量调度、依赖管理和结果归集**的执行规范。它定义 AI Worker 如何组织和执行多个关联任务，确保并行效率与依赖正确性的平衡。

本规范适用于以下场景：

- 多 Agent 并行执行（如 `ce:review` 的 5 个子 Agent 并行审查）
- 分阶段批量交付（如先完成文档再完成代码）
- 依赖驱动的任务流水线（如下游任务依赖上游任务结果）

Batch Pipeline 与 Worker Self-review 协作规范（`batch-pipeline-self-review-protocol.md`）的边界：本文档定义**批处理的执行引擎模型**，后者定义**批处理的协作流程**。

---

## 1. 五阶段架构

Batch Pipeline 采用**五阶段顺序执行模型**，每个阶段处理特定的职责。阶段之间顺序执行，阶段内部支持并行调度。

```
                        Batch Request
                              │
                              ▼
                    ┌─────────────────────┐
                    │   1. Task Queue     │
                    │      Manager        │
                    │   接收 / 验证 / 排序  │
                    └─────────┬───────────┘
                              │ 有序任务列表
                              ▼
                    ┌─────────────────────┐
                    │   2. Dependency     │
                    │      Resolver       │
                    │   依赖分析 / DAG 构建 │
                    └─────────┬───────────┘
                              │ Directed Acyclic Graph
                              ▼
                    ┌─────────────────────┐
                    │   3. Parallel       │
                    │      Executor       │
                    │   按层并行执行       │
                    │   maxParallel 限流   │
                    └─────────┬───────────┘
                              │ 各任务执行结果
                              ▼
                    ┌─────────────────────┐
                    │   4. Result         │
                    │      Collector      │
                    │   结果归集 / 格式统一  │
                    └─────────┬───────────┘
                              │ 结构化结果集
                              ▼
                    ┌─────────────────────┐
                    │   5. Verification   │
                    │      Aggregator     │
                    │   验证汇总 / 报告生成  │
                    └─────────────────────┘
                              │
                              ▼
                    Final Batch Report
                    (JSON format)
```

### 1.1 Task Queue Manager

| 属性 | 说明 |
|------|------|
| 职责 | 接收外部批量执行请求，验证任务列表的合法性和完整性，按优先级或定义顺序排序 |
| 输入 | 批量执行请求（任务列表 + 配置参数） |
| 输出 | 通过验证的有序任务列表 |
| 行为 | 检查每个任务是否包含 taskId、type、依赖声明（可选）等必要字段；检查批次规模是否在限制内 |

Task Queue Manager 是管线的入口守卫。它负责：

1. 验证每个任务的必要字段完整
2. 检查批次任务数是否超过上限（见 §6）
3. 按批次定义的执行顺序输出有序列表
4. 拒绝格式错误或超限的请求并返回具体原因

### 1.2 Dependency Resolver

| 属性 | 说明 |
|------|------|
| 职责 | 分析任务间的依赖关系，构建 DAG，识别非法依赖结构 |
| 输入 | 有序任务列表（含依赖声明） |
| 输出 | DAG（有向无环图），按依赖层级分组的任务集合 |
| 行为 | 解析每个任务的依赖声明；将无依赖任务归入第一层；逐层展开依赖链 |

Dependency Resolver 决定整个批处理的执行顺序。它必须确保：

1. 所有依赖声明指向的任务确实存在于当前批次中
2. 不存在缺失依赖（orpan task reference）
3. 不存在循环依赖

### 1.3 Parallel Executor

| 属性 | 说明 |
|------|------|
| 职责 | 按 DAG 依赖层级执行任务，同一层级内的任务并发执行 |
| 输入 | DAG（按层分组的任务集合） |
| 输出 | 每个任务的执行结果（成功 / 失败 / 跳过） |
| 行为 | 逐层执行；每层内启动并发任务；受 maxParallel 限流；失败任务不影响同层其他任务 |

Parallel Executor 是管线中唯一执行实际工作的阶段。它的核心设计原则：

1. **按层推进**：只有当前层所有任务完成后（无论成功或失败），才进入下一层
2. **层内并发**：同一层的任务同时启动，互不阻塞
3. **依赖跳过**：如果某任务的上游依赖任务失败，该任务标记为 `skipped` 而不是执行
4. **资源限流**：并发数不超过 maxParallel 配置

### 1.4 Result Collector

| 属性 | 说明 |
|------|------|
| 职责 | 收集所有任务的执行结果，统一格式，为汇总做准备 |
| 输入 | 各任务执行完毕后的原始结果 |
| 输出 | 结构化结果集（每个任务一个结果条目） |
| 行为 | 等待所有任务完成；为每个任务生成统一格式的结果记录 |

Result Collector 在 Parallel Executor 完成所有层执行后启动。它为每个任务生成一条结构化记录，包含 taskId、状态、输出和耗时。

### 1.5 Verification Aggregator

| 属性 | 说明 |
|------|------|
| 职责 | 汇总所有任务的执行结果，生成最终验证报告 |
| 输入 | 结构化结果集 |
| 输出 | JSON 格式的最终验证报告（通过 / 失败 / 部分通过） |
| 行为 | 统计各状态任务数；生成聚合摘要；输出最终报告 |

Verification Aggregator 是管线的最后一站。它根据所有任务的结果产生最终的批次判定：

- **pass**：所有任务成功
- **fail**：所有任务失败（或全部跳过）
- **partial-pass**：部分任务成功，部分失败

---

## 2. DAG 依赖解析

### 2.1 依赖声明

任务通过 `dependsOn` 字段声明依赖关系。依赖声明指向同一批次中的其他任务 taskId。

```json
{
  "tasks": [
    { "taskId": "A", "type": "prepare", "dependsOn": [] },
    { "taskId": "B", "type": "parse", "dependsOn": ["A"] },
    { "taskId": "C", "type": "validate", "dependsOn": ["A"] },
    { "taskId": "D", "type": "build", "dependsOn": ["B", "C"] }
  ]
}
```

### 2.2 DAG 分层示例

以上依赖声明解析后产生如下 DAG：

```
    Layer 0      Layer 1      Layer 2
   ┌───────┐
   │   A   │
   └───┬───┘
       │
       ├──────────┐
       ▼          ▼
   ┌───────┐  ┌───────┐
   │   B   │  │   C   │
   └───┬───┘  └───┬───┘
       │          │
       └────┬─────┘
            ▼
        ┌───────┐
        │   D   │
        └───────┘
```

分层规则：

- **Layer 0**：无依赖任务（A），可立即执行
- **Layer 1**：仅依赖 Layer 0 的任务（B、C），可并行执行
- **Layer 2**：依赖 Layer 1 的任务（D），需等 B 和 C 完成后才执行

### 2.3 多分支并行示例

更复杂的依赖结构可以产生更多并行层：

```json
{
  "tasks": [
    { "taskId": "doc-prep", "dependsOn": [] },
    { "taskId": "code-gen", "dependsOn": ["arch-decide"] },
    { "taskId": "arch-decide", "dependsOn": [] },
    { "taskId": "code-review", "dependsOn": ["code-gen"] },
    { "taskId": "doc-verify", "dependsOn": ["doc-prep", "code-review"] },
    { "taskId": "integration", "dependsOn": ["code-review", "doc-verify"] }
  ]
}
```

```
 Layer 0          Layer 1          Layer 2          Layer 3
┌──────────┐    ┌──────────┐
│doc-prep  │    │code-gen  │
│arch-decide│───►│          │
└──────────┘    └────┬─────┘         ┌──────────┐
                     │               │code-review│──┐
                     ▼               └─────┬────┘  │
                ┌──────────┐               │       │
                │(仍为L1)   │               │       │
                └──────────┘               ▼       ▼
                                     ┌──────────┐┌──────────┐
                                     │doc-verify││(L3 wait) │
                                     └─────┬────┘└──────────┘
                                           │       │
                                           ▼       ▼
                                     ┌──────────────────┐
                                     │  integration     │
                                     └──────────────────┘
```

### 2.4 循环依赖检测

当 Dependency Resolver 检测到任务依赖形成闭环时，整个批次被拒绝。

**检测方法**：拓扑排序过程中，如果某任务无法归入任何依赖层（始终存在未处理的祖先依赖），则判定存在循环依赖。

**错误响应**：

```json
{
  "status": "rejected",
  "reason": "circular_dependency_detected",
  "cycle": ["taskA", "taskB", "taskC", "taskA"],
  "detail": "任务 A → B → C → A 形成闭环，请修正依赖关系后重新提交"
}
```

循环依赖示例：

```
   ┌─────────────────────┐
   │                     │
   ▼                     │
┌──────┐    ┌──────┐    ┌──────┐
│  A   │───►│  B   │───►│  C   │
└──────┘    └──────┘    └──────┘
   ▲                     │
   │                     │
   └─────────────────────┘
```

A → B → C → A 形成闭环，无法拓扑排序。

---

## 3. 并行执行策略

### 3.1 并发控制

并发由 `maxParallel` 参数控制：

| 场景 | maxParallel 值 | 说明 |
|------|---------------|------|
| 默认 | 5 | 未显式配置时的默认值 |
| 代码搜索类 | 10 | 搜索查询互相独立，无副作用 |
| 批量编译类 | 2-4 | 编译任务消耗 CPU 和内存资源较多 |
| 顺序敏感类 | 1 | 等同于串行执行 |

### 3.2 排队机制

当同一层的任务数量超过 `maxParallel` 时：

1. 前 `maxParallel` 个任务立即启动
2. 其余任务进入等待队列
3. 每当一个运行中的任务完成，从队列取出下一个任务启动
4. 队列遵循先进先出（FIFO）顺序

```
同一层有 8 个任务，maxParallel = 5：

时间 t0: 启动任务 [T1, T2, T3, T4, T5]（5 个运行中）
         队列等待: [T6, T7, T8]
时间 t1: T2 完成 → 启动 T6
         运行中: [T1, T3, T4, T5, T6]
         队列等待: [T7, T8]
时间 t2: T4, T6 完成 → 启动 T7, T8
         运行中: [T1, T3, T5, T7, T8]
         队列: 空
```

### 3.3 任务隔离

同一层内的任务运行在隔离环境中。一个任务的失败不会影响同层其他任务的执行。

```
Layer N 有 5 个任务:

┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐ ┌─────┐
│ T1  │ │ T2  │ │ T3  │ │ T4  │ │ T5  │
│ OK  │ │FAIL │ │ OK  │ │ OK  │ │ OK  │
└─────┘ └─────┘ └─────┘ └─────┘ └─────┘
   │       │       │       │       │
   │       │       │       │       │
   ▼       ▼       ▼       ▼       ▼
继续    记录失败   继续    继续    继续
        不影响同层
```

**下游依赖处理**：如果某任务失败，所有直接或间接依赖该失败任务的下游任务被标记为 `skipped`，不执行。

```
Layer 1:   A (FAIL)
            │
            ▼
Layer 2:   B (skipped)   C (OK, 不依赖 A)
            │
            ▼
Layer 3:   D (skipped)   E (OK, 不依赖 A)
```

---

## 4. 错误处理与重试策略

### 4.1 错误类型分类

Batch Pipeline 将任务失败分为三类：

| 错误类型 | 说明 | 示例 |
|----------|------|------|
| Timeout | 任务执行超时 | 工具调用超时、外部服务无响应 |
| Network | 网络或连接故障 | DNS 解析失败、连接重置、TLS 握手失败 |
| Non-retryable | 不可重试的硬错误 | 编译错误、语法错误、断言失败、输入校验失败 |

### 4.2 重试决策矩阵

| Error Type | Retry Count | Backoff | Notes |
|------------|------------|---------|-------|
| Timeout | 2 | Exponential (1s, 2s) | 超时后等待指数增长的时间再重试 |
| Network | 3 | Exponential (1s, 2s, 4s) | 网络抖动场景需要更多重试机会 |
| Non-retryable | 0 | N/A | 立即标记失败，不重试 |

### 4.3 重试行为说明

**Timeout 重试流程**：

```
任务启动 → 超时 → 等待 1s → 第 1 次重试 → 超时 → 等待 2s → 第 2 次重试
→ 超时 → 标记 "failed"（timeout）
```

如果任意一次重试成功，任务标记为 `success`，不再继续重试。

**Network 重试流程**：

```
任务启动 → 网络错误 → 等待 1s → 第 1 次重试 → 网络错误 → 等待 2s
→ 第 2 次重试 → 网络错误 → 等待 4s → 第 3 次重试 → 网络错误
→ 标记 "failed"（network）
```

**Non-retryable 处理**：

```
任务启动 → 编译错误 → 立即标记 "failed"（compile_error）
不重试，不等待。
```

### 4.4 重试幂等性要求

重试的前提假设是任务具有幂等性（多次执行产生相同结果）。Batch Pipeline 要求：

1. 任务不应因重复执行而产生副作用（如重复创建资源）
2. 如果任务内部存在非幂等操作（如创建数据库记录），应在任务定义时声明 `nonIdempotent: true`
3. 非幂等任务的超时或网络失败仍然重试，但设计文档应注明潜在重复风险

### 4.5 依赖失败传播

当某任务失败且重试用尽后：

1. 该任务标记为 `failed`
2. Dependency Resolver 标记所有直接或间接依赖它的下游任务为 `skipped`
3. Skipped 任务不执行，不重试
4. 最终报告中包含完整的依赖链失败原因

---

## 5. 结果格式

### 5.1 单任务结果

每个任务执行完成后产生一条结构化结果：

```json
{
  "taskId": "code-gen",
  "status": "success",
  "output": {
    "summary": "Generated 5 source files",
    "files": ["src/module_a.cpp", "src/module_a.h", "..."],
    "warnings": ["Unused import in module_a.h: line 42"]
  },
  "duration": 1240,
  "retries": 0,
  "error": null
}
```

| 字段 | 类型 | 必填 | 说明 |
|------|------|------|------|
| taskId | string | 是 | 任务标识符 |
| status | string | 是 | `success` / `failed` / `skipped` |
| output | object | 否 | 任务输出内容（成功时） |
| duration | integer | 是 | 执行耗时（毫秒） |
| retries | integer | 是 | 实际重试次数 |
| error | object | 否 | 错误信息（失败时） |

**错误信息格式**：

```json
{
  "taskId": "compile-module",
  "status": "failed",
  "output": null,
  "duration": 3500,
  "retries": 2,
  "error": {
    "type": "timeout",
    "message": "Tool call timed out after 10s",
    "details": "ast_grep_search on src/*.cpp exceeded 10000ms timeout",
    "retryExhausted": true
  }
}
```

**Skipped 任务结果**：

```json
{
  "taskId": "integration-test",
  "status": "skipped",
  "output": null,
  "duration": 0,
  "retries": 0,
  "error": {
    "type": "dependency_failure",
    "message": "Dependency 'compile-module' failed, skipping",
    "dependencyChain": ["compile-module", "build-setup", "integration-test"]
  }
}
```

### 5.2 聚合摘要

Verification Aggregator 的输出是整个批次的最终报告：

```json
{
  "batchId": "batch-20260605-001",
  "status": "partial-pass",
  "timestamp": "2026-06-05T10:30:00Z",
  "summary": {
    "total": 10,
    "success": 7,
    "failed": 1,
    "skipped": 2,
    "passRate": "70%"
  },
  "tasks": [
    {
      "taskId": "doc-prep",
      "status": "success",
      "duration": 500
    },
    {
      "taskId": "arch-decide",
      "status": "success",
      "duration": 1200
    },
    {
      "taskId": "code-gen",
      "status": "success",
      "duration": 1240
    },
    {
      "taskId": "compile-module",
      "status": "failed",
      "duration": 3500,
      "error": {
        "type": "timeout",
        "message": "Tool call timed out after 10s"
      }
    },
    {
      "taskId": "integration-test",
      "status": "skipped",
      "duration": 0,
      "error": {
        "type": "dependency_failure",
        "dependencyChain": ["compile-module", "integration-test"]
      }
    }
  ],
  "failedDependencyChains": [
    ["compile-module", "integration-test"]
  ]
}
```

### 5.3 批次状态判定

| 条件 | 批次状态 |
|------|----------|
| 所有任务 success | `pass` |
| 所有任务 failed 或 skipped（无成功） | `fail` |
| 部分任务 success，部分 failed / skipped | `partial-pass` |
| 批次被拒绝（非法请求） | `rejected` |

---

## 6. 批次规模限制

| 限制项 | 上限 | 说明 |
|--------|------|------|
| 单批次最大任务数 | 20 | 超过则拒绝请求 |
| 默认并发数 | 5 | 可配置 |
| 最大重试次数 | 3 | Network 类型 |

### 6.1 超限处理

当批次请求包含超过 20 个任务时：

1. Task Queue Manager 拒绝该批次
2. 返回错误信息建议拆分

```json
{
  "status": "rejected",
  "reason": "batch_size_exceeded",
  "requestedCount": 35,
  "maxAllowed": 20,
  "suggestion": "请将 35 个任务拆分为至少 2 个子批次，每批次不超过 20 个任务"
}
```

### 6.2 拆分策略建议

当任务数超过 20 时，建议按以下原则拆分：

1. **按依赖关系拆分**：将强相关的任务保留在同一子批次中
2. **按阶段拆分**：不同交付阶段的任务放入不同子批次
3. **确保子批次独立**：子批次之间不应有跨批次依赖
4. **串行执行子批次**：子批次之间按依赖顺序串行调度

---

## 7. 与现有规范的关系

| 规范 | 关系 |
|------|------|
| `batch-pipeline-self-review-protocol.md` | 协作流程规范，本规范是执行引擎模型，协作流程规范是批处理的协作流程 |
| `ai-development-standard.md` | 本规范是 AI 开发规范中批量执行部分的具体化 |
| `ai-project-os-core.md` | 本规范实现 Core 中 Execution 和 Validation 节点的批量版本 |
| `tool-adapter-policy.md` | Batch Pipeline 可作为工具适配器的调度引擎 |
| `agent-handoff-index.md` | 批量执行结果是 Agent handoff 上下文的一部分 |

---

## 8. 附录：快速参考

### 8.1 执行阶段一览

| 阶段 | 输入 | 输出 | 关键参数 |
|------|------|------|----------|
| Task Queue Manager | 批量请求 | 有序任务列表 | batchSize <= 20 |
| Dependency Resolver | 任务列表 + 依赖声明 | DAG | 无（依赖声明定义在任务中） |
| Parallel Executor | DAG | 任务执行结果 | maxParallel（默认 5） |
| Result Collector | 原始结果 | 结构化结果集 | 无 |
| Verification Aggregator | 结构化结果集 | 最终报告 | 无 |

### 8.2 配置参数总表

| 参数 | 默认值 | 说明 |
|------|--------|------|
| maxParallel | 5 | 最大并发任务数 |
| timeoutRetryCount | 2 | 超时重试次数 |
| timeoutBackoff | [1s, 2s] | 超时重试退避间隔 |
| networkRetryCount | 3 | 网络错误重试次数 |
| networkBackoff | [1s, 2s, 4s] | 网络错误退避间隔 |
| maxBatchSize | 20 | 单批次最大任务数 |
