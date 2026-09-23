# 负责人 / 执行者执行连续性 — Worker Assignment Loop / Owner Turn-Bound

> 状态：ADS V4.0 current rule
> 维护角色：负责人 / Owner
> Human Decision：2026-09-22 选择方案 B；本阶段只实现 Worker 持续运行，Owner 仍由当前网页 ChatGPT 承担。
> 2026-09-23（#2776 CP-A final）语义修正：正常 Owner↔Worker 交接面是 **Task Pool**；Assignment 只在 **Claim 获胜后机械产生**，不是 dispatch 层；显式 Owner bootstrap packet 只是修复该 substrate 期间的过渡权威，不得规范化为生产 dispatch。
> 兼容说明：文件名保留历史 `autonomous-execution` rule id；人可见语义统一使用 Owner / Worker。

## 1. 核心模型

ADS 的一级人可见模型为：

`负责人 / Owner -> 任务池 / Task Pool -> READY Task -> 执行者 / Worker -> 结果 / Result -> 负责人 / Owner`

正常的 Owner/Worker 运行面（唯一的任务下发与获取路径）：

`Owner 维护任务池 -> READY Task -> Worker 持续读取任务池 -> deterministic eligibility/order -> Claim v2 -> 唯一 winner -> 机械生成 CURRENT Assignment -> 执行 -> Result -> 精确 retire 自己的 Assignment -> recycle -> AVAILABLE -> 再次读取任务池`

以及在真正需要时：

`负责人 / Owner -> 人工决策 / Human Decision`

运行位置、客户端、模型、workspace、packet、carrier、lease、generation 等均为实现事实，不是一级角色或语义 Authority。

### 负责人 / Owner

Owner 主设计、主控制，对目标和最终结果负责：

- 明确目标、架构、Scope、优先级、依赖与 Definition of Done；
- 决定 READY / Admission / priority / dependency / Scope / Acceptance 与任务池 policy；
- 被唤醒后 fresh-read canonical facts 与 Worker Result；
- Review / Accept / Merge / Replan / Closure；
- 维护任务池（准入 / 优先级 / 依赖 / 范围 / 验收）并决定后续任务何时进入 READY；**不为每个 Worker 逐个发布常规 Assignment**；
- 只有业务方向、重大架构取舍、风险接受、不可逆语义决策等真实不确定事项才进入 Human Decision。

### 方案 B 的 Owner 宿主边界

本阶段**不实现持续 Owner Runtime**。Owner 仍运行在当前网页 ChatGPT turn/session 中。

因此：

- turn 结束后的下一次 Owner 唤醒允许由 Human 发起一个泛化消息，例如“继续”；
- Human 不得携带 Task pointer；
- Human 不得复制/粘贴 Worker Result；
- Human 不承担 Owner↔Worker 数据总线；
- Owner 每次被唤醒必须自行从 GitHub canonical facts 恢复状态；
- 不得在本 Work Goal 内通过 daemon、scheduler、cloud runner 或外部宿主绕过该边界。

“Owner 永久在线 / Human wake-up = 0”不是当前 #2776 的 DoD。

### 执行者 / Worker

Worker 主执行，不负责项目语义规划：

- 恢复自己的 stable `writer_id + workspace_id`；
- startup/resume 时**先**完成与该 identity 精确绑定的 CURRENT Assignment（若存在）；
- 否则读取 Owner-admitted 的 READY 任务池，按 deterministic eligibility/order 通过 **Claim v2** 竞争任务；
- 唯一 winning Claim 后获得**机械生成**的 CURRENT Assignment（`task + writer + workspace + lease + generation + carrier + exact head`），执行、验证并发布 Result；
- Result exact readback 后**精确 retire 自己的 Assignment**，回收执行环境，恢复 AVAILABLE；
- 零 READY 时 AVAILABLE/WAIT 并自动再次读取任务池（Human relay = 0）。

Worker 不得：

- 创建 / 提升 / 重排优先级 / 改 Scope 或 Acceptance 的任务；
- 绕过 Claim 直接取用任务，或把 Assignment 当成可自选的 dispatch 层；
- 修改 Owner 已定的任务池 policy、优先级、依赖或 Acceptance；
- 自行决定产品/项目下一步应该做什么；
- 扩大自己的语义 Authority；
- 通过运行位置、模型或客户端获得 Authority。

## 2. Task Pool 是正常交接面，Assignment 只在 Claim 获胜后产生

Worker continuity 的正常路径：

`START -> stable identity -> (resume exact own Assignment if present) | (READY pool -> eligibility/order -> Claim v2 -> unique winner -> mechanical Assignment) -> execute -> Result -> readback -> retire exact own Assignment -> recycle -> AVAILABLE -> pool again`

