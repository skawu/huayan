# 跨 AI 协作红线

> 状态：规范
> 语言：中文主体
> 维护人：Project Owner
> 最后更新：2026-09-15

约束 AI Agent 在本地 Developer、自身子 Agent、Plugin、外部服务 Agent 之间的协作行为。GitHub Issue / PR 与 canonical machine records 是任务、状态、结果与审计事实源；聊天不是第二任务数据库。

## 1. 本地 Developer ordinary execution：generic trigger only

Huayan 本地 Developer Agent 是同质 Worker。普通开发执行不得由负责人或其它 Agent 通过聊天复制某个 Issue/PR 形成 task-specific dispatch。

唯一正常触发形态是 generic trigger，例如：

`作为项目高级开发工程师，执行当前工作`

收到 generic trigger 后，Developer 必须按根 `AGENTS.md` 与 production control-plane 自主执行：

`Global Ready Queue -> Self Discovery -> CAS Claim -> Execute -> canonical Result -> release occupancy -> bounded resolve`

禁止：

- 在聊天中指定“Agent A 做 Issue X、Agent B 做 Issue Y”；
- 固定 product lane / governance lane / per-Agent queue；
- 用 `.agents/templates/agent-task-relay.md` 给本地 homogeneous Developer 做 ordinary dispatch；
- queue-empty 后通过 sleep/poll 等待未来任务；
- 把 Issue/PR 评论当成聊天派发替代物，或建立第二 Ready Queue / Claim DB / Result Store / Owner FSM。

任务目标、依赖、优先级、Gate、Acceptance、Claim/Result 均由 canonical GitHub facts / machine records 驱动。多个本地 Developer 使用同一 queue；每个物理 Agent instance 必须有显式、稳定、互不相同的 `agent_id`，并遵守 one Claim generation = one mutable writer。

## 2. 显式协作只适用于 bounded capability gap / 外部协作者

以下场景才使用显式任务指令：

- Owner 当前工具无法覆盖、确需其它 AI/Plugin/外部服务 Agent 的 bounded capability gap；
- 主 Agent 显式调用子 Agent / Skill / Plugin 完成一个有边界的协作步骤；
- 外部服务 Agent 不参与 Huayan 本地 Developer Global Ready Queue，需要明确输入/输出契约。

这类显式协作不得改变 Authority，也不得复制第二套任务生命周期。Issue / PR 仍是完整任务事实源。

协作遵循：

> 能引用，不复制；有增量，只写增量。

- **GitHub Issue / PR**：保存目标、范围、验收、Git/PR 要求、Stop conditions、Owner 裁决与验证证据。
- **显式协作指令**：仅引用目标 Issue/PR、从根 `AGENTS.md` 开始，并说明本轮 capability gap / 必要增量；不得复制厚重第二任务正文。
- **Agent 结果**：完整执行事实回写 canonical Issue/PR；聊天结果仅作非权威提示。

显式协作可使用：

- `.agents/templates/agent-task-relay.md`：仅用于上述 bounded external/explicit collaboration；**不得用于本地 Developer ordinary execution**。
- `.agents/templates/agent-result.md`：历史/跨协作薄状态信封；若 current Native-v2 已要求 canonical Result v2，则 Result v2 优先，模板不得成为第二 Result Authority。

## 3. 协作与 Authority 边界

- Owner Authority 内可由 Owner 当前工具直接完成的 GitHub、设计、Review、验收、管理动作，Owner 自己执行，不把 Owner 决策包装成 Developer 任务。
- Developer 只消费已合法进入 Global Ready Queue 的 executable generation；不能从聊天获得额外 mutation Authority。
- Plugin / 子 Agent / 外部服务 Agent 的结果必须绑定 canonical task facts；它们不能自行 Ready、Claim、Acceptance、Merge 或改写 Owner decision，除非现有 canonical contract 明确授权。
- shared checkout/index/HEAD 同一时刻只允许一个 source writer；true source parallelism 只允许 Owner 预先提供 distinct persistent primary workspaces；禁止 Agent 自行创建 worktree、secondary clone、repo copy、temp repo。

## 4. 结果落点与消费边界

- Canonical lifecycle result 以 current Native-v2 Result / Issue / PR facts 为准。
- Chat non-authoritative：聊天中的长报告、总结、状态文字不能单独驱动 close / Ready / merge / dependency progression。
- 对仍使用 `agent-result` 薄信封的显式外部协作，`check_agent_collaboration.py --validate-result` 继续提供 deterministic validation；reject 只允许 re-emit，不得重跑已经完成的 task/build/test。
- 历史 `completed / partial / blocked / needs-decision / failed` 薄信封兼容性不等于新增 lifecycle state，也不得覆盖 Result v2 状态语义。

## 5. 机器约束

`tools/ai-governance/check_agent_collaboration.py` 继续验证 `agent-task-relay.md` / `agent-result.md` 的结构与 Registry/Smoke wiring，但该 checker **不得被解释为本地 Developer 需要 task-specific relay**。

当前生产不变量：

- local Developer ordinary execution = generic trigger only；
- task-specific local chat dispatch = forbidden；
- explicit relay template = bounded external/explicit collaboration only；
- GitHub canonical facts = task/result Authority；
- no second queue / Claim DB / Result Store / scheduler / Owner FSM。
