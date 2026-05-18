# PO 人工转发指针规范

> Status: canonical
> Scope: Project Owner、Project Owner 代理、worker

Project Owner 是人，不是 AI。PO 可以通过聊天或企业微信提醒 worker 或 PO 代理，但只能发送 GitHub 指针，不能把聊天内容变成任务源。

## 1. 基本原则

- GitHub Issue / PR 是唯一事实源。
- PO 转发只发指针，不复制任务正文。
- worker 必须回到 GitHub 读取完整任务。
- PO 代理必须回到 GitHub 读取最新结果后裁决。

## 2. PO 发给 worker

推荐格式：

```text
去 #236 领取 Batch ID: PO-GOV-BATCH-20260518-01
```

worker 必须打开 GitHub Issue #236，读取对应 Batch Task Package 后再执行。

worker 领取后必须在 GitHub 回写：

```markdown
## Worker Claim

- Batch ID: PO-GOV-BATCH-20260518-01
- Status: claimed
- Source: GitHub Issue #236
- I will execute only according to the Batch Task Package in #236.
```

未回写 claimed，不算正式领取。

## 3. worker 完成后通知 PO

worker 必须先在 GitHub 回写 Batch Result，再通知 PO。

推荐格式：

```text
Batch PO-GOV-BATCH-20260518-01 已回写 GitHub。
状态：ready-for-review / partial / blocked
对象：#236 / #305 / #298
```

## 4. PO 发给 PO 代理

推荐格式：

```text
复核 #236 / #305 / #298
```

PO 代理必须打开 GitHub 读取最新 Issue / PR / Batch Result 后进行复核裁决。

PO 不需要替 worker 总结执行内容。

## 5. PO 代理复核

PO 代理收到复核指针后必须：

1. 打开相关 GitHub Issue / PR。
2. 读取最新 Batch Result、PR body、diff 和评论。
3. 给出 accepted / rework-required / partial / blocked。
4. 可合并时自行合并。
5. 合并后如无法删除源分支，创建 branch-cleanup Atomic Task。

## 6. 异常处理

- 指针找不到对应 GitHub 任务：worker 回写 blocked。
- 没有 Batch Result：PO 代理要求 worker 先回写。
- 聊天内容与 GitHub 冲突：以 GitHub 当前有效裁决为准。
