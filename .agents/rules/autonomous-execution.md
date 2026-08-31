# 自主执行工作流

> 状态：规范
> 语言：中文主体
> 维护人：Project Owner
> 最后更新：2026-08-31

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

## E. Native-v2 Mutation Gate

普通 Developer 执行只有一个动态授权入口：当前 Issue 的 exactly-one `huayan-work-control:v2`。`machine-state/v1`、legacy execution block、Claim-v1、历史 Review 推断与本地 workspace 均不得授权 mutation。

写动作前必须按同一 Resolver 完成两次判定：
1. fresh-read Work Control、Structural Admission、dependency、Claim/Result、任意 base 的 open PR、branch 与必要 ancestry facts；
2. pre-Claim Resolver 仅决定是否尝试 Claim；
3. append Claim v2 后 exact reread/arbitrate；
4. 再 fresh-read上述 live facts，并用**同一个 Resolver** post-Claim 判定；
5. 只有 `EXECUTE(fresh|resume|correction)` 才可进入 workspace/branch/实现 mutation。`WAIT | SKIP | BLOCK` 均为零实现写。

Claim v2 与 Result v2 只作为 append-only evidence；mutable task execution Authority 始终 exactly one Work Control v2 / one current `dispatch_id` generation。

## F. Native-v2 Run Loop

Self-discovery 与 Explicit Task 两种 writable 入口都从实际 remote `main` 运行 Native-v2，差别仅在是否带 `--issue` 过滤；不得存在第二普通执行路径。

- **F1 Native Queue**：Self-discovery 直接扫描 OPEN Issues 的 Work Control v2，按 `P0>P1>P2>P3 → queue_order → Issue` 排序；legacy-only Issue 不进入 Queue；queue empty clean-exit，零 v1 fallback。
- **F2 Claim 与同 session 续跑**：pre-Claim `EXECUTE` 后发布 exact 40-hex `start_sha` 的 Claim v2；post-Claim rere读/仲裁/Resolver 再次 `EXECUTE` 后，必须在同一 Agent session 把该 task 变成当前执行任务，不得停在 selection/context。
- **F3 实际 handoff**：`tools/ai-governance/bootstrap_remote_main.py` 调用 `native_v2_workspace.py` 物化/复用隔离 task worktree 与 canonical branch；输出 `NATIVE-V2-HANDOFF`、`must_continue=true` 后，Agent 连续执行 `实现 → 验证 → commit/push → Draft PR → Result v2`。本地 workspace 仅为可丢弃执行状态，`authority=false`。
- **F4 waiting-review**：当前 dispatch 已有 Result v2 且绑定 live PR/exact head 时 Resolver 返回 `WAIT(review)`；不得为了等待 Review 续 Claim 或继续代码 mutation。
- **F5 correction/resume**：Owner FAIL 只更新同一 Work Control（revision/round/new dispatch/correction binding）并复用同一 PR；restart/reclaim 只凭 GitHub Control/Claim/PR/Result/ancestry 恢复，不以本地状态授权。
- **F6 Result v2**：Developer 结束实现必须 append immutable、dispatch-bound Result v2，包含 Work Goal/package/PR/exact 40-hex head/round/validation evidence；同 dispatch 相同结果幂等，冲突 fail-closed。

不得另建 Ready Queue、task DB、scheduler、daemon、Developer runtime carrier 或独立 correction store。

## G. Workspace / Branch / PR Gate

`tools/ai-governance/native_v2_workspace.py` 是 post-Claim `EXECUTE` 后的隔离 workspace materializer：

- canonical branch 由 Native-v2 route/Issue 唯一推导；
- fresh：远端/本地均无该 branch 才可从 Claim `start_sha` 创建，且创建后 HEAD 必须 exact 等于该 SHA；
- resume/correction：必须已有 canonical remote branch；只复用 canonical branch/同一 PR；
- 已登记 worktree 必须存在且 clean；remote/local 可证明单向祖先关系时仅允许安全 fast-forward/reuse，diverged 或 unregistered path collision 一律 BLOCK；
- branch/PR inventory、PR head/base 与 ancestry 不可读时 fail-closed；不得把“读取失败”转换成“不存在”；
- local workspace/branch presence 本身永远不是执行 Authority。

PR 创建/复用必须消费 current Work Control + current Claim + live branch/PR facts；replacement branch、wrong-base PR、duplicate associated PR 均不得继续。

## H. Structural Admission 与 Owner Ready

Structural Admission 是 **Ready-independent** 前置 Gate，由静态 task contract + canonical Project/native hierarchy live facts决定，不读取 legacy Ready 状态。

