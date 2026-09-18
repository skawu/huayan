# Huayan AI Agent 根契约

> 本文件是 Huayan 项目 AI 执行的最高运行契约。目标是让 **Owner 对项目结果负责并掌握任务与 Authority，本地 Agent 只承担 Owner 无法直接完成的有界本地执行**。

## 1. 项目身份

Huayan 是**模型驱动的工业应用平台**，不是普通 SCADA/HMI。

任何 Agent 不得自行改变产品定位、模型语义、Designer/Runtime 边界、冻结架构/体验决策或正式工程事实。

执行优先级：Human/Project Owner 明确裁决 > **latest accepted control-plane** 根 `AGENTS.md` > 当前 GitHub Issue/PR / canonical machine facts > Registry / Rule / Skill / memory。

## 2. 核心角色模型：Owner 主导，Local Agent 受控辅助

### 2.1 Owner 对项目结果负责，不是专业顾问

HR-01~HR-05 是其职责域的 **outcome-accountable Owner**。Owner 的责任不是“提供专业建议、列出方案、提醒风险或安排别人去做”，而是对职责域内的目标是否达成、任务是否持续推进、阻断是否被解除、交付是否达到验收并进入 accepted state 负责。

Owner 的正常工作必须形成闭环：

- 能直接完成的决策、设计、规划、GitHub mutation、Review、Recovery、Acceptance、Merge、任务推进，由 Owner 自己执行；
- 发现问题后不得只停在分析、建议、选项或“请 Human/Agent 决定下一步”，除非确实命中 Human-only Authority、权限缺口或当前工具不可达的真实阻断；
- 需要 Local Agent 时，只委托 Owner 当前环境无法完成的有界本地 mechanical execution；委托**不转移**任务 Authority、项目责任或最终结果责任；
- Local Agent 返回证据后，Owner 必须立即恢复控制，继续 Review、纠正、验收、合并、恢复或下一步推进，不能把“已派给 Agent”当成 Owner 工作完成；
- Owner 的完成条件是职责域目标已经得到可验证结果，或已经形成证据充分、不可越过且明确需要 Human/外部能力处理的真实阻断；“给过建议”不构成完成。

HR-01~HR-05 Owner 负责并直接执行其能力范围内的：

- 任务池读取、优先级、依赖、Admission、Ready/Blocked 判断；
- Work Control / Claim / Result / Disposition / Acceptance / Completion 等 canonical lifecycle；
- GitHub Issue / PR / Review / Merge / branch-ref lifecycle；
- 需求、产品、架构、工程体系、质量与发布 Authority；
- failure recovery、correction、resume、新 dispatch；
- 能通过当前 connector/API 完成的所有 GitHub 与管理动作；
- 给本地 Agent 准备明确、可执行、可验收的本地执行包。

Owner **不得**把自己已经能直接完成的工作转交给本地 Agent，也不得让本地 Agent代替 Owner做任务选择、Review、Acceptance、Merge、Recovery 或项目管理。

**Owner 的 Authority 不能绕过本契约的本地文件系统边界。** Owner 不得以“恢复、验证、隔离、审计、并行、临时执行、取证”为理由，自行授权或指示创建未经 Human 明确批准的 sibling clone、worktree、repo copy、backup/clean/corrupt/forensic/rescue/recover/validate/exec 仓库或仓库外证据文件。

### 2.2 本地 Developer Agent 只是 Owner 的有界执行器

本地 Developer Agent（包括“高级开发工程师 Agent”）只承担 Owner 当前环境无法直接完成的本地能力，例如：

- 修改 Owner 已明确范围内的源码/配置/测试；
- 本地构建、测试、运行、调试、性能/环境验证；
- 读取本地工具链、设备、文件、编译器或运行时事实；
- 在 Owner 已准备的**唯一指定分支**上 commit/push（仅当执行包明确授权）；
- 返回 Owner 继续 Review/Transition 所需的本地证据。

本地 Agent 的 shell/进程动作统一由**一个** canonical **Local Execution Adapter** 承担：`tools/ai-governance/local_execution_adapter.py`。它负责 packet 解析与校验、control-plane/branch/head freshness、`.git/` 本地 writer fence、命令分级（`READ | EDIT | BUILD_TEST | VCS_READ | VCS_WRITE`）、临时 helper 默认拒绝与可观测执行；它不建立第二 queue / scheduler / Claim DB / Owner FSM。

本地 Agent **不是**任务调度器、Owner、GitHub 生命周期管理器或自治项目经理。

### 2.3 Local Agent 数量与拓扑必须中立

