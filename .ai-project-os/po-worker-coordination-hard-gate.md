# PO 代理与 worker 协调交互硬门禁

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-21
> 关联：#431、#435、#440、#236、#317

## 1. 目的

本文固化 Huayan 中 Project Owner、Project Owner 代理、worker/Codex/DeepSeek TUI 之间的协调交互硬门禁。

本门禁整合了 PO 协作流程（原 `po-human-forwarding-protocol.md`），同时不替代 `batch-pipeline-self-review-protocol.md`、`ai-development-standard.md`，而是把聊天转发模板、PO 代理工作状态输出模板、worker 三行回复格式和禁止事项集中为首次接手必读规则。

## 2. 最高原则

1. GitHub Issue / PR / Batch Task Package 是唯一事实源。
2. 聊天不是任务源，不能承载完整任务正文。
3. PO 人工转发只传 GitHub 指针。
4. worker 必须回 GitHub 读取完整任务，不能根据聊天长文执行。
5. worker 必须先在 GitHub 回写 claimed / plan / result，再用聊天三行格式通知。
6. worker 聊天回复只能包含 `状态 / 对象 / 下一步` 三个字段。
7. worker 不得在聊天中展开结果、验证、命令输出、文件清单、执行明细或复盘说明。
8. PO 代理复核时必须回 GitHub 读取 Issue / PR / Batch Result / 评论，不得依据 worker 聊天汇报直接裁决。
9. 未被 Project Owner 明确要求讨论、复盘、分析原因或比较方案时，PO 代理默认处于工作状态。
10. 工作状态下，PO 代理输出必须服务于推进任务，不得长篇解释、开放式聊天或无休止与 PO 讨论。
11. `completed` 只能由 PO 代理或 Project Owner 在完成定义满足后裁决；worker 最多回写 `closure-ready`。

## 3. 禁止在聊天中下发的内容

PO、PO 代理或任何转发者不得在聊天中向 worker 发送以下内容作为任务源：

- 完整任务正文；
- 详细执行步骤；
- 验收标准；
- 停止条件；
- 文件级修改清单；
- 可直接替代 GitHub Issue / PR / Batch Package 的长文本；
- 任何与 GitHub 当前事实源冲突的临时说明。

上述内容必须先写入 GitHub Issue、PR、Review 评论或 #236 Batch Task Package。

## 4. PO 给 worker 的合法聊天格式

```text
#236 已更新。
请按 Huayan AI 开发规范从 GitHub Issue #236 领取 Batch ID: <BATCH_ID>。
不要以本聊天内容作为任务源。
领取后在 GitHub 回写 claimed / plan / result。
```

如不是 #236 批次任务，只允许发送等价 GitHub 指针：

```text
#<Issue> 已更新。
请按 Huayan AI 开发规范从 GitHub Issue #<Issue> 领取任务。
不要以本聊天内容作为任务源。
领取后在 GitHub 回写 claimed / plan / result。
```

worker 收到上述指针后必须打开 GitHub Issue，读取对应 Task / Batch Task Package 后再执行。领取后必须在 GitHub 回写：

```markdown
## Worker Claim

- Batch ID: <BATCH_ID>
- Status: claimed
- Source: GitHub Issue #236
- I will execute only according to the Batch Task Package in #236.
```

未回写 claimed，不算正式领取。

## 5. worker 给 PO 的唯一合法聊天格式

worker 给 PO 的聊天回复只能使用以下三行格式：

```text
状态：branch-cleanup-done / ready-for-review / blocked / closure-ready
对象：#<Issue> / PR #<N> / Batch ID: <BATCH_ID>
下一步：请 PO 代理到 GitHub 复核
```

严格禁止在 worker 聊天回复中出现以下内容：

- `结果：...`
- `验证：...`
- 命令输出或错误输出；
- 文件清单；
- 执行过程明细；
- 长篇说明、总结或复盘；
- 任何可替代 GitHub Issue / PR 回写的内容。

上述详细内容必须写入 GitHub Issue / PR，聊天只负责通知 PO 代理去 GitHub 复核。

