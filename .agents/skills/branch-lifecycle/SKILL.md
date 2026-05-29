---
name: branch-lifecycle
description: Manage Huayan git branches: create from main, sync with upstream, rebase safely, and clean up after merge completion.
---

## Purpose

管理 Huayan 项目 Git 分支的完整生命周期：从 `main` 创建独立功能分支，同步上游变更，安全 rebase，合并后清理源分支。确保分支命名、生命周期和清理符合项目规范。

## When to use

- 开始新 Atomic Task 时需要创建独立分支。
- 源分支需要同步 `main` 最新变更。
- PR 合并后需要删除源分支。
- Issue 标签为 `branch-cleanup`。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | `gh issue view` | 任务编号（用于分支命名） |
| 目标 base | `main` | 基准分支 |
| PR 编号 | Issue 或 `gh pr list` | 用于清理验证 |

## Outputs

| 产出 | 路径/形式 | 说明 |
|---|---|---|
| 新分支 | `git branch` | 命名符合规范的功能分支 |
| 已同步分支 | `git log` | rebase 后的干净历史 |
| 已删除分支 | `git ls-remote` 确认 | 合并后源分支已删除 |

## Steps

1. **创建分支**：从 `main` checkout 新分支，命名格式 `issue-NNN-brief-description`。
2. **同步上游**：`git fetch origin main && git rebase origin/main`，解决冲突（如有）。
3. **推送分支**：`git push -u origin <branch>`，确认远程分支存在。
4. **合并后清理**：确认 PR 已 merged-main，`git push origin --delete <branch>` 删除远程源分支。
5. **验证清理**：`git ls-remote --heads origin <branch>` 确认分支不存在。
6. **QA 验证**：本地 `git branch -a` 和远程 `git ls-remote --heads` 均不包含已清理分支。

## Validation

- `git branch -a` 确认本地分支状态
- `git ls-remote --heads origin <branch>` 确认远程分支状态
- `gh pr view <pr> --json state,mergedAt,mergeCommit` 确认 merged-main
- `gh pr list --state open --head <branch>` 确认无开放 PR 使用该分支

## GitHub write-back

- 分支操作结果回写到对应 Issue comment。
- 清理完成后，若为 branch-cleanup Issue，写入 `result`。
- Chat reply 仅输出操作摘要（≤ 3 行）。

## Forbidden

- 不可在 PR 合并确认前删除分支。
- 不可使用 force-push 覆盖远程分支。
- 不可跳过 rebase 直接合并有冲突的分支。
- 不可将功能分支直接合并到 `main`（须通过 PR）。

## Blocked conditions

- PR 未合并到 `main`。
- 源分支仍被其他开放 PR 使用。
- 分支删除操作失败且原因无法安全解决。
- 存在未解决的 merge/rebase 冲突。