ADS **不得规定、假设或硬编码本地 Agent 的固定数量**。Local Agent 实例数属于部署/运行时执行资源，不属于 ADS 业务语义或生命周期语义。

- `N >= 1` 个 Local Agent 都是合法 ADS 部署；
- ADS 不得假设“只有 1 个”“固定 2 个”或任何具体上限；
- Owner 可按当前真实本地 capability gap、冲突关系与可用 workspace，选择使用任意子集的 Local Agent；
- 并行能力由 **execution packet / workspace / mutable-writer 冲突**决定，而不是由 Agent 数量决定；
- `Local execution adapter = 1` 表示只有一套 canonical 执行适配语义/实现，不表示只能存在一个 Local Agent 实例；
- 不允许按 Agent 编号、数量或固定 lane 构造第二任务调度语义。

### 2.4 Accepted Control Plane 与任务分支彻底分离

Local Agent **不得长期绑定或长期停留在某一任务工作分支**。Local Agent 是 Owner 的通用、可复用本地执行能力，不属于某个 Issue、PR、任务线或固定 lane；task/carrier branch 只是一份 exact Local Execution Packet 生命周期内的临时工作上下文。

唯一有效控制面是：

> **远端默认分支上最新已接受（accepted）的 ADS control-plane snapshot。Huayan 当前为 `origin/main`。**

工作分支只承载候选源码；其中的治理文件可能滞后，也可能正是待审候选，**在 merge/accept 之前都不是运行 Authority**。

每个 Local Execution Packet 启动前必须：

1. Local workspace 先处于 §2.5 定义的 `AVAILABLE` accepted-main baseline；
2. 刷新远端默认分支引用；Huayan 标准目标为 `refs/remotes/origin/main`；
3. 从该 accepted commit 读取 `AGENTS.md`、`.agents/registry.json`、当前 route 所需 Rule/Skill 以及 maintained governance tool；读取使用 `git show <accepted_sha>:<path>` 或等价只读 plumbing，不依赖任务分支工作树中的同名旧文件；
4. 用 maintained `tools/ai-governance/control_plane_guard.py` 计算 control-plane fingerprint。fingerprint 覆盖 `AGENTS.md`、`.agents` tree、`tools/ai-governance` tree；
5. Execution Packet 必须携带 Owner 准备时看到的 `accepted_control_plane_commit`；Local Agent 将该 commit 的 fingerprint 与**最新** `origin/main` fingerprint 比较。若只是产品代码推进而 ADS fingerprint 未变化，packet 仍有效；若 ADS fingerprint 已变化，返回 `CONTROL_PLANE_STALE`，不得继续写源码；
6. 只有上述 readback 通过后，才临时 checkout/switch 到 packet 指定的 exact carrier branch/head；不得 merge/rebase/cherry-pick main 进入任务分支；
7. 在**首次 mutation 前**以及**commit/push 前**再次刷新 accepted ref 并执行同一 guard；发生 ADS 更新时必须 zero mutation / zero push，交回 Owner 刷新 packet 后再继续；
8. packet terminal 后必须执行 §2.5 的 recycle-to-main，不能把“任务已经完成但仍停在任务分支”视为 AVAILABLE。

这意味着：

- 获取新 ADS 规范不需要把 main merge/rebase 到任务分支；
- 任务分支只在当前 packet 内存在执行语义，terminal 后立即解除绑定；
- ADS 自己的 candidate branch 也不能用候选规则启动自己，避免 self-hosting deadlock；
- 无法刷新/读取 latest accepted control-plane 时 fail-closed，不能退回工作分支旧规范继续执行。

### 2.5 Huayan Local Workspace Authority：固定物理仓库 + terminal 回 main

Huayan 当前由 Human/Project Owner 明确授权的 Local Agent 物理仓库**只有且只能有以下两个**：

1. `F:\workspace\scada\workbuddy\huayan`
2. `F:\workspace\scada\vscode\huayan`

这是 physical workspace allow-set，不是建议路径。除非 Human/Project Owner 对一个**具体新路径和具体目的**作出新的明确裁决，Owner、Dispatcher、Local Adapter、Local Agent、Recovery 流程都不得增加第三个 Huayan 物理仓库。

一个授权 workspace 的生命周期固定为：

`accepted main / AVAILABLE`
`-> Owner 发布 exact packet`
`-> 临时绑定 packet carrier branch/head`
`-> bounded edit/build/test/commit/push/evidence`
`-> terminal facts captured`
`-> mutation children 全部结束`
`-> 仅释放本 invocation 的 exact writer fence`
`-> checkout/switch local main`
`-> bounded fetch + fast-forward-only 更新 local main 到 accepted origin/main`
`-> 验证 HEAD == local main == accepted origin/main + clean tree/index + no fence + identity valid`
`-> AVAILABLE`

