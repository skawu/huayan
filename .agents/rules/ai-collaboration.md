# 跨 AI 协作红线

> 状态：规范
> 语言：中文主体
> 维护人：Project Owner
> 最后更新：2026-09-15

本规则约束 Owner、Local Agent、子 Agent、Plugin、外部服务 Agent 的协作边界。GitHub Issue / PR 与 canonical machine records 是任务、状态、结果与审计事实源；聊天不是第二任务数据库。

## 1. Owner 主导，Local Agent 只执行 bounded packet

Huayan ADS 的正常协作链只有：

`Owner -> exact Local Execution Packet -> Local Agent mechanical execution -> evidence -> Owner`

`作为项目高级开发工程师，执行当前工作` 的唯一语义是：执行 Owner 已准备好的当前唯一 packet。它**不再**表示扫描 Global Ready Queue、自主 Claim、多任务连续执行或管理 lifecycle。

没有唯一合法 packet 时，本地 Agent返回 `NO_LOCAL_EXECUTION_PACKET`，不得自行找任务。

禁止 Local Agent：

- 扫描/消费 Global Ready Queue；
- 自主 Claim / Result / Disposition / Acceptance / Completion；
- 自主 recovery / redispatch / correction / next-task；
- 创建 replacement branch / PR / worktree / secondary clone / repo copy；
- 代替 Owner做 Review / merge / task selection / package ownership；
- 建立第二 queue / Claim DB / Result Store / scheduler / Owner FSM。

Owner能够通过当前工具直接完成的 GitHub、管理、Review、Recovery、Acceptance、Merge 等动作必须由 Owner自己完成，不包装成本地 Agent任务。

## 2. Local Agent 数量中立

ADS 不规定 Local Agent 固定数量。`N >= 1` 均合法。

Owner 可依据当前真实 local capability gap 准备 0..N 个互不冲突 packet；Local Agent是否并行只由 packet/workspace/mutable-writer 冲突决定，不按 Agent编号、数量或固定 lane 决定。

同一 mutable workspace/index/HEAD 同时只允许一个 source writer。Local Agent不得自行创建 worktree/clone/temp repo来制造并行。

## 3. 协作指令必须薄且有 Authority 边界

Owner-prepared Local Execution Packet 只描述本轮本地 capability gap：

- exact task / PR / branch / expected head；
- latest accepted control-plane commit；
- 本地目标；
- allowlist / denylist；
- validation；
- Git 权限；
- 停止条件；
- evidence format。

不要复制第二份完整 Issue正文或建立聊天任务数据库。

子 Agent / Plugin / 外部服务 Agent 同样只能得到 bounded capability instruction；其输出必须回到当前 Owner，由 Owner判断是否进入 canonical事实。

## 4. Local execution hygiene 无条件生效：临时文件绝对禁止

所有本地实现/验证协作无条件加载 `.agents/rules/local-execution-hygiene.md`。

硬约束：

- `temporary_helper_budget: 0`
- `forbidden_generated_helpers: true`
- `edit_mechanism: editor|apply_patch|maintained_tool`

本地 Agent 不得创建、生成、执行或删除临时 `.py/.ps1/.sh/.cmd/.bat`，也不得使用 `python -c`、here-doc、PowerShell 动态脚本承担任何源码 mutation、批量 rewrite、Git/GitHub lifecycle 或 validation orchestration；不存在 Owner 授权例外。

重复能力扩展已有 maintained tool 或交由 R3 canonical Local Execution Adapter，不得每轮重新生成 helper。

## 5. 结果与 Authority

Local Agent完成 packet 后只返回最小充分证据：exact head、changed files、commands/results、accepted control-plane commit + fingerprint、真实 blocker。

Local Agent的 stdout/chat不是 canonical Result，不驱动 Ready/close/merge/dependency progression。Owner fresh-read后继续 Review / lifecycle / merge / recovery。

Plugin、子 Agent、外部服务 Agent的输出同样不能自行改变 Work Control、Owner decision、Acceptance 或 branch/PR Authority。

## 6. 旧协作语义失效

下列旧语义全部失效，R4后续负责物理删除 legacy 实现/模板/checker：

- Local Developer `Global Ready Queue -> Self Discovery -> CAS Claim` ordinary execution；
- task-specific Local Execution Packet 被视为“禁止派单”；
- homogeneous workers自主竞争项目任务池；
- Local Agent自主发布 canonical Result并连续领取下一 Issue；
- Local Agent固定 product/governance lane；
- Agent-created worktree / secondary clone / repo copy。

现有 `.agents/templates/agent-task-relay.md` 只能作为历史兼容或 Owner明确授权的外部/子 Agent bounded collaboration模板，不得恢复 Local Agent自治 lifecycle。

## 7. 机器约束方向

R3 必须把本规则机械化到 one Local Execution Adapter：packet validation、command classification、helper budget、workspace writer fence、control-plane freshness、observable execution均由 adapter统一执行。

R4 删除/退役与本规则冲突的旧 self-discovery、Claim、relay、worktree、multi-task session执行面。
