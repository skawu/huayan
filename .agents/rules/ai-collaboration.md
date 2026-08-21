# 跨 AI 协作红线

> 状态：规范
> 语言：中文主体
> 维护人：Project Owner
> 最后更新：2026-08-13

约束任意 AI Agent 在需要其它 AI（含其它 Coding Agent、子 Agent、外部服务 Agent）协助时的协作行为。本规则是项目级协作契约，与运行期护栏同源，以本文件为事实源。

## 核心红线：显式任务指令，而非隐式期望

**任何 AI 需要其它 AI 协助完成工作时，必须向对方给出显式的任务指令。**

禁止以下做法：

- 仅在 GitHub Issue / Pull Request 中写入需求、结论或待办，就**默认对方会自动识别、读取并按其执行**。
- 假设"对方会看到 Issue/PR 就会主动接手"——这是无效的协作预期。
- 把 Issue/PR 作为唯一沟通渠道，而不向被请求方直接下达可执行的任务说明。

理由：

- Issue/PR 是**状态与决策的可审计记录**，不是任务派发通道。
- 不同 Agent 的上下文注入、读取链、运行期护栏各异；写入 Issue/PR 不保证被任何特定 Agent 读取或理解。
- 仅凭写入即假定对方执行，会导致任务静默遗漏、状态与事实脱节。

## 事实源与转发职责分离（轻量协作协议）

本规则不再要求发起方把 Issue/PR 已有的详细任务内容（目标、范围、验收、Git/PR 要求、Stop conditions）复制到转发文本中。协作遵循唯一原则：

> 能引用，不复制；有增量，只写增量。

- **GitHub Issue / PR**：完整任务事实源，保存目标、范围、验收、Git/PR 要求、Stop conditions、Owner/PO 裁决与详细验证证据。
- **人工/直接转发指令**：只作为极薄的任务路由信封——指明目标 Issue/PR、从仓库根 `AGENTS.md` 开始、读取当前有效事实源、以及本轮的必要增量（如最新裁决评论、某一轮 R1~Rn / F1~Fn 整改）。不复制 Issue/PR 已有内容。
- **Agent 结果回复**：只返回执行状态信封（状态 / Head / 关键完成项 / 核心验证摘要 / 阻断与裁决需求）；完整详情继续回写 Issue/PR。

新任务与既有 PR 整改转发、以及结果回复的统一格式见：

- `.agents/templates/agent-task-relay.md`（标准任务转发信封）
- `.agents/templates/agent-result.md`（标准结果回执信封）

不要求以下冗余字段：默认不要求 `【需人工转发给：...】`、`MANUAL_RELAY_REQUIRED`、`protocol` 版本号、`handoff_id`、或重新复制 Issue 中的 In Scope / Out of Scope / 验收矩阵 / Stop conditions 全文。只有未来出现多个 Agent 并行且存在路由歧义时，才允许在转发信封中增加 `目标 Agent：<role>`；该字段不得变成当前单 Agent 工作流的固定噪声。

写入 Issue/PR 本身不构成任务派发；但完整目标、范围、验收继续由 Issue/PR 拥有，转发只写引用与增量。

## 适用范围

- 跨 Coding Agent 协作（如主 Agent 调用子 Agent / Skill / 外部插件）。
- 人类通过某一 Agent 请求另一 Agent（或人工流程）协助。
- 任何"AI 产出 → 另一 AI 消费"的交接场景。

## 机器约束

`tools/ai-governance/check_agent_collaboration.py` 对 `agent-task-relay.md` / `agent-result.md` 进行 fail-closed 校验：模板必须引用 `AGENTS.md` + Issue/PR；不得内嵌厚重第二任务正文；默认不得出现 `需人工转发给` / `MANUAL_RELAY_REQUIRED` / `handoff_id` / 强制 `protocol` 字段；result 状态枚举严格为 `completed / partial / blocked / needs-decision / failed`；completed/partial 须有 `验证` 摘要、blocked/needs-decision 须有 `阻断` 与 `需要裁决`；不得用泛化 `## 结果` 代替 `状态`。

## 规范结果落点与消费边界（Post-V2.1-AT-02 / Issue #2222）

- **Canonical result acceptance point = GitHub Issue / PR comment**：每个跨 Agent 任务的最终 `completed / partial / blocked / needs-decision / failed` 结果必须作为对应 Issue/PR 的独立 comment 回写，正文只包含标准 `agent-result` 信封（极薄状态信封）；详细执行事实继续留在已有 Issue/PR 证据评论 / PR body，不复制进信封。
- **Chat non-authoritative**：聊天中的任何长报告、总结或状态文字都不能单独驱动 task close / Ready / merge / dependency progression；Coordinator / PO 只消费 GitHub canonical result comment。聊天中的长篇 `## 结果...` 即使存在，也仅视为非权威提示，不得据此关闭任务、Ready、merge 或继续依赖链。
- **Deterministic validation of arbitrary text**：`check_agent_collaboration.py validate-result --text "<envelope>"` 对任意 result-envelope 文本复用相同解析语义返回 accept（0）/ reject（非 0）与稳定诊断，不复制第二套 parser 逻辑。
- **Fail-closed 边界**：真正 hard gate 定义为“结果是否进入 Coordinator acceptance / dependency progression”，不是“是否阻止模型生成错误聊天文本”。缺失 `状态：`、非法 status、必填字段缺失、泛化 `## 结果` 厚报告或禁止字段 → reject。
- **Re-emit only**：reject 后只允许重新输出 / 回写标准 envelope；不得重跑已完成 task/build/test，也不得覆盖原执行证据。
- **可审计 acceptance**：Coordinator 的接受 / 拒绝依据必须能指向 canonical result comment 与 validator outcome；不新增厚重审计协议（`handoff_id` / `protocol`）。