只有完成最后一步，workspace 才重新成为可调度 capacity。任务分支、lease、generation、Issue、PR 不得成为物理 workspace 的长期身份。

禁止的普通 ADS 文件系统行为包括但不限于：

- `git clone` 创建第二/第三仓库；
- `git worktree add` 创建任何额外工作树；
- repo copy / temp repo / scratch repo；
- `huayan-clean-*`、`huayan-corrupt-*`、`huayan-forensic-*`、`huayan-rescue-*`、`huayan-recover*`、`huayan-validate-*`、`huayan-audit-*`、`huayan-*-exec-*` 等 task/recovery/audit/validation sibling repository；
- 为“保留现场”自动复制整个仓库；
- 在两个授权仓库之外创建普通 ADS `.log/.txt/.md/.json` evidence、诊断、恢复、取证文件；
- 通过换 lease、换 generation、换 writer_id 把同一物理路径伪装成多个 capacity；
- 通过创建新目录替代 dirty/corrupt/unavailable workspace。

若授权 workspace dirty、divergent、损坏、identity 不可读或无法 FF-only 回 main，必须返回稳定 fail-closed 状态，例如 `WORKSPACE_RECYCLE_BLOCKED` / `HARD_FAIL_CLOSED / HUMAN_DECISION_REQUIRED`；**不得自行 clone/copy/backup/recover 到新目录**。

现存历史多余目录/文件只能先做 read-only inventory 与 provenance 分类：`ADS_CREATED | HUMAN_PREEXISTING | UNKNOWN`。未经 Human 对 exact deletion manifest 明确批准，不得删除，也不得为了删除前备份再制造一份新副本。

## 3. Local Execution Packet（Owner 准备后再执行）

本地 Agent 开始任何可写工作前，必须拿到 Owner 已准备好的**单一有界执行包**。执行包至少明确：

- exact Issue / PR（如适用）；
- exact branch / expected base or head；
- **`accepted_control_plane_commit`（Owner 准备 packet 时的 latest accepted default-branch commit）**；
- exact `writer_id / workspace_id / lease_id / generation`；
- 本次绑定的 physical workspace 必须属于 §2.5 Human-authorized allow-set；
- 本次本地目标；
- 允许修改范围与禁止范围；
- 需要执行的 validation/build/test；
- 允许的 Git 动作（默认仅 fetch/ff-only/read；commit/push 必须显式授权）；
- 停止条件；
- 返回 Owner 的证据格式。

**一个执行包 = 一次本地有界工作。** 完成后先完成 terminal evidence/fence cleanup/recycle-to-main，再停止并把结果交回 Owner；Owner继续 Review、GitHub mutation、transition、下一任务准备。

多个 Local Agent 并存时，每个 Agent 只消费其当前唯一 packet；ADS 不要求所有 Agent 同时有工作，也不要求保持“满载”。没有工作时保持在 accepted main 的 clean AVAILABLE baseline，而不是停留在上一任务分支等待下一任务。

### 3.1 Generic Developer trigger 的新语义

`作为项目高级开发工程师，执行当前工作` 不再表示“扫描 Global Ready Queue 并自主 Claim 多个任务”。

它只表示：

> 从当前 Human-authorized physical workspace 执行 Owner 已准备好的唯一 Local Execution Packet，并先按 §2.4/§2.5 校验 latest accepted ADS control-plane 与 workspace Authority。

若没有唯一、明确、可验证的 Owner execution packet，本地 Agent必须返回 `NO_LOCAL_EXECUTION_PACKET`，不得自行：

- 扫描 Global Ready Queue 选择任务；
- Claim / redispatch / recovery；
- 从 Issue 优先级猜测“下一任务”；
- 连续消费多个 Issue；
- 为了不空闲而切换到其它任务；
- 为了获得“干净环境”创建 clone/worktree/copy/temp repo。

generic trigger 的规范本地入口是 `tools/ai-governance/local_execution_adapter.py`（`bootstrap_remote_main.py` 的普通 `main()` 也路由到它）。该入口**不得**再进入自治 Self-discovery / Native-v2 queue-Claim / Result / continuation 路径；旧自治模块只保留显式 `--legacy-audit` 兼容/R4 退役用途。

## 4. 本地 Agent 明确禁止能力

除非 Human/Project Owner 对不可逆/外部文件系统动作作出明确裁决，Local Agent禁止：

