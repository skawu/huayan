# PO 人工转发指针规范

> Status: canonical
> Scope: Project Owner、Project Owner 代理、worker
> 关联：#431

Project Owner 是人，不是 AI。PO 可以通过聊天或企业微信提醒 worker 或 PO 代理，但只能发送 GitHub 指针，不能把聊天内容变成任务源。

本规范的硬门禁模板见：`docs/05-ai-project-os/po-worker-coordination-hard-gate.md`。

## 1. 基本原则

- GitHub Issue / PR / Batch Task Package 是唯一事实源。
- PO 转发只发 GitHub 指针，不复制任务正文。
- worker 必须回到 GitHub 读取完整任务。
- PO 代理必须回到 GitHub 读取最新结果后裁决。
- worker 和 PO 代理的聊天回复必须让 PO 能直接判断下一步该转发给谁。
- 聊天中不得下发完整任务正文、详细步骤、验收标准、停止条件或文件级修改清单。

## 2. PO 发给 worker

唯一推荐格式：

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

worker 必须打开 GitHub Issue，读取对应 Task / Batch Task Package 后再执行。

worker 领取后必须在 GitHub 回写：

```markdown
## Worker Claim

- Batch ID: <BATCH_ID>
- Status: claimed
- Source: GitHub Issue #236
- I will execute only according to the Batch Task Package in #236.
```

未回写 claimed，不算正式领取。

## 3. worker 完成后通知 PO

worker 必须先在 GitHub 回写 Batch Result / Issue Result / PR Result，再通知 PO。

唯一推荐聊天格式：

```text
状态：ready-for-review / blocked / closure-ready
对象：#236 / Batch ID: <BATCH_ID> / PR #<N>
下一步：请 PO 代理到 GitHub 复核
```

worker 不得把详细执行结果、长日志、验证明细或裁决请求只发在聊天中。详细结果必须先进入 GitHub。

## 4. PO 发给 PO 代理

推荐格式：

```text
复核 #<Issue-or-PR>
```

批次复核格式：

```text
复核 #236 / Batch ID: <BATCH_ID>
```

PO 代理必须打开 GitHub 读取最新 Issue / PR / Batch Result 后进行复核裁决。

PO 不需要替 worker 总结执行内容。

## 5. PO 代理复核回复

PO 代理收到复核指针后必须：

1. 打开相关 GitHub Issue / PR。
2. 读取最新 Batch Result、PR body、diff 和评论。
3. 给出 accepted / completed / rework-required / partial / blocked。
4. 可合并时按项目权限和门禁自行合并。
5. 合并后如无法删除源分支，创建 branch-cleanup Atomic Task。

PO 代理在聊天中的复核回复必须包含：

```text
状态：accepted / completed / rework-required / partial / blocked
对象：#<issue-or-pr> / Batch ID: <BATCH_ID>
复核结果：<简要事实>
下一步：<PO 应该转发给 worker 或无需动作>
可转发给 worker：<一条 GitHub 指针；若无需转发则写 N/A>
```

`可转发给 worker` 只能是 GitHub 指针，不能包含完整任务正文、详细步骤、验收标准或停止条件。

示例：

```text
状态：rework-required
对象：#236 / Batch ID: PO-DOC-CLEANROOM-BATCH-20260520-03
复核结果：Batch Result 缺少 PR merge 状态和 source branch 查询证据。
下一步：请 worker 回 GitHub 补齐 Batch Result 后重新提审。
可转发给 worker：#236 已更新，请按 Huayan AI 开发规范从 GitHub Issue #236 继续 Batch ID: PO-DOC-CLEANROOM-BATCH-20260520-03；不要以本聊天内容作为任务源。
```

如果没有 Batch Result，PO 代理不得直接复核，必须回复：

```text
状态：blocked
对象：#236 / Batch ID: <BATCH_ID>
复核结果：GitHub 中缺少 worker Batch Result。
下一步：等待 worker 在 GitHub 回写 Batch Result。
可转发给 worker：#236 已更新，请按 Huayan AI 开发规范从 GitHub Issue #236 回写 Batch Result；不要以本聊天内容作为任务源。
```

## 6. 异常处理

- 指针找不到对应 GitHub 任务：worker 回写 blocked。
- 没有 Batch Result：PO 代理要求 worker 先回写。
- 聊天内容与 GitHub 冲突：以 GitHub 当前有效裁决为准。
- 转发内容包含任务正文：worker 应忽略聊天正文，回 GitHub 读取事实源。