- **Claim 是任务获取的竞争边界**：只有唯一 winner 才产生 Assignment；
- **Assignment 是执行实例 / 租约事实**（`task + writer + workspace + lease + generation + carrier + exact head`），**不是 dispatch 层**，也不是 Owner 逐个下发的工作单元；
- Assignment / 任务事实继续复用现有 GitHub / Work Control / Owner Dispatcher canonical facts，不建立第二任务数据库；
- zero READY（且无 own CURRENT Assignment）：`AVAILABLE/WAIT`，零 source/lifecycle mutation；
- exactly one CURRENT Assignment：进入既有 accepted bootstrap/adapter；
- multiple/unreadable/stale/mismatched Assignment：fail-closed，绝不能降级成 idle；
- Assignment terminal 后必须先 Result/readback、**精确 retire 自己的 Assignment**、recycle，再重新读取任务池；
- Owner 后续准入新的 READY task 后，仍运行的 Worker 应自行发现，不需要 Human 再触发 Worker。

不得恢复“Worker 只能被动等待 Owner 逐个下发 Assignment”或“绕过 Claim 直接取任务”的旧语义。

## 3. Worker startup / stable identity

Worker 启动必须复用 `agent_governance.workspace_entry` 的稳定身份能力：

- 安装/首次启动允许一次显式 provisioning；
- identity 只绑定 Worker 与 physical workspace，不携带 Task/lease/generation；
- 后续启动自动恢复已有有效 identity；
- identity 缺失、损坏或复制到其它执行环境必须 fail-closed；
- provisioning 属于 Worker 部署/启动，不得退化为每个 Assignment 都由 Human/chat 注入身份。

正常 Worker Assignment 流程 Human relay = 0。

## 4. Worker continuous execution

普通 Worker 入口必须保持持续 loop（先 resume 自己的 exact Assignment，否则读取 Owner-admitted READY 任务池并 Claim）。

零 READY（且无 own CURRENT Assignment）时：

- 状态保持 AVAILABLE；
- bounded wait/backoff 后重新读取任务池；
- 零 source/lifecycle mutation；
- 不请求 Human 输入“继续”；
- **等待本身没有默认期限**：后续 Task 进入 READY 时，同一个仍在运行的 Worker 必须自行领取，不得要求 Human 重新启动 Worker（只有显式给出的 bounded lifetime/assignment 上限才可以结束等待）。

有唯一 Assignment 时：

- 使用现有 accepted bootstrap/adapter；
- 不绕过 exact materialization、control-plane guard、workspace/fence guard；
- 不自行发明 branch/head/Task/lease/generation；
- pool 获取路径必须先做 deterministic eligibility/order，再以 **Claim v2** 竞争；赢得的 Claim 决定唯一的 CURRENT Assignment，Assignment 只能机械生成、不得自选；
- SOURCE carrier 支持三种规范形态：**existing-PR SOURCE**（`pr:<N>`，Assignment 在 PR 正文）、**Issue branch-first SOURCE**（Assignment 在 Task Issue 正文；远端 `feature/*` 必须**已存在**且**无 OPEN PR**，CAS 前重证 exact ref/head 与 no-PR，并复用既有 SOURCE materialization —— 不得回退到 `main`/base，也不得在 `main` 上产生首个 feature commit）、**Issue-backed NON_SOURCE**（零 source/ref mutation）；
- assignment generation 是**每次 winning acquisition 自身的运行时机械事实**，必须在 acquisition 时机械读取，不得复用 Work Control revision 或其它语义字段；
- 任务池筛选必须**先用静态 Work Control facts 排除非 READY/不兼容任务**，再读取其动态 dependency/carrier；单个任务坏 carrier 只淘汰该任务，不得污染整个任务池；
- terminal Result 必须 exact readback；
- workspace 必须回到允许的 clean/recycle 状态后才重新 AVAILABLE。

若 Owner 尚未准入新的 READY task（任务池当前为空），Worker 只保持 AVAILABLE；Human 后续可以唤醒 Owner，但不需要再唤醒 Worker。

## 5. Human-facing status

Worker 正常 Assignment terminal 示例（**项目语言单一语言**；机器状态 token 可保留 canonical 拼写）：

`任务 = #2776 | 结果 = 已发布 | 执行者 = 可用 | 下一步 = 轮询任务 | 需要人工操作 = 无`

本规则不引入 localization subsystem：人可见状态只使用项目工作语言，不得硬编码中英文并列的双语字面量。

禁止 Worker 输出：

