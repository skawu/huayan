# Local Execution Continuity — 兼容重定向

> 状态：redirected compatibility rule
> 维护人：Project Owner
> 最后更新：2026-09-15

本文件保留仅用于兼容 Registry 中历史 `autonomous-execution` rule id。**它不再授权 Local Agent 自治发现任务、Claim、连续消费任务、管理 lifecycle、创建 worktree 或自行恢复。**

当前唯一有效语义来自：

1. 根 `AGENTS.md` 的 Owner-centric ADS 契约；
2. `.agents/rules/local-execution-hygiene.md` 的本地执行卫生规则；
3. Owner 为当前任务准备的 exact Local Execution Packet。

如本文件与上述任一事实冲突，以上述顺序为准，本文件不得恢复旧自治语义。

## 1. Local Agent 执行边界

Local Agent 只执行当前唯一 Owner-prepared Local Execution Packet：

- 不扫描 Global Ready Queue；
- 不自主 Claim / Result / Disposition / Acceptance / Completion；
- 不决定下一任务；
- 不做 Owner Review / Recovery / Merge；
- 不创建 replacement branch / PR / worktree / secondary clone / repo copy；
- 一个 packet 完成后立即停止并把最小充分证据交回 Owner。

没有唯一 packet 时返回 `NO_LOCAL_EXECUTION_PACKET`，不得为了保持忙碌自行寻找工作。

## 2. 执行连续性

在**当前 packet 范围内**，Local Agent 应连续完成已授权的 mechanical work，不为常规实现细节反复询问 Owner；但连续执行不等于扩大 Authority。

以下情况必须停止并回 Owner：

- `CONTROL_PLANE_STALE`；
- packet scope / Authority 不足；
- workspace / branch / ancestry 不满足 packet；
- 发现需要新任务、生命周期 mutation 或 Owner 决策；
- 需要未授权临时 helper/script；
- control-plane 连续 >3 秒无真实 progress；
- 其它 fail-closed 条件。

## 3. 临时 helper / script 默认预算为 0

实现阶段无条件加载 `.agents/rules/local-execution-hygiene.md`。

默认：

- `temporary_helper_budget: 0`
- `forbidden_generated_helpers: true`
- `edit_mechanism: editor|apply_patch|maintained_tool`

禁止把临时 `.py/.ps1/.sh/.cmd/.bat`、`python -c` / here-doc / PowerShell 动态脚本作为源码 mutation、批量 rewrite、Git/GitHub、branch、Issue/PR 或 validation orchestration 的执行机制。

真正一次性只读分析只有在 Owner packet **显式给出 `temporary_helper_allowance`** 时才允许；未授权即禁止。

重复能力必须扩展已有 maintained tool 或由 Owner纳入 canonical Local Execution Adapter，不得每轮重新生成。

## 4. 可观察性

Local Agent 运行的 maintained tool / build / test 若可能超过约 3 秒，必须满足根契约的 observable execution：

`START -> PHASE/PROGRESS -> DONE|FAIL`

不得使用“长时间无输出，结束时一次性打印”的脚本，也不得用 synthetic heartbeat 掩盖真实 stall。

## 5. 旧自治语义全部失效

下列历史语义从本文件起全部失效，R4 后续负责物理删除对应实现/文档：

- Self-discovery Run-Loop；
- Agent 自主 Claim / redispatch / correction / next-task；
- `EXTERNAL_WORKTREE_MODE`；
- selected execution context 驱动的自治连续任务循环；
- 固定 material-round 由 Local Agent自行管理生命周期；
- Local Agent 通过自由 stdout / helper 代替 Owner lifecycle。

这些旧语义不得被任何 Local Agent、Rule、Skill、memory 或工作分支副本重新启用。

## 6. Work Closure Gate（Work Closure A~D 机制）

> **唯一事实源声明**：本节是 Work Closure 机制的规范事实源，根 `AGENTS.md` §3 只保留指针。
> 本节**不恢复** §5 列出的任何旧自治语义：它定义的是"一次有界工作如何收口"，不是"如何自主找活"。

### A. Work Contract（开工前冻结）

任何 bounded work context 在进入 mutation 前必须冻结 **Work Contract**：

- **Work Goal**：本次要达成的可验收目标（一句话，可判定）；
- **In Scope**：允许改动的面（文件/模块/文档域）；
- **Out of Scope**：明确排除项（遇到即记录，不实施）；
- **Definition of Done**：完成判定口径与所需证据形态。

Work Contract 未冻结 ⇒ 不得进入 mutation；执行中若目标变化，只能按 C 的 `replan` 修订并记录原因。

### B. Max Rounds 与收敛（防长时间漂移）

- **Max Rounds = 5**：同一 Work Contract 下 **material round** 上限为 5，轮数**不得大于 5**。
  `material round` = 产生实际代码/文档/证据变更的一轮（纯只读分析不计入）。
- **Long-task Convergence Gate**（提前收敛，命中任一即先收敛再继续）：
  1. 已用满 **5 个 material rounds**；
  2. 同类问题**连续 3 轮**出现（cluster）；
  3. **已声明修复的问题再次出现**（regression）。
- 收敛动作是**自行完成调整**：把范围收回到最小可交付，而不是扩大范围；
- 每轮必须给出**因果关系**判断（本轮结果与原目标的因果链），禁止只报现象或"已尝试"。

### C. 决策枚举（每轮结束必选其一）

`continue | replan | consolidate | stop-scope-expansion | needs-decision`

- `continue`：仍落在 Work Contract 内且收敛趋势成立；
- `replan`：Work Contract 需要修订（必须记录修订点）；
- `consolidate`：先收口证据/回归再继续；
- `stop-scope-expansion`：停止扩张范围，按最小可交付收口；
- `needs-decision`：出现必须由 Human/Owner 裁决的事项 ⇒ **Exit State = needs-decision**，
  按"回写并停止"处理（不得猜测后继续）。

### D. Scope Drift 与阻断

- 出现 **Scope Drift**（范围漂移）时，只允许做**最小阻断修复**：补齐使主目标无法继续的**最小**缺口并记录；
- 与主目标无关的改进一律记为 **Follow-up**（`unresolved non-blocking follow-up`），不得在当前轮实施；
- DoD 达成即进入 **DoD hard-stop**：状态 `CLOSING -> CLOSED`；此后**不得**再派生 **child/correction** 工作
  （除非 Human/Owner 新开 Work Contract）。

### E. Closure Record（收口记录，必须完整）

收口时必须输出 **Closure Record**，至少含：

- **Work Goal**（原文）；
- **DoD evidence**（逐条对应 DoD 的证据引用）；
- **Final Scope**（实际改动面 vs 声明面）；
- **rounds used**（实际 material rounds）；
- **unresolved non-blocking follow-ups**（Follow-up 清单，可为空）；
- **Exit State**（`CLOSED` / `needs-decision` / `fail-closed` 等）。

Closure Record 缺失或不完整 ⇒ 视为**未收口**，不得申报完成。
