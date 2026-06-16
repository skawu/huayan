---
name: branch-lifecycle
description: "Manage Huayan branch lifecycle with safety-first boundaries. This Skill may prepare, inspect, and document branch operations, but must stop before protected branch changes, non-fast-forward updates, force-push requirements, unresolved conflicts, ambiguous ownership, or any operation that could rewrite or delete active work."
---

# branch-lifecycle

## Purpose

管理 Huayan / OpenHuayan Git 分支生命周期中的安全边界：创建任务分支、检查与 main 的差异、识别同步风险、记录分支状态、在安全条件满足时提出操作建议。

本 Skill 不是自动化强制推送、自动 rebase、自动删除分支或绕过 PR 流程的工具。

任何可能影响远端分支历史、活动 PR、受保护分支、release 分支、main 分支或他人工作成果的操作，都必须先停止并回写 GitHub Issue / PR，等待明确授权。

## When to use

- 开始新的 Atomic Task，需要建议或创建合规任务分支。
- 任务分支需要检查是否落后于 main。
- PR 分支存在冲突、非快进、rebase 风险或同步风险。
- 需要判断一个分支是否可清理，但尚未进入 branch-cleanup 的删除动作。
- 需要把分支状态、阻塞原因、下一步建议回写到 Issue / PR。

## Inputs

- GitHub Issue 或 PR 编号。
- 目标 base 分支，通常为 `main`。
- 当前分支名和远端分支名。
- PR 状态、mergeability、冲突状态、关联 Issue。
- 分支保护规则或 release 分支策略（如可获取）。
- Owner Gate 或明确授权记录。

## Outputs

Default outputs:

- 分支状态检查结果。
- 是否落后 main 的判断。
- 冲突、非快进、强制更新、受保护分支、活动 PR 等风险清单。
- 建议的下一步操作。
- GitHub Issue / PR 回写摘要。

Authorized outputs:

- 仅在明确授权且无停止条件时，执行受限范围内的安全分支操作。
- 所有执行结果必须回写 GitHub Issue / PR。

## Branch classes

| 分支类型 | 默认策略 |
|---|---|
| `main` | 受保护，禁止直接修改、直接推送、直接合并。 |
| release / tag / stable 分支 | 高风险，必须 Owner Gate。 |
| 活动 PR head 分支 | 变更前必须确认 PR 状态和授权。 |
| 个人或任务分支 | 可检查、可建议；写操作仍需任务授权。 |
| 已合并源分支 | 删除动作属于 branch-cleanup 边界，必须确认无活动 PR。 |

## Steps

1. **确认范围**
   - 读取 Issue / PR，确认目标分支、base 分支、任务范围和授权边界。
   - 若没有 GitHub Issue / PR 事实源，仅输出检查清单，不执行分支写操作。

2. **读取分支状态**
   - 检查本地分支、远端分支、base 分支、PR 状态和关联 Issue。
   - 识别该分支是否是 main、release、受保护分支或活动 PR 分支。

3. **判断同步风险**
   - 判断是否落后 main、是否存在冲突、是否需要 rebase / merge、是否会产生非快进更新。
   - 如存在冲突或非快进风险，停止并回写。

4. **提出安全建议**
   - 对低风险场景提出下一步建议。
   - 对高风险场景说明为什么停止，以及需要什么授权或人工操作。

5. **执行前确认**
   - 只有在明确授权、无停止条件、操作目标清晰时，才允许执行分支写操作。
   - 执行前必须确认不会修改 main、release、受保护分支或他人活动 PR 分支。

6. **回写结果**
   - 将分支检查结果、风险判断、停止条件或执行结果回写 GitHub Issue / PR。
   - Chat reply 只输出简短摘要和 GitHub 记录位置。

## Validation

- GitHub Issue / PR 中存在分支状态或操作结果记录。
- 已确认目标分支不是 main、release 或受保护分支。
- 已确认是否存在开放 PR 使用该分支。
- 已确认是否存在非快进、冲突、强制更新、覆盖远端分支风险。
- 已确认 branch-cleanup 与 branch-lifecycle 的职责边界。
- 如执行了写操作，必须记录授权来源和操作结果。

## Forbidden

Do not:

- Push directly to `main`.
- Merge directly into `main` outside PR workflow.
- Rewrite protected branches.
- Force-push unless Owner Gate explicitly authorizes the exact branch and reason.
- Continue after merge / rebase conflict without human resolution.
- Delete a branch before confirming all related PRs are closed or merged.
- Delete or rewrite a branch used by an open PR.
- Treat branch-lifecycle as permission to perform branch-cleanup deletion.
- Hide non-fast-forward, conflict, or divergence risk.
- Use process notes as long-lived docs content.

## Stop conditions

Stop and write back to Issue / PR when:

- Target branch is `main`.
- Target branch appears to be a release, stable, protected, or long-lived branch.
- Target branch ownership is ambiguous.
- The branch is used by an open PR and the requested operation could affect that PR.
- Rebase or merge has conflicts.
- The operation requires force-push.
- Push would be non-fast-forward.
- Remote branch has commits not present locally.
- Local branch has uncommitted changes that could be overwritten.
- Deleting a branch is requested but PR merge/closure cannot be verified.
- The request would bypass PR review, Owner Gate, or Atomic Task Gate.
- The operation scope is broader than the linked Issue / PR.

## Boundary with branch-cleanup

`branch-lifecycle` may inspect, classify, and recommend branch cleanup.

Actual deletion of merged source branches belongs to `branch-cleanup` and requires:

- PR is merged or closed with no future use.
- No open PR uses the branch.
- Branch is not main, release, protected, stable, or long-lived.
- Deletion target is explicitly identified.
- Result is written back to GitHub Issue / PR.

## Evidence examples

Safe advisory output:

```markdown
Branch lifecycle check for <branch>:

- Base: main
- Open PR: #123
- Behind main: yes
- Conflict risk: unknown; local validation required
- Recommended action: do not rebase automatically; ask worker to sync locally and report conflicts
- No branch write operation performed.
```

Stop-condition output:

```markdown
Branch lifecycle stopped for <branch>:

- Reason: non-fast-forward push would be required
- Risk: remote branch may contain work not present locally
- Required action: Owner / branch owner must decide whether to rebase, merge main, or create a replacement branch
- No branch write operation performed.
```

## 3O alignment

- `atomic-task-gate` determines whether a branch should exist for the task.
- `branch-cleanup` handles deletion of verified merged source branches.
- OpenCode may work on an authorized task branch but must not bypass PR flow.
- Oh-My-OpenAgent may assist branch status review but must not force-push or delete branches without explicit authorization.
- Owner Gate is required for protected branches, force-push, release branches, or any operation that could rewrite shared history.
