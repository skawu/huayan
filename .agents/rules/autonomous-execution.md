# 负责人 / 执行者持续运行 — Owner / Worker Continuity

> 状态：ADS V4.0 current rule
> 维护角色：负责人 / Owner
> 兼容说明：文件名保留历史 `autonomous-execution` rule id；人可见语义统一使用 Owner / Worker。

## 1. 核心模型

ADS 的一级人可见模型只有：

`负责人 / Owner -> 任务池 / Task Pool -> 执行者 / Worker -> 结果 / Result -> 负责人 / Owner`

以及在真正需要时：

`负责人 / Owner -> 人工决策 / Human Decision`

运行位置、客户端、模型、workspace、packet、carrier、lease、generation 等均为实现事实，不是一级角色或语义 Authority。

### 负责人 / Owner

Owner 主设计、主控制，对目标和最终结果负责：

- 明确目标、架构、Scope、优先级、依赖与 Definition of Done；
- 将成熟 Task Admission 为 READY；
- 持续 fresh-read canonical facts 与 Worker Result；
- Review / Accept / Merge / Replan / Closure；
- 持续产生后续可执行 Task；
- 只有业务方向、重大架构取舍、风险接受、不可逆语义决策等真实不确定事项才进入 Human Decision。

“当前 turn/session 结束”“Worker 完成了一个 Task”“需要 Human 说继续”不是 Owner 的合法正常停止理由。

### 执行者 / Worker

Worker 主执行，不负责项目语义规划：

- 机械轮询 Owner 已 Admission 的 READY Task；
- 按冻结机器规则领取一个角色/能力兼容 Task；
- 执行 exact Assignment、验证并发布 Result；
- exact readback 后回收执行环境，恢复 AVAILABLE；
- 无 Task 时 bounded wait/backoff 后继续轮询；
- 完成一个 Task 后继续等待/领取下一 Task，不要求 Human 重新触发。

Worker 不得：

- 自行决定产品/项目下一步应该做什么；
- 修改 Owner 已定优先级、Scope、Acceptance 或依赖；
- 从非 READY 工作中自行挑选；
- 扩大自己的语义 Authority；
- 通过运行位置、模型或客户端获得 Authority。

Worker 的机械领取顺序必须由维护代码决定，例如：

`role compatibility -> capability compatibility -> READY/dependencies -> priority -> queue_order -> work_goal_id -> atomic binding`

这不是 Worker 自主规划。

## 2. 任务池 / Task Pool

Task Pool 是现有 GitHub / Project / Work Control canonical facts 的视图，不建立第二任务数据库。

- READY 的语义只由 Owner 决定；
- Worker 只能机械领取 READY 且兼容的 Task；
- 同一 Task 的并发领取必须原子化，最多一个 Worker 成功；
- 失败 Worker 返回 AVAILABLE 并继续轮询；
- Assignment 完成后必须先发布 Result、readback、释放当前绑定，再领取下一 Task；
- Result/Task/Assignment 的 lifecycle 继续复用现有 Store / Work Control / Owner Orchestrator，不建立第二 FSM 或 Result channel。

## 3. Worker startup / stable identity

Worker 启动必须复用 `agent_governance.workspace_entry` 的稳定身份能力：

- 安装/首次启动允许一次显式 provisioning；
- identity 只绑定 Worker 与执行环境，不携带 Task/lease/generation；
- 后续启动自动恢复已有有效 identity；
- identity 缺失、损坏或复制到其它执行环境必须 fail-closed；
- provisioning 属于 Worker 部署/启动，不得退化为每个 Task 都由 Human/chat 注入身份。

正常 Task 流程 Human relay = 0。

## 4. Owner continuous control

Owner 持续控制必须复用现有 `owner_dispatcher_orchestrator.drain_owner_cycles()` 能力：

`fresh read -> consume Result -> release Worker -> recompute Task Pool -> publish/advance next Task -> continue`

要求：

- 提供真实生产 runner/event-loop 入口，而不是只有测试库函数；
- 无 Result/无可执行 Task 时 bounded wait/backoff 后继续 fresh-read；
- Owner 继续做同 Authority 的设计/Review/Admission，不因一次 Worker Task terminal 而停；
- second Owner scheduler/FSM/Store = 0；
- Human 不是 Owner 的 wake-up / continue trigger。

