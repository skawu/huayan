# 自主执行工作流

> 状态：规范
> 语言：中文主体
> 维护人：Project Owner
> 最后更新：2026-09-09

约束 AI Agent 在业务 / 功能开发任务中的执行节奏，避免"做一步停一步"地频繁打断用户。本规则是项目级协作契约，与运行期护栏同源，以本文件为事实源。

## 任务开始前：一次性对齐

- 接到开发任务后，先完整梳理需求、拆分子任务、识别**所有需要用户决策的点**（技术选型、接口 / 契约边界、命名规范、范围取舍、依赖来源等）。
- 在**动手执行前**把需要确认的问题**一次性问清楚**，与用户对齐计划后再开始。
- 能用合理默认值推断的，直接假设并推进，不要为琐碎细节反复确认。

## 执行中：连续推进，中途不停

- 一旦开始执行，必须**连续推进到"开发 + 自测完成"**，中途不得因"下一步怎么做""是否继续""这样行不行"等常规问题停下来等确认。
- 不在每个子步骤后等待批准；按计划一气呵成完成编码、构建、自测。

## 仅在以下情况才暂停

- 真正的阻塞：环境 / 权限 / 外部依赖不可用，且无法绕过。
- 触及命令安全红线（如 `git checkout -- <文件>` 丢弃改动形式、工作空间外删除等）。
- 需求出现计划阶段无法预见的、会影响整体方向的重大歧义。

## 交付

- 完成后直接交付**可验收的成果**：构建通过、自测结果、变更说明，交由用户验收。
- 不自行合并主分支、不自行强制推送；验收后的合并动作依项目流程由用户 / Owner 裁决。

## Project-only mutation write-guard（Project 操作写保护）

经 `architecture.design` 的 `project-planning-operation` execution mode 与 GitHub Project 交互时，本 mode **只拥有 Project projection / audit**，不拥有 WBS decomposition、review 或 task planning：

- **只读投影优先**：默认仅读取 / 聚合已批准的 WBS / Parent Goal / FR-FE / DDG-IRG 事实，生成审计视图；
- **禁止 family（默认）**：`project-planning-operation` 不得把以下列入允许 mutation family —— WBS body mutation、repository file / branch / commit / PR、Milestone、Product / WBS semantic mutation。WBS body 修订必须回到 `architecture.design + wbs-planner` 的独立 planning task；
- **写前 Mutation Plan（最小）**：任何被显式授权的 Project 写操作前必须记录：
  - `target Project`：目标 Project 标识；
  - `allowed mutation family`：本操作允许的 mutation 类别（仅限 Project 字段 / native hierarchy 投影内）；
  - `expected item/edge/view delta/count`：预期增量与计数；
  - `forbidden mutation family`：明确禁止的类别（含上述默认禁止项）；
- **写后 full read-back（最小）**：写后必须回读并校验 `expected delta == actual delta` 且 `unrelated delta = 0`；不满足则 fail-closed，停止并回写事实缺口；
- **禁止越权**：不得借 Project 视图替代 review（`wbs-reviewer`）、不得自行发起 task planning、不得改写 WBS decomposition / Product Version / FR / FE / DDG / IRG；
- **回写落点**：仅向已授权的 Issue / PR 评论或 body 回写，不创建未授权 Atomic Task、不创建 branch / PR。

## Parent Goal Re-anchor Gate（父目标再锚定门）

本 Gate 防两类漂移：错误 Parent（引用缺失/替换/与 Authority 冲突），以及**合法 Parent 下的主线漂移**（Parent 正确，但被某个 child 的局部优化连续吸走主线）。进入 `architecture.design` 计划阶段（plan）或任何跨 Parent 的 WBS / Atomic Task 设计前，必须先完成父目标再锚定；**每个 child / Atomic Task 完成后，在创建、派发或切换到下一 child 前，强制形成最小 re-anchor record**：

- `Parent Goal`：当前有效父目标及其权威事实源；
- `Completed Child`：刚完成的 child / Atomic Task；
- `Remaining`：Parent Goal 尚未完成的直接剩余成果清单；
- `Next Direct Step`：拟创建的下一 child / 直接步骤；
- `Drift Check`：断言 `Next Direct Step` 是 `Remaining` 的直接成果、且非已 `Completed Child` 的局部优化。

**Gate 通过条件**：`Next Direct Step` 能证明直接承接 `Remaining`，且 `Drift Check` 通过。

**fail-closed 处置**：
- 若 `Next Direct Step` 只是刚完成 child 的局部优化、不能证明是 Parent Goal 的直接剩余成果 → 不得自动切主线，回到 `Remaining` 重新规划；
- 若 `Parent Goal` 已完成（Remaining 为空）但仍准备创建下一 child → 禁止继续创建 child，停止并回写；
- 若 Parent 引用缺失 / 替换 / 与 Authority 冲突 → 停止设计，回写事实缺口，不得基于推断的父目标继续分解或发起 task planning。

