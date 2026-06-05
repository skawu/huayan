## Context

V0.1.1.0 版本路线图定义了 6 项开发基础设施能力（见 `openspec/specs/roadmap/spec.md` §V0.1.1.0）。OpenSpec 规范体系和 Worker Profile & Skill 机制已基本完成，但剩余 5 项能力的架构设计尚未确定。

当前状态：

- **codegraph-index**: 本地 AI 工具依赖 LSP 和 AST 工具进行代码查询，但缺少组合调用规范。Agent 目前通过即兴调用 `ast_grep_search`、`lsp_symbols`、`lsp_find_references` 等工具，没有标准化的查询编排流程。
- **ci-cd-strategy**: `.github/workflows/` 下有 9 个 workflow 文件，命名和触发条件不一致，缺少统一策略文档。CI 配额受限，需要明确优先级策略。
- **atomic-task-gate**: `AGENTS.md` 和 `docs/05-ai-project-os/` 中已有任务粒度原则，但未形式化为门禁制度。Issue 标签和状态流转缺少标准化流程和 verification evidence 模板。
- **batch-pipeline**: 存在并行 Agent 执行需求（如 `ce:review` 的 5 个子 Agent），但缺少批量调度、依赖管理和结果归集的规范。
- **po-agent**: PO Agent 角色在 `docs/05-ai-project-os/agent-handoff-index.md` 中有初步定义，但职责边界、审批权限和工作流集成节点需要细化。

约束条件：技术栈为 Qt 6.8.3/QML/C++20/CMake 3.27+/Ninja，不引入新编程语言或第三方服务。

## Goals / Non-Goals

**Goals:**

1. **codegraph-index**: 设计 AI Agent 代码查询的三阶段管线架构 — AST 搜索（`ast_grep_search`）→ 符号检索（`lsp_symbols`）→ 引用查找（`lsp_find_references`），定义组合调用规范、结果聚合格式和技能文件结构
2. **ci-cd-strategy**: 设计 CI/CD 管线架构，包括构建/测试/发布三阶段职责矩阵、门禁条件、分支策略与 workflow 映射关系、workflow 命名规范
3. **atomic-task-gate**: 设计原子任务门禁流程，包括 Issue 生命周期状态模型（needs-triage → atomic-ready → in-progress → needs-review → completed）、verification evidence 检查清单、与 issue-triage/issue-splitter 的集成关系
4. **batch-pipeline**: 设计批量执行管线的五阶段模型 — Task Queue → Dependency Resolver → Parallel Executor → Result Collector → Verification Aggregator，定义错误处理和重试策略
5. **po-agent**: 设计 PO Agent 角色边界，包括决策权限矩阵、工作流集成节点（Issue 评审、PR 审批、Owner Gate）、MCP/webhook 审批通路

**Non-Goals:**

- 不包含实现细节（属于 tasks.md）
- 不包含 OpenSpec 规范体系本身（已完成）
- 不包含 Worker Profile & Skill 机制（已完成）
- 不包含运行时功能开发（属于后续 V0.2.x+）
- 不包含 SBOM 规范（属于 V0.1.2.0，Issue #345）
- 不引入新编程语言或第三方服务
- 不涉及 GitHub Actions 配额扩容（仅文档化策略）

## Decisions

### 1. codegraph-index: 代码索引查询管线

#### Architecture Overview

代码索引采用**三层管线架构**，每个阶段是一个独立的查询步骤，后阶段可基于前阶段结果进行细化：

```
Agent Query
    │
    ▼
┌──────────────────────────────────────────┐
│ Stage 1: AST-based File Search           │
│ Tool: ast_grep_search                    │
│ Scope: 跨语言、跨目录文件级匹配             │
│ Output: 匹配的文件路径 + 代码片段            │
└──────────────────────┬───────────────────┘
                       │
                       ▼
┌──────────────────────────────────────────┐
│ Stage 2: Symbol-level Lookup             │
│ Tool: lsp_symbols                        │
│ Scope: 工作区范围内符号检索                │
│ Output: 符号名、类型、位置（文件:行:列）      │
└──────────────────────┬───────────────────┘
                       │
                       ▼
┌──────────────────────────────────────────┐
│ Stage 3: Cross-reference Navigation      │
│ Tool: lsp_find_references                │
│ Scope: 符号引用关系查询                   │
│ Output: 引用位置列表 + 调用链上下文         │
└──────────────────────────────────────────┘
                       │
                       ▼
               Result Aggregation
```

#### Key Design Decisions