- “请把结果转发给 Owner”；
- “请告诉 Owner Worker 已结束”；
- “请 Human 输入继续”；
- 把 Human 当 Owner↔Worker 消息总线。

Owner 侧若当前网页 turn 已结束，Human 可以只发送一个泛化 wake-up；这属于方案 B 的宿主限制，不得被解释为 Result relay。

## 6. Failure safety

下列情况必须 fail-closed，不 retry-to-green：

- identity unprovisioned / corrupt / copied-to-foreign-workspace；
- Assignment inventory unreadable；
- assignment cardinality > 1；
- stale/wrong generation、writer/workspace/lease mismatch；
- Result identity/readback mismatch；
- hard-failed generation；
- dirty、stale、foreign branch/workspace；
- accepted control-plane unreadable。

零 READY（且无 own CURRENT Assignment）是正常 AVAILABLE 状态；**unreadable/ambiguous Assignment 不是 zero Assignment**。

## 7. 临时 helper / script 默认预算为 0

默认：

- `temporary_helper_budget: 0`
- `forbidden_generated_helpers: true`
- `edit_mechanism: editor|apply_patch|maintained_tool`

禁止把临时 `.py/.ps1/.sh/.cmd/.bat`、`python -c` / here-doc / PowerShell 动态脚本作为源码 mutation、批量 rewrite、Git/GitHub、branch、Issue/PR 或 validation orchestration 的执行机制。

重复能力必须扩展已有 maintained tool 或现有 canonical execution path，不得每轮重新生成。

## 8. 可观察性

Worker maintained tool、build、test 或持续循环若可能超过约 3 秒，必须提供真实 progress：

`START -> PHASE/PROGRESS -> DONE|FAIL|WAIT`

不得用 synthetic heartbeat 掩盖 stall；等待任务时可输出有界的 AVAILABLE/WAIT 状态。

## 9. Work Closure Gate（防反复拉扯）

### A. Work Contract

进入 mutation 前必须冻结：Work Goal、In Scope、Out of Scope、Definition of Done。未冻结不得 mutation。

### B. Goal Envelope 与 Max Rounds

- 同一最终 Work Goal 的 material round 预算按 Goal Envelope 计算；
- child Task / correction / replacement carrier 不得重置预算；
- 默认 Max Material Rounds = 5，即同一 Work Contract 的 material round 上限为 **5 个 material rounds**，轮数**不得大于 5**；
- **Long-task Convergence Gate**（提前收敛，命中任一即先收敛再继续）：① 已用满 **5 个 material rounds**；② 同类问题**连续 3 轮**出现（cluster）；③ **已声明修复的问题再次出现**（regression）；
- 收敛动作是 **自行完成调整**：把范围收回到最小可交付，而不是扩大范围；
- 达到预算上限、命中收敛门或同类问题连续出现时必须 `consolidate`；
- 每轮必须说明结果与最终 Goal 的因果关系。

### C. 每轮决策

`continue | replan | consolidate | stop-scope-expansion | needs-decision`

- `continue`：仍在冻结 Work Contract 内且收敛；
- `replan`：目标/计划需调整，必须一次写清变更；
- `consolidate`：先完整审查剩余缺口，再只做综合收敛；
- `stop-scope-expansion`：停止扩大范围；
- `needs-decision`：只有真正 Human Decision 才使用。

### D. Scope Drift

出现 Scope Drift 时，只允许做**最小阻断修复**：补齐使主目标无法继续的**最小**缺口并记录。

与主 Goal 无因果关系的改进一律记为 **Follow-up**（`unresolved non-blocking follow-up`），不在当前 Task 顺手实施。

DoD 达成即进入 **DoD hard-stop**：状态 `CLOSING -> CLOSED`；此后**不得**再派生 **child/correction** 工作（除非 Human/Owner 新开 Work Contract）。

### E. Closure Record

至少包含 Work Goal、DoD evidence、Final Scope、Goal Envelope material rounds used、unresolved non-blocking follow-ups、Exit State。Closure Record 不完整不得申报完成。

## 10. Compatibility

历史代码/字段可暂时保留 `local_* / packet / carrier / lease / generation / claim` 等内部名称，避免纯改名引入风险；新增的人可见文档、状态与最终 HyAgent 设计统一使用本规则的 Owner / Worker 核心术语。

如旧 Rule、Skill、memory 或历史实现与本规则冲突，以本规则与当前 #2776 Work Goal 为准；不得恢复“Worker 每个 Assignment 后依赖 Human 再触发”“Worker 只能被动等待 Owner 逐个下发 Assignment”或“绕过 Claim 直接从任务池取任务”的旧 / 错误语义。