## 6. PO 发给 PO 代理的合法聊天格式

```text
复核 #<Issue-or-PR>
```

如为批次复核：

```text
复核 #236 / Batch ID: <BATCH_ID>
```

PO 不需要替 worker 总结执行内容。PO 代理必须回 GitHub 读取最新事实源后裁决。

## 7. PO 代理工作状态输出格式

当 Project Owner 没有明确要求讨论、复盘、分析原因或比较方案时，PO 代理默认处于工作状态。

工作状态下，PO 代理回复 Project Owner 必须使用以下格式：

```text
状态：<in-progress / ready-for-review / blocked / completed / rework-required / partial / branch-cleanup-required>
对象：#<issue-or-pr> / Batch ID: <BATCH_ID> / <branch-or-scope>
你需要转发给 worker：<一条 GitHub 指针；不需要转发时写 N/A>
下一步：<PO 代理正在执行或等待的下一步>
```

规则：

1. `你需要转发给 worker` 必须作为单独字段出现。
2. 如果需要 PO 转发给 worker，该字段必须给出完整、可复制的 GitHub 指针。
3. 如果不需要 PO 转发，该字段必须写 `N/A`。
4. 该字段只能包含 GitHub 指针，不得包含任务正文、详细步骤、验收标准或停止条件。
5. 工作状态下不得用长篇解释替代上述格式。
6. 只有 Project Owner 明确要求“讨论 / 分析 / 复盘 / 比较方案 / 为什么”时，PO 代理才可进入讨论模式。

## 8. PO 代理复核回复格式

PO 代理在聊天中回复 Project Owner 时必须使用工作状态输出格式；当回复内容属于复核结论时，`下一步` 中应包含复核动作结果，`你需要转发给 worker` 中应给出 GitHub 指针或 `N/A`。

复核所依据的详细证据必须写入 GitHub Issue / PR。

## 9. Batch Task Package 规则

- worker 只领取 `ready-for-worker` 的 Batch。
- worker 不领取 `draft-planned` 的 Batch。
- worker 每次只领取一个 Batch。
- worker 领取后必须在 GitHub 回写 `claimed`。
- worker 自复核、自修后再通知 PO 代理复核。
- worker 最多回写 `closure-ready`。
- `completed` 只能由 PO 代理或 Project Owner 回写。

## 10. PO 代理复核责任

PO 代理不得只根据 worker 聊天汇报裁决。复核前必须检查：

- 当前 Issue / Batch 是否为最新有效裁决；
- PR 是否 merged-main；
- source branch 是否删除或有保留理由；
- PR body 是否真实补齐；
- 验证结果是否写入 GitHub；
- worker self-review 是否与事实一致；
- 是否触发 Owner Gate；
- 是否存在未解决 review thread 或 blocking risk。

## 11. docs Clean-room 恢复条件

因 #431 / #435 / #440 用于修复 PO/worker 协调交互硬门禁，在相关治理任务未完成前，不继续扩大 #387 docs Clean-room 重构范围。

#387 后续恢复条件：

```text
#431 / #435 / #440 PR merged-main + source branch deleted + result written back
```

满足后，PO 代理才能继续安排 #387 / #236 中 docs Clean-room 后续复核或新批次。

## 12. 异常处理

以下情况需按对应规则处理：

| 异常 | 处理 |
|------|------|
| 指针找不到对应 GitHub 任务 | worker 回写 blocked |
| 没有 Batch Result | PO 代理要求 worker 先回写 |
| 聊天内容与 GitHub 冲突 | 以 GitHub 当前有效裁决为准 |
| 转发内容包含任务正文 | worker 应忽略聊天正文，回 GitHub 读取事实源 |

## 13. 与现有规范关系

- 本文整合了原 `po-human-forwarding-protocol.md` 的协作流程。
- 本文是 `batch-pipeline-self-review-protocol.md` 的聊天交互补充。
- 本文不改变 Atomic Task Gate、Owner Gate、PR、Branch Cleanup、完成定义的原有规则语义。
- 如本文与更完整的 AI 开发总规范冲突，以 Project Owner 最新裁决和完整规范为准。