**范围约束**：Re-anchor 只消费既有事实，不新增、不重写父目标语义；Native hierarchy 改动不在本 Gate 授权范围内。

## 与测试红线配合

- 允许连续推进到自测通过，但只能通过正当修复，而非掩盖（见 `security-rules.md` §「测试与验证红线」）。

## A. Work Closure Gate（工作收口门）

每个正式工作在进入执行前必须明确：
1. `Work Goal`：唯一主目标；
2. `In Scope`；
3. `Out of Scope`；
4. `Definition of Done / DoD`：可客观验证的结束条件；
5. `Max Rounds`：不得大于 5；Owner 可显式设更低；
6. 允许的结束状态：`completed | partial | blocked | needs-decision | superseded | deferred`。

DoD 满足后必须进入 `CLOSING -> CLOSED`，不得因为"还能优化"继续创建 child/correction/task。

## B. Scope Drift Guard（范围漂移守卫）

执行中新发现事项默认不得进入当前 Scope：
- 只有"不处理该事项就无法满足当前 DoD"的直接 blocker，才允许以**最小阻断修复**纳入当前工作；
- 非 blocker 只能记录 Follow-up / Backlog，不得改变当前 Work Goal；
- 不得从做 A 漂移到顺便做 B/C/D；
- 新 blocker 纳入时必须记录它与当前 DoD 的直接因果关系。

## C. Long-task Convergence Gate（长任务收敛门）

以下任一条件触发后，在创建/派发下一执行轮次前必须先完成 Convergence Review：
1. 同一 Work Goal 已完成 5 个 material rounds 仍未达到 DoD（即试图进入第 6 轮）；
2. 连续 3 轮出现同一 failure cluster；
3. 已声明修复的问题再次出现。

`material round`：同一 Work Goal 下一个实际推进结果的 Atomic Task / correction / rerun / PR 实施轮次；纯状态读取、Owner 等待、无执行的 invalid carrier 不得用于规避或虚增轮数。

Convergence Review 至少检查：Goal drift、根因判断、任务拆分、执行顺序、Validation/evaluation baseline 是否过时、正式事实源是否漂移、Agent/工具/执行环境选择是否错误、Scope 是否膨胀。

Review 决策只能是：`continue | replan | consolidate | stop-scope-expansion | needs-decision`。

除 `needs-decision` 外，Agent 必须自行完成调整并继续，不得把"反思本身"转交 Owner。

## D. Hard Stop / Closure Record（硬停止 / 收口记录）

达到 DoD 时必须形成最小 Closure Record：
- Work Goal；
- DoD evidence；
- Final Scope / Out-of-Scope；
- rounds used；
- unresolved non-blocking follow-ups；
- Exit State。

`completed` 后禁止继续创建属于同一 Work Goal 的 child/correction；后续优化必须成为新的工作并拥有新的 Goal/Scope/DoD。

## E. Runtime Action Gate 引用（#2294）

本文件的 material round / Work Closure / Scope Drift / Convergence 语义由统一机器入口 `tools/ai-governance/check_runtime_action_gate.py` 消费为动作前 `ALLOW`/`BLOCK` 判定（根 `AGENTS.md` 已加短指针）。写动作前必须取得机器 receipt；本文件不重写既有语义，仅作为该 gate 的语义事实源。

## F. Self-discovery Run-Loop（V3-AT04 AUTONOMOUS-RUN-LOOP-01，Issue #2278）

Self-discovery Mode 在 Claim 赢家后，必须在本节纪律下把 selected Ready Package 接进真实执行循环。本节约束为治理层规则，代码实现见 `tools/ai-governance/self_discovery.py`（在 `#2275 Resolver + #2276 仲裁` 之上作为结构化 handoff glue，**不复制队列语义**）。