| 决策 | 选项 | 选择 | 理由 |
|------|------|------|------|
| 查询入口 | 单一入口 vs 分步调用 | 分步调用 | 每步结果供 Agent 判断下一步走向，避免一次性过度查询 |
| 结果格式 | 统一结构化 vs 工具原生 | 工具原生 + 统一元数据 | 保持工具输出原样以确保准确性，附加元数据（阶段号、时间戳、总命中数）便于聚合 |
| 查询顺序 | 固定顺序 vs Agent 自主选择 | Agent 自主选择 | Agent 根据问题性质跳过不必要的阶段（如已知符号名直接进 Stage 2） |
| 跨文件上下文 | 自动 include graph vs 可按需 | 可按需 | include graph 属于深度查询，不默认执行 |

#### Interfaces / APIs

查询管线通过 `.opencode/skills/codegraph/SKILL.md` 技能文件暴露给 Agent，Skill 文件中定义：

- **pre_search**: AST grep 查询，参数：pattern, lang, paths
- **find_symbols**: LSP 符号检索，参数：query, scope (document/workspace), limit
- **trace_references**: 引用查找，参数：filePath, line, character
- **codegraph_query**: 三阶段组合查询，参数：query, stages (1/2/3/12/123)

#### Data Flow

```
Agent 输入自然语言查询
    → Skill 解析为结构化查询意图
    → 选择阶段组合（如 Stage 1 + Stage 2）
    → 依次调用工具，传递依赖参数
    → 各阶段结果归集到统一 Result 对象
    → Agent 基于结果做出决策或继续细化
```

### 2. ci-cd-strategy: CI/CD 管线架构

#### Architecture Overview

CI/CD 管线分为三个阶段，每个阶段有明确的职责和门禁条件：

```
[Feature Branch]          [main Branch]           [Release Branch]
      │                       │                        │
      ▼                       ▼                        ▼
┌─────────────┐      ┌─────────────┐          ┌─────────────┐
│ Build Stage │◄────►│ Build Stage │          │ Build Stage │
│ cmake build │      │ cmake build │          │ cmake build │
│ encoding    │      │ encoding    │          │ encoding    │
└──────┬──────┘      └──────┬──────┘          └──────┬──────┘
       │                    │                        │
       ▼                    ▼                        ▼
┌─────────────┐      ┌─────────────┐          ┌─────────────┐
│ Test Stage  │      │ Test Stage  │          │ Test Stage  │
│ ctest       │      │ ctest       │          │ ctest       │
└─────────────┘      └──────┬──────┘          └──────┬──────┘
                           │                        │
                           ▼                        ▼
                    ┌─────────────┐          ┌─────────────┐
                    │Gate/Release │          │Gate/Release │
                    │PR merge     │          │tag &        │
                    │gate check   │          │release      │
                    └─────────────┘          └─────────────┘
```

#### Key Design Decisions

| 决策 | 选项 | 选择 | 理由 |
|------|------|------|------|
| 触发策略 | push 触发 vs pull_request 触发 | PR 触发为主，main push 为辅 | 减少 CI 配额消耗，仅在关键分支上自动触发完整管线 |
| 构建缓存 | CMake cache / ccache / 无 | ccache 用于加速，PR 构建复用 main cache | 本地已使用 Ninja，CI 环境需额外加速 |
| 测试分离 | 单元测试 + 集成测试同一阶段 vs 分离 | 同一阶段顺序执行 | 当前测试量小（9 tests），分离增加复杂度无收益 |
| 门禁硬性 | 软门禁（warn）vs 硬门禁（block） | 硬门禁 — 所有检查必须通过才能合并 | 符合 AGENTS.md "不得删除日志、测试、断言或错误处理来掩盖构建或测试失败" |
| 编码检查 | 独立 workflow 与作为阶段 | 作为 Build Stage 子步骤 | 编码检查开销小，与构建同 workflow 减少总运行次数 |

#### Workflow Ownership Matrix

| Workflow 文件 | 阶段 | 触发条件 | 负责人（维护者） |
|---------------|------|----------|-----------------|
| `build.yml` | Build | PR opened/sync, main push | AI Worker / 开发者 |
| `test.yml` | Test | Build 通过后 | AI Worker / 开发者 |
| `ci.yml` | Build + Test（组合） | main push 全量 | CI 维护者 |
| `release.yml` | Gate/Release | tag push | PO Agent / 发布经理 |
| `codeql.yml` | Security（独立） | cron / PR | 安全维护者 |
| `lint.yml` | Lint（独立） | PR opened/sync | AI Worker |