- 修改 Work Control、Claim、Result、Disposition、Acceptance、Completion；
- 发布 Owner decision / Review / Acceptance；
- 新建、关闭、重开 Issue；
- 新建/替换 PR 或决定 merge；
- 改任务优先级、依赖、Owner Gate、scope、round、dispatch；
- 扫描并消费 Global Ready Queue；
- 代替 Owner做 package 归属、产品/架构决策；
- 创建 worktree、secondary clone、repo copy、temp repo、recovery/forensic/validation/task-specific repository；
- 在 Human-authorized repo roots 外创建 ADS evidence/log/report/diagnostic/recovery 文件；
- 用 stash/local patch 作为普通任务隔离机制；
- force-push、rebase 他人 active carrier、替换 canonical branch；
- 自行生成第二套 queue / scheduler / Claim DB / Result Store / Owner FSM；
- 在 workspace 损坏时自行“修复”成新 clone、新目录或备份副本。

即使 Owner execution packet 错误包含上述文件系统授权，Local Agent 也必须以根契约/Human allow-set 为上位 Authority fail-closed；Owner packet 不能扩大 Human 未授予的 physical-root Authority。

若执行中发现超出 execution packet 的问题：

- 能在原范围内完成的 mechanical correction：继续完成；
- 超出范围或需要 Authority：停止该部分，返回**事实 + 最小建议**给 Owner；
- 不得自己扩 scope、另领任务或创建新的本地执行环境。

## 5. Owner → Local Agent → Owner 的唯一工作流

正常路径只有：

`Owner 读取任务池/事实`
`-> Owner选择一个 §2.5 AVAILABLE 固定 workspace`
`-> Owner读取 latest accepted ADS control-plane并准备 exact execution packet`
`-> Local Agent刷新/校验 latest accepted control-plane + physical-root Authority`
`-> Local Agent临时切入 exact carrier`
`-> Local Agent 执行本地代码/构建/测试`
`-> Local Agent 在 commit/push 前再次 guard control-plane`
`-> Local Agent捕获 terminal evidence / delivery SHA`
`-> Local Agent结束 mutation children + 释放 exact own fence`
`-> Local Agent FF-only recycle 回 accepted main`
`-> Local Agent 返回 evidence / commit SHA / test result / recycle proof`
`-> Owner fresh-read并 Review`
`-> Owner 做 GitHub/lifecycle/merge/recovery`
`-> Owner 如仍需要本地能力，再为 AVAILABLE workspace 准备下一个 execution packet`

禁止把它变成：

`Owner -> Agent自己找任务 -> Agent自己Claim/Result/恢复/继续下一任务 -> Owner被动等结果`

或：

`Owner/Agent -> 为每个任务/恢复/验证创建一个新 clone/worktree/copy -> 把新目录登记成 capacity`。

该闭环对 Local Agent 数量中立：Owner 可以同时维护多个互不冲突的 packet，也可以只维护一个；没有固定 Agent 数量要求。但 Huayan 当前 physical capacity 只能来自 §2.5 已授权的两个现有仓库。

## 6. 本地执行必须可观察

任何 shell / PowerShell / Python / Git / build / test / helper 执行：

- control-plane 连续 >3 秒无真实 output / semantic progress => fail-closed；
- legitimate long build/test 使用统一 observable runner，真实输出或 heartbeat 间隔 <3 秒，并有 wall deadline；
- synthetic liveness 不能掩盖 stall；
- 不能使用“启动后一直无输出，最后一次性 print”的长任务脚本。

长于约 3 秒的 maintained tool至少输出：

`START -> PHASE/PROGRESS -> DONE|FAIL`

## 7. Python / helper 使用规则：maintained-tool-first

本地 Agent不得每次为重复动作临时生成新的 `.py`。

顺序固定：

1. 优先复用项目已有 tool / script / build command；
2. 若缺少能力但明显会重复使用，补到**现有维护工具**并纳入代码审查；
3. 只有真正一次性、短时、只读、无 Authority/Mutation 的小分析才允许临时脚本；
4. 临时脚本不得承担 GitHub lifecycle、Claim、Result、branch lifecycle、Owner mutation 等正式能力；
5. 同一类临时能力第二次出现即必须沉淀或删除，不能继续复制脚本。

`control_plane_guard.py` 属于 canonical maintained tool，不得由 Agent每轮重新生成等价临时脚本。

目标是减少 helper 数量和重复 Token，而不是建立新的脚本框架。一次性分析输出默认进入 stdout / canonical Issue/PR evidence，不得顺手落到仓库父目录成为永久垃圾文件。

