# 负责人 / 执行者执行连续性 — Worker Continuity / Owner Turn-Bound

> 状态：ADS V4.0 current rule
> 维护角色：负责人 / Owner
> Human Decision：2026-09-22 选择方案 B；本阶段只实现 Worker 持续运行，Owner 仍由当前网页 ChatGPT 承担。
> 兼容说明：文件名保留历史 `autonomous-execution` rule id；人可见语义统一使用 Owner / Worker。

## 1. 核心模型

ADS 的一级人可见模型为：

`负责人 / Owner -> 任务池 / Task Pool -> 执行者 / Worker -> 结果 / Result -> 负责人 / Owner`

以及在真正需要时：

`负责人 / Owner -> 人工决策 / Human Decision`

运行位置、客户端、模型、workspace、packet、carrier、lease、generation 等均为实现事实，不是一级角色或语义 Authority。

### 负责人 / Owner

Owner 主设计、主控制，对目标和最终结果负责：

- 明确目标、架构、Scope、优先级、依赖与 Definition of Done；
- 将成熟 Task Admission 为 READY；
- 被唤醒后 fresh-read canonical facts 与 Worker Result；
- Review / Accept / Merge / Replan / Closure；
- 继续产生后续可执行 Task；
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
- Result/Task/Assignment lifecycle 继续复用现有 Store / Work Control，不建立第二 FSM 或 Result channel。

## 3. Worker startup / stable identity

Worker 启动必须复用 `agent_governance.workspace_entry` 的稳定身份能力：

- 安装/首次启动允许一次显式 provisioning；
- identity 只绑定 Worker 与 physical workspace，不携带 Task/lease/generation；
- 后续启动自动恢复已有有效 identity；
- identity 缺失、损坏或复制到其它执行环境必须 fail-closed；
- provisioning 属于 Worker 部署/启动，不得退化为每个 Task 都由 Human/chat 注入身份。

正常 Worker Task 流程 Human relay = 0。

## 4. Worker continuous execution

普通 Worker 入口必须从历史“一次 Assignment 后永久 STOP”改为持续 Worker loop：

`START -> stable identity -> AVAILABLE -> poll Task Pool -> acquire Task -> execute Assignment -> publish Result -> readback -> recycle -> AVAILABLE -> poll Task Pool`

允许复用现有 `ClaimRequest`、dispatcher ordering、GitHub Store CAS，以及经审计仍有效的旧 Claim 原子冲突防护算法；不得恢复旧 Developer 自治规划、Global Queue 语义、第二 Result/FSM/lifecycle。

Worker 无兼容 READY Task 时：

- 状态保持 AVAILABLE；
- bounded wait/backoff；
- fresh-read 后再次轮询；
- 零 source/lifecycle mutation；
- 不请求 Human 输入“继续”。

Task terminal 后：

- Result 必须 exact readback；
- 当前 Assignment 必须 release；
- workspace 必须回到允许的 clean/recycle 状态；
- Worker 才能再次 AVAILABLE 并领取下一 Task。

## 5. Human-facing status

Worker 正常 Task terminal 示例：

`任务 / Task = DONE | 结果 / Result = PUBLISHED | 执行者 / Worker = AVAILABLE | Next = POLL TASK POOL | Human Action = NONE`

禁止 Worker 输出：

- “请把结果转发给 Owner”；
- “请告诉 Owner Worker 已结束”；
- “请 Human 输入继续”；
- 把 Human 当 Owner↔Worker 消息总线。

Owner 侧若当前网页 turn 已结束，Human 可以只发送一个泛化 wake-up；这属于方案 B 的宿主限制，不得被解释为 Result relay。

## 6. Failure safety

下列情况必须 fail-closed，不 retry-to-green：

- identity unprovisioned / corrupt / copied-to-foreign-workspace；
- READY/Assignment 不唯一或机器排序事实不可读；
- duplicate / lost atomic binding；
- Result identity/readback mismatch；
- hard-failed generation；
- dirty、stale、foreign branch/workspace；
- accepted control-plane unreadable。

并发 Worker 对同一 READY Task 的竞争必须最多一个成功；loser 返回 AVAILABLE。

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

不得用 synthetic heartbeat 掩盖 stall；等待 Task 时可输出有界的 AVAILABLE/WAIT 状态。

## 9. Work Closure Gate（防反复拉扯）

### A. Work Contract

进入 mutation 前必须冻结：Work Goal、In Scope、Out of Scope、Definition of Done。未冻结不得 mutation。

### B. Goal Envelope 与 Max Rounds

- 同一最终 Work Goal 的 material round 预算按 Goal Envelope 计算；
- child Task / correction / replacement carrier 不得重置预算；
- 默认 Max Material Rounds = 5；
- 同类问题连续 3 轮、已声明修复问题再次出现、或达到预算上限时必须 `consolidate`；
- 每轮必须说明结果与最终 Goal 的因果关系。

### C. 每轮决策

`continue | replan | consolidate | stop-scope-expansion | needs-decision`

`needs-decision` 只用于真正 Human semantic decision，不得用于普通 Worker 完成、Result 发布、等待 Task 或 Owner turn 边界。

### D. Scope Drift

与主 Goal 无因果关系的改进记为 follow-up，不在当前 Task 顺手实施。DoD 达成即 hard-stop，不继续制造 correction 工作。

### E. Closure Record

至少包含 Work Goal、DoD evidence、Final Scope、Goal Envelope material rounds used、unresolved non-blocking follow-ups、Exit State。

Closure Record 不完整不得申报完成。

## 10. Compatibility

历史代码/字段可暂时保留 `local_* / packet / carrier / lease / generation / claim` 等内部名称，避免纯改名引入风险；新增的人可见状态使用 Owner / Worker 核心术语。

如旧 Rule、Skill、memory 或历史实现与本规则冲突，以本规则与当前 #2776 Work Goal 为准。

明确 superseded：

- “Worker 一个 Task 后必须 STOP”；
- “Worker 不得机械领取下一个 Owner-admitted READY Task”。

明确未授权：

- Worker 自主规划项目下一步；
- 本轮实现持续 Owner Runtime。