**命名规范**: `<scope>-<action>.yml` — 如 `build-check.yml`, `test-unit.yml`, `release-publish.yml`

#### Data Flow

```
代码推送 / PR 创建
  → 触发对应 branch 策略的 workflow
  → Build Stage: cmake configure + build + encoding check
  → Test Stage: ctest --output-on-failure
  → Gate: 所有检查状态汇总 → required status check
  → PR 合并条件：所有 required check green + review approval
  → 合并后 cleanup: source branch 删除
```

### 3. atomic-task-gate: 原子任务门禁制度

#### Architecture Overview

Atomic Task Gate 是一个**五阶段 Issue 生命周期流程**，每个阶段有明确的准入/准出标准和验证证据要求：

```
[Issue Created]
      │
      ▼
┌──────────────────┐
│  needs-triage    │ ← 标签、里程碑、维护者未分配
│                  │    范围不清晰、验收标准缺失
└────────┬─────────┘
         │ 通过 triage
         ▼
┌──────────────────┐
│  atomic-ready    │ ← 标签完整、范围明确、验收标准可验证
│                  │    任务粒度符合 Atomic Task 定义
└────────┬─────────┘
         │ 开始执行
         ▼
┌──────────────────┐
│  in-progress     │ ← 创建独立分支、执行修改
│                  │    本地验证运行中
└────────┬─────────┘
         │ 提交 PR
         ▼
┌──────────────────┐
│  needs-review    │ ← PR 创建、验证证据回写
│                  │    Review 进行中
└────────┬─────────┘
         │ 通过 review + merged
         ▼
┌──────────────────┐
│  completed       │ ← merged-main + source branch deleted
│                  │    + result written back
└──────────────────┘
```

#### Key Design Decisions

| 决策 | 选项 | 选择 | 理由 |
|------|------|------|------|
| 状态存储 | GitHub Labels vs GitHub Projects vs 外部 DB | GitHub Labels | 符合 GH 事实源原则，无需外部存储，Label 可触发 workflow |
| 门禁关卡 | 软关卡（建议）vs 硬关卡（阻止） | 硬关卡 — 每个阶段有验证证据要求 | 与 AGENTS.md 完成定义一致，可审计 |
| 标签体系 | 单标签 vs 组合标签 | 组合标签（status + scope + area） | 支持细粒度过滤和自动化工单流 |
| issue-splitter 关系 | 独立工具 vs 门禁子流程 | 门禁前置子流程 | Issue 拆分发生在 needs-triage → atomic-ready 之间 |
| 验证证据位置 | PR 描述 vs Issue 评论 vs GitHub Check | PR 描述 + Issue 评论双记录 | PR 描述供 reviewer 快速检查，Issue 评论保留完整审计痕迹 |

#### Verification Evidence Checklist

每个 Atomic Task 完成时必须提供以下验证证据：

| 检查项 | 方法 | 必须？ | 失败时操作 |
|--------|------|--------|-----------|
| 构建通过 | `cmake --build build` | 是 | 修复编译错误，不得跳过 |
| 测试通过 | `ctest --output-on-failure` | 是 | 修复测试失败，不得删除测试 |
| LSP 诊断无错误 | `lsp_diagnostics` | 是 | 修复 LSP 错误 |
| 文本编码检查 | `python tools/ai-governance/check_text_encoding.py` | 是 | 修复编码问题 |
| QRC 注册检查 | `resources.qrc` 包含新 QML 文件 | 如果涉及 QML | 在 QRC 中注册 |
| 源分支已删除 | 合并后删除 | 是 | 创建 branch-cleanup Atomic Task |

#### Relationship to issue-triage / issue-splitter

```
Issue 进入 → issue-triage 技能
  ├─ 检查标签、里程碑、维护者
  ├─ 检查范围清晰度和验收标准
  └─ 如果不可执行 → issue-splitter 技能
       └─ 拆分为多个 Atomic Task
            └─ 每个 Atomic Task 进入 needs-triage 状态
```

### 4. batch-pipeline: 批量执行管线

#### Architecture Overview

Batch Pipeline 采用**五阶段顺序执行模型**，支持任务的并行调度和结果归集：