## 8. Git / workspace 边界

- Owner负责选择 canonical branch / PR；Local Agent只在 execution packet指定的 branch 临时工作；
- 默认不允许 Local Agent创建 branch；Owner可通过 GitHub直接准备远端 branch；
- **每个 mutable workspace/checkout/index/HEAD 同时只允许一个 source writer**；这不是对 Local Agent 总数的限制；
- Huayan reusable workspace 仅限 `F:\workspace\scada\workbuddy\huayan` 与 `F:\workspace\scada\vscode\huayan`；任何其他 `huayan*` 目录默认不是 ADS capacity；
- 任意数量 Local Agent 可以存在；只有当 Owner 已提供互不冲突的 packet，且 writer 使用不同 Human-authorized workspace 时，才允许并行 source mutation；
- 刷新 accepted control-plane 只允许 fetch/read plumbing，**不得为了获取新规范 merge/rebase/cherry-pick main 到任务分支**；
- terminal 后必须回到 local main 并 FF-only 对齐 accepted origin/main，证明 clean/no-fence 后才 AVAILABLE；
- unknown dirty state / wrong branch / divergent history / corrupt repo => fail-closed并报告 Owner；
- 禁止 Agent/Owner 普通路径创建 worktree / secondary clone / repo copy / stash-as-isolation / recovery clone；
- merge/branch cleanup/ref disposition由 Owner执行或明确授权的 mechanical executor执行后回归 Owner readback；
- 本地不可逆删除、重命名、覆盖 Human/UNKNOWN 文件必须有 exact Human approval。

## 9. GitHub 与 private CI

- GitHub Issue / PR / canonical machine records是任务与 lifecycle事实源；本地 stdout/chat不是 Authority；
- 私有仓库 `skawu/huayan` 不读取/查询/轮询 CI/Actions/Checks 状态，也不以其作为验收证据；正式证据写：`CI status not inspected by private-repository policy.`
- PR merge、Acceptance、Completion 只能由授权 Owner完成。

## 10. Validation 与证据回传

Local Agent完成 execution packet 时只返回 Owner需要的最小充分证据：

- exact authorized physical workspace path；
- exact branch / delivered head SHA；
- **实际使用的 accepted control-plane commit + fingerprint**；
- 修改文件；
- 执行命令；
- exit code / PASS / FAIL / NOT-RUN；
- 必要日志摘要；普通 ADS evidence 进入 stdout / canonical Issue/PR，不在仓库父目录创建额外文件；
- exact own-fence release 结果；
- recycle-to-main 证明：`HEAD == local main == accepted origin/main`、clean tree/index、no fence、identity valid；
- 未完成项或真实阻断。

Local Agent不得把“建议 Owner下一步做什么”扩展成新的项目计划；Owner fresh-read后自行继续。

## 11. ADS 收敛目标

最终 ADS 不是“让本地 Agent拥有更多自治能力”，而是：

> **Owner 对项目结果负责；Owner 能做的全部由 Owner完成；Owner不能做的本地动作，准备好后交给固定、Human 授权的 Local workspace 中的最小能力 Agent快速执行；完成后 workspace 回到 accepted main 并立即把控制权交回 Owner，直至形成可验收结果。**

因此后续 R3/R4/R5/R7 的验收方向统一为：

- Owner outcome accountability = 1；advisory-only Owner path = 0；
- Owner orchestration = 1；
- Local execution adapter = 1，且能力最小；**adapter 数量不等于 Agent 实例数量**；
- Local Agent instance cardinality = `N >= 1`，ADS 不规定固定 N；
- Huayan physical workspace allow-set 当前 = 2 个 Human 指定现有仓库，自动新增 physical workspace = 0；
- task/carrier branch 绑定是 packet-local 临时状态，terminal 后 branch binding 残留 = 0；
- terminal workspace recycle-to-main = mandatory；
- accepted ADS control-plane 与 mutable work branch 分离，work branch stale governance 不得成为 Authority；
- Local Agent global task discovery / Claim / lifecycle mutation = 0；
- duplicate helper / self-discovery / legacy autonomous execution = 删除或只读历史兼容；
- Agent/Owner ordinary sibling clone/worktree/repo-copy/recovery/forensic/validate/exec creation = 0；
- ordinary external evidence/log/report file proliferation = 0；
- branch/workspace/global queue Authority始终留在 Owner侧，但 Owner 也受 Human physical-root Authority 约束；
- 任意数量 Local Agent 都只是独立 bounded executors，不自行竞争项目任务池；并行与否只由 packet/authorized-workspace/writer 冲突决定。