## 5. Worker continuous execution

普通 Worker 入口必须从历史“一次 Assignment 后永久 STOP”改为持续 Worker loop：

`START -> stable identity -> AVAILABLE -> poll Task Pool -> acquire Task -> execute Assignment -> publish Result -> readback -> recycle -> AVAILABLE -> poll Task Pool`

允许复用现有 `ClaimRequest`、dispatcher ordering、GitHub Store CAS，以及经审计仍有效的旧 Claim 原子冲突防护算法；不得恢复旧 Developer 自治规划、Global Queue 语义、第二 Result/FSM/lifecycle。

## 6. Human-facing status

一级状态输出使用中英文核心术语，不把实现字段暴露成架构概念。

Worker 正常 Task terminal 示例：

`任务 / Task = DONE | 结果 / Result = PUBLISHED | 执行者 / Worker = AVAILABLE | Next = POLL TASK POOL | Human Action = NONE`

禁止：

- “请把结果转发给 Owner”；
- “请告诉 Owner Worker 已结束”；
- “请 Human 输入继续”；
- 把 Human 当 Owner↔Worker 消息总线。

## 7. 临时 helper / script 默认预算为 0

默认：

- `temporary_helper_budget: 0`
- `forbidden_generated_helpers: true`
- `edit_mechanism: editor|apply_patch|maintained_tool`

禁止把临时 `.py/.ps1/.sh/.cmd/.bat`、`python -c` / here-doc / PowerShell 动态脚本作为源码 mutation、批量 rewrite、Git/GitHub、branch、Issue/PR 或 validation orchestration 的执行机制。

重复能力必须扩展已有 maintained tool 或现有 canonical execution path，不得每轮重新生成。

## 8. 可观察性

Worker/Owner 的 maintained tool、build、test 或持续循环若可能超过约 3 秒，必须提供真实 progress：

`START -> PHASE/PROGRESS -> DONE|FAIL|WAIT`

不得用 synthetic heartbeat 掩盖 stall；等待 Task 时可输出有界的 AVAILABLE/WAIT 状态。

## 9. Work Closure Gate（防反复拉扯）

### A. Work Contract

进入 mutation 前必须冻结：

- **Work Goal**；
- **In Scope**；
- **Out of Scope**；
- **Definition of Done**。

未冻结不得 mutation。

### B. Goal Envelope 与 Max Rounds

- 同一最终 Work Goal 的 material round 预算按 **Goal Envelope** 计算；
- 创建 child Task / correction / replacement carrier **不得重置预算**；
- 默认 Max Material Rounds = 5；
- 同类问题连续 3 轮、已声明修复问题再次出现、或达到预算上限时必须 `consolidate`，不得继续拆补丁 Task；
- 每轮必须说明结果与最终 Goal 的因果关系。

### C. 每轮决策

`continue | replan | consolidate | stop-scope-expansion | needs-decision`

- `continue`：仍在冻结 Work Contract 内且收敛；
- `replan`：目标/计划需调整，必须一次写清变更；
- `consolidate`：先完整审查剩余缺口，再只做综合收敛；
- `stop-scope-expansion`：停止扩大范围；
- `needs-decision`：只有真正 Human Decision 才使用。

### D. Scope Drift

与主 Goal 无因果关系的改进记为 follow-up，不在当前 Task 顺手实施。

DoD 达成即 hard-stop；不得继续制造 correction 工作。

### E. Closure Record

至少包含：

- Work Goal；
- DoD evidence；
- Final Scope；
- Goal Envelope material rounds used；
- unresolved non-blocking follow-ups；
- Exit State。

Closure Record 不完整不得申报完成。

## 10. Compatibility

历史代码/字段可暂时保留 `local_* / packet / carrier / lease / generation / claim` 等内部名称，避免纯改名引入风险；新增的人可见文档、状态与最终 HyAgent 设计统一使用本规则的 Owner / Worker 核心术语。

如旧 Rule、Skill、memory 或历史实现与本规则的 Owner/Worker continuity 冲突，以本规则与当前 #2776 Work Goal 为准；不得恢复“Worker 每个 Task 后依赖 Human 再触发”的旧语义。