```
Task Queue (输入任务列表)
    │
    ▼
┌──────────────────────────────┐
│ 1. Task Queue Manager        │
│ 职责：接收、验证、排序任务     │
│ 输出：有序任务列表             │
└──────────┬───────────────────┘
           │
           ▼
┌──────────────────────────────┐
│ 2. Dependency Resolver       │
│ 职责：分析任务间依赖关系       │
│ 输出：DAG（有向无环图）         │
└──────────┬───────────────────┘
           │
           ▼
┌──────────────────────────────┐
│ 3. Parallel Executor         │
│ 职责：按依赖层级并行执行任务    │
│ 策略：同一层级任务同时启动      │
│ 并发限制：可配置 maxParallel   │
└──────────┬───────────────────┘
           │ 各任务执行完成
           ▼
┌──────────────────────────────┐
│ 4. Result Collector          │
│ 职责：收集所有任务执行结果      │
│ 格式：{taskId, status,       │
│        output, duration}     │
└──────────┬───────────────────┘
           │
           ▼
┌──────────────────────────────┐
│ 5. Verification Aggregator   │
│ 职责：汇总验证结果             │
│ 输出：通过/失败/部分通过报告    │
└──────────────────────────────┘
```

#### Key Design Decisions

| 决策 | 选项 | 选择 | 理由 |
|------|------|------|------|
| 执行模型 | 顺序 vs 并行 vs 依赖驱动 | 依赖驱动（DAG） | 最大化并行度同时保证依赖正确性 |
| 并发上限 | 根据任务类型固定 vs 可配置 | 可配置 maxParallel | 不同场景（代码搜索 vs 批量编译）对并发容忍度不同 |
| 错误策略 | 全部失败 vs 隔离失败 | 任务级隔离 — 单个任务失败不影响同级其他任务 | 符合"部分通过"业务场景需求 |
| 重试策略 | 立即重试 vs 带退避重试 vs 不重试 | 指数退避重试（最多 3 次） | 瞬态失败处理，避免无限重试 |
| 结果聚合 | 流式 vs 批式 | 批式 — 所有任务完成后统一聚合 | 简化聚合逻辑，确保验证完整性 |

#### Error Handling and Retry Strategy

| 失败类型 | 处理方式 | 重试次数 | 退避策略 |
|----------|----------|----------|----------|
| 工具调用超时 | 自动重试 | 2 次 | 1s → 3s |
| 网络/连接失败 | 自动重试 | 3 次 | 1s → 4s → 9s |
| 编译/语法错误 | 立即失败（不重试） | 0 次 | — |
| 断言/验证失败 | 立即失败（不重试） | 0 次 | — |
| 依赖任务失败 | 跳过依赖于它的所有下游任务 | — | — |

#### Data Flow

```
外部请求批量执行
  → Task Queue Manager 接收并验证任务列表
  → Dependency Resolver 构建 DAG
  → Parallel Executor 按层执行（每层内并行）
  → 每层完成后检查下游依赖条件
  → Result Collector 归集执行结果
  → Verification Aggregator 汇总验证状态
  → 输出最终报告（JSON 格式）
```

### 5. po-agent: 产品负责人代理角色

#### Architecture Overview

PO Agent 是一个**有限授权的决策代理角色**，在明确定义的边界内行使产品负责人职责，超出边界时升级到人工 PO：

```
                    ┌─────────────────────┐
                    │   Human PO (人工)    │
                    │   最终仲裁权         │
                    └──────────┬──────────┘
                               │ 升级 (escalate)
                               ▼
┌──────────────────────────────────────────────┐
│             PO Agent（代理层）                  │
│  ┌─────────┐ ┌─────────┐ ┌────────────────┐  │
│  │Issue    │ │PR       │ │Owner Gate      │  │
│  │评审     │ │审批      │ │安全/合规审查    │  │
│  └─────────┘ └─────────┘ └────────────────┘  │
│                                               │
│  决策边界：定义明确的场景                     │
│  升级条件：超出授权或低置信度                  │
└──────────────────────────────────────────────┘
```

#### Key Design Decisions

| 决策 | 选项 | 选择 | 理由 |
|------|------|------|------|
| 授权策略 | 全部授权 vs 白名单 vs 黑名单 | 白名单（明确列出的决策可代理） | 安全原则 — 未列出的默认不可代理 |
| 审批模式 | 自动审批 vs Agent 建议+人确认 | 场景驱动 — 低风险自动，高风险建议+确认 | 平衡效率与安全 |
| 升级条件 | 固定规则 vs Agent 判断 | 固定规则 + Agent 置信度阈值 | 规则保证基本边界，置信度处理模糊场景 |
| MCP 集成 | 作为 MCP 服务器 vs 作为 Agent prompt | 作为 Agent prompt + 可选 MCP 通知 | 保持轻量，不增加 MCP 基础设施负担 |