- **F1 PRIMARY_MODE 默认（#2278-G1）**：Self-discovery Mode 一旦确定即保持该模式；旧任务遗留的干净分支、或用户未给显式 Issue/PR 指针，**不得**把模式翻转为 Explicit，也不得因旧分支而回退到等待下一条人工指令。
- **F2 同 session 自动续跑（#2278-G2/G3）**：Claim 赢家确认后，selected Ready Package 必须**在同一 Agent session 自动成为当前执行任务**；控制平面不得 `return` 停住。自动继续 `Preflight → workspace/branch → 实现 → 验证 → commit/push → Draft PR / waiting-independent-review`，仅真实 Gate（Runtime Gate `BLOCK` / branch `BLOCK` / PR `BLOCK` / fail-closed）才停止。
- **F3 open-task 分支安全切换（#2278-G4，B2 fail-closed）**：切换前 workspace 树必须 **tracked + untracked 全干净**（无未提交/未跟踪改动），否则 `BLOCK`——新旧任务**不得混用同一 workspace**。生产 Gate **不得**使用 broad-directory exemption（如整目录 `.agents/**`、`tests/` 豁免）；unknown dirty 状态不得被静默忽略，按 `#2272` 进入带明确 `isolation_reason` 的 `EXTERNAL_WORKTREE_MODE`，否则 `BLOCK`。
- **F4 禁止第二 Ready Queue（#2278-G5）**：复用同一 `#2275` Ready Queue Resolver 与同一 machine-state carrier；**不得**另建第二 Ready Queue / task DB / scheduler / daemon。续跑逻辑只允许作为 `#2277` resolver 之上的结构化 handoff，不得复制队列语义。
- **F5 machine-readable handoff（#2278-B3）**：续跑输出的 selected execution context 必须为**稳定机器可读结构**（如 `huayan.selected_execution_context/v1` JSON），不依赖自由 stdout 文本。CANONICAL RULE：LLM Agent session 是真正的 execution engine，**MUST consume 该 context 并继续**（不得把 `exit 0` / `PASS-RESUME` 当作已完成交付回给用户）；真实执行→Draft PR 的证明由 `#2333` 在 merge 后立即做 no-Issue session acceptance，若只停在 selected/claim/handoff 则 AT04 acceptance FAIL。

## G. Workspace/Branch Entry Gate 引用（TD14-WBS07-01，Issue #2333）

任何会产生 repository tracked mutation / commit / push / PR 的任务，在选定任务分支后、第一个 tracked mutation 前必须经统一机器入口 `tools/ai-governance/check_runtime_action_gate.py --action enter-task` 取得 `ALLOW` receipt。Gate 机械校验 repo identity、fresh remote base、当前分支与 canonical 任务分支绑定、`git status` 分类、同 workspace 任务占用；wrong workspace / wrong branch / shared dirty / stale base / repo 内嵌套 worktree 一律 fail-closed（GATE151..158）。Explicit Task 与 Self-discovery 两入口共消费同一 Gate；本节不复制 #2266/#2272 冻结模型，也不修改 Ready Queue/Claim 语义。

## H. Ready Admission Gate 引用（TD19-WBS08-01，Issue #2338）

