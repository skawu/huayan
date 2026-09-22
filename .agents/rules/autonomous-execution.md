# 负责人 / 执行者执行连续性 — Worker Assignment Loop / Owner Turn-Bound

> 状态：ADS V4.0 current rule
> 维护角色：负责人 / Owner
> Human Decision：2026-09-22 选择方案 B；本阶段只实现 Worker 持续运行，Owner 仍由当前网页 ChatGPT 承担。
> 兼容说明：文件名保留历史 `autonomous-execution` rule id；人可见语义统一使用 Owner / Worker。

## 1. 核心模型

ADS 的一级人可见模型为：

`负责人 / Owner -> 任务 / Task -> 任务分配 / Assignment -> 执行者 / Worker -> 结果 / Result -> 负责人 / Owner`

以及在真正需要时：

`负责人 / Owner -> 人工决策 / Human Decision`

运行位置、客户端、模型、workspace、packet、carrier、lease、generation 等均为实现事实，不是一级角色或语义 Authority。

### 负责人 / Owner

Owner 主设计、主控制，对目标和最终结果负责：

- 明确目标、架构、Scope、优先级、依赖与 Definition of Done；
- 决定 READY / Admission / Assignment policy；
- 被唤醒后 fresh-read canonical facts 与 Worker Result；
- Review / Accept / Merge / Replan / Closure；
- 继续产生或发布后续 Assignment；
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
- fresh-read **只与该 identity 精确绑定的 CURRENT Assignment**；
- exact Assignment 唯一时，执行、验证并发布 Result；
- Result exact readback 后回收执行环境，恢复 AVAILABLE；
- 无 CURRENT Assignment 时 bounded wait/backoff 后继续 fresh-read；
- 一个 Assignment terminal 后继续等待/发现后续 Owner-published Assignment，不要求 Human 再触发 Worker。

Worker 不得：

- 扫描/选择 Global Ready Queue；
- 自主 Claim 未分配的项目工作；
- 自行决定产品/项目下一步应该做什么；
- 修改 Owner 已定优先级、Scope、Acceptance、依赖或 Assignment policy；
- 扩大自己的语义 Authority；
- 通过运行位置、模型或客户端获得 Authority。

## 2. Assignment，不是 Global Ready Queue

Worker continuity 的正常路径只有：

`START -> stable identity -> AVAILABLE -> poll CURRENT Assignment -> execute exact Assignment -> publish Result -> readback -> recycle -> AVAILABLE -> poll again`

Assignment 继续复用现有 GitHub/Work Control/Owner Dispatcher canonical facts，不建立第二任务数据库。

- zero CURRENT Assignment：`AVAILABLE/WAIT`，零 source/lifecycle mutation；
- exactly one CURRENT Assignment：进入既有 accepted bootstrap/adapter；
- multiple/unreadable/stale/mismatched Assignment：fail-closed，绝不能降级成 idle；
- Assignment terminal 后必须先 Result/readback/recycle，再重新 poll；
- Owner 后续发布新 Assignment 后，仍运行的 Worker 应自行发现，不需要 Human 再触发 Worker。

历史 `Global Ready Queue scan -> autonomous Claim -> next-task selection` 不是本规则的一部分，禁止借“continuity”名义恢复。

## 3. Worker startup / stable identity

Worker 启动必须复用 `agent_governance.workspace_entry` 的稳定身份能力：

- 安装/首次启动允许一次显式 provisioning；
- identity 只绑定 Worker 与 physical workspace，不携带 Task/lease/generation；
- 后续启动自动恢复已有有效 identity；
- identity 缺失、损坏或复制到其它执行环境必须 fail-closed；
- provisioning 属于 Worker 部署/启动，不得退化为每个 Assignment 都由 Human/chat 注入身份。

正常 Worker Assignment 流程 Human relay = 0。

## 4. Worker continuous execution

普通 Worker 入口必须从历史“一次 Assignment 后永久 STOP”改为持续 Assignment loop。

无 Assignment 时：

- 状态保持 AVAILABLE；
- bounded wait/backoff；
- fresh-read 后再次轮询；
- 零 source/lifecycle mutation；
- 不请求 Human 输入“继续”；
- **等待本身没有默认期限**：后续 Task 进入 READY 时，同一个仍在运行的 Worker 必须自行领取，不得要求 Human 重新启动 Worker（只有显式给出的 bounded lifetime/assignment 上限才可以结束等待）。

有唯一 Assignment 时：

- 使用现有 accepted bootstrap/adapter；
- 不绕过 exact materialization、control-plane guard、workspace/fence guard；
- 不自行发明 branch/head/Task/lease/generation；
- SOURCE carrier 允许 **branch-first**：Owner 可以只声明 `branch:<feature/*>`，由该 Assignment 的**首次授权 push**创建分支，不要求预建 PR，也不允许用 no-op commit 凑载体；`pr:<N>` 形式继续兼容；
- assignment generation 是**每次 winning acquisition 自身的运行时机械事实**，必须在 acquisition 时机械读取，不得复用 Work Control revision 或其它语义字段；
- 任务池筛选必须**先用静态 Work Control facts 排除非 READY/不兼容任务**，再读取其动态 dependency/carrier；单个任务坏 carrier 只淘汰该任务，不得污染整个任务池；
- terminal Result 必须 exact readback；
- workspace 必须回到允许的 clean/recycle 状态后才重新 AVAILABLE。

若 Owner 尚未因 Review/Admission 发布后续 Assignment，Worker 只保持 AVAILABLE；Human 后续可以唤醒 Owner，但不需要再唤醒 Worker。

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

zero Assignment 是正常 AVAILABLE 状态；**unreadable/ambiguous Assignment 不是 zero Assignment**。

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

不得用 synthetic heartbeat 掩盖 stall；等待 Assignment 时可输出有界的 AVAILABLE/WAIT 状态。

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

如旧 Rule、Skill、memory 或历史实现与本规则冲突，以本规则与当前 #2776 Work Goal 为准；不得恢复“Worker 每个 Assignment 后依赖 Human 再触发”或“Worker 扫描 Global Ready Queue 自主 Claim”的旧语义。