#### Decision Authority Matrix

| 决策类型 | 授权等级 | PO Agent | Human PO | 条件 |
|----------|---------|----------|----------|------|
| Issue 范围确认 | 授权 | ✅ 可确认 | — | 与已有规范一致 |
| Issue 优先级排序 | 受限 | ✅ 可建议 | ✅ 确认 | 高优（P0/P1）需 Human 确认 |
| PR 合并审批 | 授权 | ✅ 可审批 | — | PR 满足所有门禁条件 |
| PR 驳回 | 授权 | ✅ 可驳回 | — | 未通过 review 或验证 |
| Owner Gate 安全审查 | 升级 | ❌ 必须升级 | ✅ 审批 | 安全边界、外部访问、合规 |
| Owner Gate 架构决策 | 升级 | ❌ 必须升级 | ✅ 审批 | 跨架构边界变更 |
| Release 批准 | 升级 | ❌ 必须升级 | ✅ 审批 | 版本发布 |
| Branch 创建/删除 | 授权 | ✅ 可执行 | — | 标准分支策略内 |
| Label/Tag 管理 | 授权 | ✅ 可执行 | — | 标准标签体系内 |

#### Workflow Integration Points

```
Issue 创建 → PO Agent 参与 needs-triage 评审
  → 检查范围、标签、验收标准
  → 授权范围内的确认 → 移至 atomic-ready
  → 授权范围外的 → 标记 needs-po-attention

PR 创建 → PO Agent 参与 PR review
  → 验证 evidence checklist
  → 检查 scope 合规性
  → 授权范围内的审批 → approve
  → 授权范围外的 → request-changes 或升级

Owner Gate 触发 → PO Agent 评估并通过 MCP/webhook 通知 Human PO
  → Human PO 在 GitHub 或外部工具上做出决定
  → PO Agent 将决定回写 GitHub
```

#### MCP/Webhook Approval Pathway

```
PO Agent 检测到超出授权的决策需求
  → 通过 MCP 工具或 webhook 通知 Human PO
  → 通知内容：决策类型、上下文、建议、URL 链接
  → Human PO 通过 GitHub Issue Comment 或外部工具做出决定
  → PO Agent 监听响应（webhook callback 或 Issue 评论轮询）
  → 将 Human 决定回写 Issue/PR 状态
```

## Risks / Trade-offs

| # | 风险 | 可能性 | 影响 | 缓解措施 |
|---|------|--------|------|----------|
| 1 | codegraph-index 管线过度设计，Agent 实际更喜欢直接调用单个工具 | 中 | 低 | Skill 文件设计为可跳过阶段，不强求完整管线调用 |
| 2 | CI/CD 策略文档与现有 workflow 行为不一致 | 中 | 中 | 文档编写后逐 workflow 对齐检查，使用 `ci-workflow-review` skill |
| 3 | Atomic Task Gate 过于严格，导致小修改也需完整门禁 | 高 | 中 | 定义"微小变更"豁免路径（如 typo fix、单行注释变更），允许简化验证 |
| 4 | Batch Pipeline 的 DAG 依赖解析在任务数量大时复杂度高 | 低 | 低 | 限制单次 batch 任务数 ≤ 20，超出建议拆分 |
| 5 | PO Agent 授权过宽导致错误决策 | 低 | 高 | 白名单策略 + 高风险操作强制升级 Human PO |
| 6 | 文档数量增加（5 篇）导致 AI Project OS 目录膨胀 | 中 | 低 | 5 篇文档在合理范围内，不改变目录结构 |

## Open Questions

1. **codegraph-index**: codegraph-index 技能文件是否需要在 OpenSpec spec 中定义测试规范？当前设计未包含 SKILL.md 的测试要求。
2. **ci-cd-strategy**: CI/CD 策略文档是否需要对现有的 9 个 workflow 文件逐个评审并调整命名，还是仅作为 future reference？根据 proposal 的 Impact 说明，需要对 workflow 微调对齐。
3. **atomic-task-gate**: "微小变更"豁免路径的具体标准是什么？需在 spec 或 tasks 中进一步定义。
4. **batch-pipeline**: 是否需要为 Batch Pipeline 设计持久化的任务队列（如基于文件的任务描述符），还是仅作为运行时的内存调度规范？
5. **po-agent**: 是否需要一个专门的 MCP 服务器来实现 PO Agent 的 webhook 通知通路，或者复用已有的 GitHub Issue/PR 评论系统？