必须机械证明：
- Issue 在 canonical Project `Huayan 产品开发` (#2) exactly once；
- WorkType、Product Stage、Product Version exact match；
- Parent WBS 自身已 admitted；
- GitHub native parent exact match且无歧义；
- Owner Gate 为 `approved` 或明确 `not-required`。

事实不可读、重复 Project item、字段不匹配、Parent drift 或 Owner Gate 不可执行均 fail-closed。只有 Structural Admission PASS 后，Owner 才能通过 `native_v2_owner.py` 首次发布 Work Control `state=ready/revision=1/new dispatch_id` 并 exact read-back；首发 Ready 在已有 Control 时必须 BLOCK，后续只允许 correction/reclaim/completed 等同一-carrier 单调 transition。

Developer 不得写 Work Control，也不得通过修改 task body、legacy execution state 或 Project 字段自行制造 Ready。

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
- **I5 与其他 Gate 的关系**：本约束不替代也不放宽 Atomic Task Gate、Owner Gate、Native-v2 Mutation Gate 与 Structural Admission；它只约束"事实在被依赖之前必须已落库"。§H 的机械投影仅覆盖 Project/native hierarchy 事实，不覆盖本节的语义 capture 判定。

## J. V3 运行模型：一池、角色视图、全局 Developer、单任务占用

机器投影见 Registry `governance_policies.native_v2_role_triggers` 与 `native_v2_operating_model`；纯逻辑实现见 `tools/ai-governance/native_v2_roles.py`。

- **J1 唯一规范触发**：`作为{角色}，执行当前工作`。历史 generic 短语只能作为机器标记 deprecated 的别名归一化到同一 role-aware Native-v2 路径，**不得形成第二队列/resolver/Authority**；HR-00 不是自治 generic 执行角色。
- **J2 一个规范工作事实池**：GitHub Issue/PR + 静态任务契约 + exactly-one Work Control v2 + append-only Claim/Result + live Project/Git 事实。角色队列只是该池的**派生只读视图**；禁止可变角色队列文件/库/carrier/守护进程。所需 #2434 归属字段缺失或歧义时 fail-closed，动作超出所调用角色 Authority 时 fail-closed。
- **J3 全局 Developer 池**：Developer generic 触发扫描**全部** OPEN Native-v2 Ready 任务，按 `P0>P1>P2>P3 -> queue_order -> Issue` 全局排序；`Primary Responsible Role`/任务来源不得分区 Developer 队列，`executor_profile` 仅作执行能力匹配。
- **J4 单任务占用**：新 Claim 前由 live GitHub Claim/Result 事实推导 agent-global 占用。已持有一个 live winning Claim 且该世代无 `waiting-review` Result 时，generic 触发**必须**恢复/继续该任务且**不得** Claim 另一任务（即使出现更高优先级 Ready）；有效 `waiting-review` Result 释放占用；同一 agent >1 live winning Claim 为 invariant breach，fail-closed BLOCK。**禁止用本地 branch/worktree/历史推断占用**；占用判定须在仅凭 GitHub 事实重启后可复现。
- **J5 Developer-Closable Ready**：Developer 执行任务须为可一次 dispatch 闭合的 Atomic Task，并在静态任务契约显式声明 `Developer Closure: Result v2 / waiting-review`；缺失/非原子/实现中需 Owner 裁决的范围一律 Ready BLOCK/replan/split。这是静态 authoring/admission 事实，**不新增 Work Control 字段**（19 字段面不变）。
- **J6 执行闭合**：`Claim -> isolated workspace -> implementation -> required validation -> commit -> push -> exactly-one Draft PR create/update -> Result v2 -> waiting-review`。活动 Developer 在 Result 或真实 BLOCK 前不得主动切换任务；generic 重入在被占用时恢复同一任务，仅 selection/context 返回视为 FAIL。
- **J7 可弃工作区释放**：Result 精确 read-back 成功后，仅当工作区干净且本地 HEAD/分支与已发布远端规范分支 head **完全相等**才允许机械释放（见 `native_v2_workspace.py --release`）；dirty/ahead/diverged/unpublished 一律 fail-closed，绝不删除或覆盖。远端分支与 PR 始终保留供 Review/correction；correction/restart 只从 GitHub + 远端 SAME branch/SAME PR 重建，不依赖原 Developer 会话/工作区。工作区始终 `authority=false`。
- **J8 纠正纪律**：Owner Review FAIL 使用 SAME Issue + SAME Work Control carrier + 新 dispatch generation + SAME branch/PR；可由任一兼容 Developer 资源从远端事实 Claim。**重复的语义/Authority 失败不得演变为无限 Developer 编辑循环**——STOP 并交回责任 Owner 角色 replan/redefine/split。
- **J9 Agent 临时工作区（Q16）**：唯一仓库内 Agent scratch root = `<repo>/temp/`；**可持久、可跨任务复用**，物理删除不是完成要求；正式交付物只进规范仓库路径，永不入 temp；`temp/` 为 `authority=false`——Claim/Result/恢复/纠正不得依赖其内容；`.gitignore` 的 `temp/` 保护必须持续有效；**禁止** tracked/staged/force-added/committed/PR-diff/发布制品路径出现在 temp 下；pre-commit/pre-push/pre-Result 必须调用唯一仓库安全门 `tools/ai-governance/temp_workspace_guard.py --gate`，违规即 BLOCK；重启/纠正只从 GitHub + 远端 SAME branch/SAME PR 重建，忽略陈旧 temp 内容。机器策略见 Registry `governance_policies.agent_temporary_workspace`。
- **J10 风险比例验证与可观测性（Q17）**：机器词汇恰为 `focused` / `impacted-profile` / `full-profile` / `production-acceptance`；普通 Atomic Task 默认 `focused -> impacted-profile`，**无显式 escalation trigger（hard-cutover、release/HR-05 final gate、shared schema/contract/security/toolchain、不可定界跨模块影响、任务 DoD 要求全量、credible evidence gap）禁止机械全量**，"为安全"不是 trigger；correction 默认只重跑受影响 check + 必要依赖链；`already-covered` 复用必须五条证明齐备；**长时验证必须流式可观测**（`tools/ai-governance/validation_runner.py`：`[VALIDATION i/N]` 进度、子进程静默至多 30 秒一条 HEARTBEAT、心跳仅 liveness、**禁止 ETA**、hard timeout 仅当 check/profile 定义）；`required_checks` 永远是 catalog。机器策略见 Registry `governance_policies.validation_execution_policy`。