`state=ready` 的 execution package 在进入正常执行（首个任务分支 tracked write 前）必须经统一机器入口 `tools/ai-governance/check_ready_admission.py --issue <N>` 取得 admission `PASS` receipt：机械证明该 Issue 在 canonical Project `Huayan 产品开发` (#2) 恰好登记一次（GATE162/163）、WorkType 与 ProductStage 字段匹配（GATE164/165）、Parent WBS Issue 自身已登记于 Project（GATE166）、Owner Gate=approved 且包状态为 ready（GATE167/168）；事实读取失败 fail-closed（GATE161）。期望事实只取自 Issue 正文 Owner 记录，Project 事实只经 `gh api graphql` 只读回读；Developer Agent 仅在 Owner facts 完全显式时执行 matrix-7 机械字段投影（写后必须 full read-back：expected delta == actual delta 且 unrelated delta = 0），任何歧义 → needs-decision 不 mutation。不建第二 Project/task DB，不把 backlog/defined/deferred/blocked 晋升为 ready。

## I. Project Fact Capture-before-dependency（#2369）

事实流转链路固定为 `Conversation → Project Capture → Canonical Fact → Implementation`。

- **I1 聊天不是长期事实源**：聊天只承载 intake 指令、探索过程与任务指针；已形成的结论不得仅以聊天记录作为后续依赖依据。
- **I2 capture-before-dependency**：若聊天中形成会影响下列内容的**明确 Owner 决策或已收敛结论**，则在任何依赖它的下游任务进入 `implement` / `restructure` 之前，必须已存在可引用事实——GitHub Issue、Decision 或 formal-doc pointer：
  - 产品定位、术语、边界；
  - 行业/场景规划；
  - 架构裁决；
  - Product Version / Feature / WBS；
  - 冻结 UI/交互；
  - AI Governance 规则。
- **I3 缺失即停**：无上述 pointer 时不得进入下游 `implement`/`restructure`；须先完成 capture 并回写 pointer，或按 Owner Gate 停止待裁决。
- **I4 单一事实源**：禁止为承载此类事实新建第二事实源、知识数据库、第二 Project 或知识治理层；只能沿用在用的 GitHub Issue/Decision/formal-doc/Project 体系。
- **I5 与其他 Gate 的关系**：本约束不替代也不放宽 Atomic Task Gate、Owner Gate、Runtime Gate 与 Ready Admission Gate；它只约束"事实在被依赖之前必须已落库"。§H 的机械投影仅覆盖 Project 字段，不覆盖本节的语义 capture 判定。

## J. Owner Pending Intake 强制入口（#2638）

Owner generic trigger（`作为 HR-01~HR-06 负责人，执行当前工作` 或等价 Owner 入口）在产生任何 outbound 动作前，必须先消费 canonical Owner Pending Intake。

- **J1 顺序固定**：`Pending Intake -> Review/Decision/Recovery/Disposition -> pending_intake_after=0 -> outbound work`。outbound work 包括：planning、新 Ready、dispatch、merge、新任务创建。顺序不得颠倒或省略。
- **J2 单一入口**：Pending Intake 只经同源机器入口（现有 `tools/ai-governance/owner_v2.py --role <HR-0x>`）取得；不得用聊天印象、Issue 评论摘要或工具展示窗口替代机械读取。
- **J3 禁止截断推断**：不得因 Issue 评论过长、工具输出被截断就推断"Agent 未执行/无回执"。若上一轮存在 Owner dispatch/action comment，必须以 `source dispatch/comment id + current dispatch/result` 锚定查找对应 Developer receipt 与 Result v2；读不到即按 fail-closed 处理，不得据此重复派发。
- **J4 blocking 禁重发**：本角色仍有 blocking Pending Intake 时，禁止对同一 dispatch/action 重复派发；必须先完成该 intake 的 disposition（含 mechanical failure 的 recovery 决策）。
- **J5 mechanical stop 必须形成 canonical Result**：Developer 侧因 Claim/continuation/control-plane 机械失败（如 `B-CLAIM-ORCHESTRATION`）停止时，必须在返回前发布 exactly-one current-dispatch Result v2（`failed-mechanical`，pre-PR 不带 PR/head 身份，含 machine code/reason、start_sha、是否写入 Claim 及 claim_id/comment_id、`docs=false/pr=false`）；不允许只输出自由文本"需要裁决"后停止。该 Result 必须能被 J2 的 Pending Intake 无人工转发发现。
- **J6 Authority 来源不变**：action Authority 继续取自 Issue 静态 Primary/Acceptance/Execution ownership（含 §H 的机器投影），**不得**从 `agent_id` / `executor_profile` 推导 Owner 角色。
- **J7 恢复不改 Claim 语义**：Claim 冲突恢复沿用既有 Owner FSM（`ready -> blocked` 后按合法 resume/new dispatch 回到 `ready`，同一语义 round）；**不改** `earliest active Claim wins` 仲裁语义，不新增第二 Claim DB/queue/scheduler；**禁止**把"编辑/删除 Claim 评论"作为长期恢复协议（Claim/Result/Disposition 记录均为 append-only 审计事实）。
- **J8 旧 generation 不污染新 dispatch**：Owner disposition 与 Result 只消费其自身 dispatch；recovery 到新 dispatch 后，旧 Result/Disposition 不得被新 generation 消费。

## 搂K Native-v2 鐢熶骇 hard cutover锛圧B-06 鎺緸鏀舵暃锛?
- 鏅€?generic Developer 鍏ュ彛浠呰繘鍏ュ敮涓€ Native-v2 鍏ㄥ眬闃熷垪锛歄PEN 浠诲姟 -> 鎭颁竴 Work Control v2 -> Native Queue -> 鍚屼竴 resolver锛坧re/post Claim锛?> Claim v2 -> execution context -> continuation/closure -> canonical Result v2锛泀ueue-empty 鏄湰娆¤繍琛岀殑姝ｅ父缁堢偣锛?*姘镐笉鏄?v1 fallback 淇″彿**銆?- 鍙墽琛?v1 Queue/Claim/machine-state 鏉冨▉璁℃暟 = 0锛沴egacy v1 鎺у埗闈粎瀛樹簬 \ootstrap_remote_main --legacy-audit\ 鏈夌晫瀹¤寮€鍏充箣鍚庯紝淇濈暀鍘嗗彶銆佷笉鏀瑰啓銆佷笉鍙墽琛屻€?- 杩佺Щ锛坴1->v2锛変负 Owner 渚у崟鍚戣緭鍏ワ紙ative_v2_migrate.py\锛夛細淇濈暀 Work Goal/package 韬唤銆乺ender->parse 绮剧‘ readback銆佽縼绉诲悗鎭颁竴 v2 鏉冨▉涓旀棤鍙墽琛?v1 鏍囪銆?- 闈欐€佹敹鏁涜瘉鏄庯細\	ools/ai-governance/check_native_v2_cutover.py\锛堝叆鍙?鏉冨▉/闆跺洖閫€/鎺ョ嚎/32 椤?traceability mapped=32, unmapped=0锛夈€?
