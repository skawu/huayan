---
name: branch-lifecycle
description: "Manage Huayan branch lifecycle with safety-first boundaries. This Skill may prepare, inspect, and document branch state, but must stop before protected branch changes, non-fast-forward updates, force-push, unresolved conflicts, ambiguous ownership, or any operation that could rewrite or delete active work."
contract_version: "1"
ownership: branch-state-lifecycle
consumes: gate-record|git-policy|repository-state|pr-state
produces: branch-state
handoff_to: coding|git-commit|pr|branch-cleanup|owner-gate
---

# branch-lifecycle

## Purpose

管理 Huayan / OpenHuayan Git 分支生命周期中的安全边界：按 `git_policy` 创建或识别任务分支，读取并输出 `branch-state`，判断 protected / main / release / active-PR / behind / diverged / conflict / remote-only 状态，并在合并后验证源分支是否已删除。本 Skill 不拥有 Commit、PR、Review、Validation、Owner 决定或合并授权。

任何可能影响远端分支历史、活动 PR、受保护/release/main 分支或他人工作成果的操作，都必须先停止并回写 Issue/PR，等待明确授权。

## When to use

- 开始新的 Atomic Task，需按 `git_policy` 创建合规任务分支。
- 需检查任务分支是否落后 main、冲突或非快进风险。
- 需判断分支状态并输出 `branch-state`。
- 合并后需验证源分支是否已由 GitHub 自动删除。

## Inputs

- `gate-record`：Atomic Task Gate 对分支是否需要存在的裁决。
- `git-policy`：Registry 冻结的分支命名与保护规则。
- `repository-state`：本地/远端分支、当前分支、base 分支、PR 状态、mergeability、冲突状态。
- `pr-state`：开放 PR 的 head 分支、base、状态与关联 Issue。

## Outputs

Default output `branch-state`：分支类别（main/release/protected/active-PR/task）、是否落后 main、diverged/conflict/remote-only、阻塞原因与建议、回写摘要。Authorized output：仅在明确授权且无停止条件时执行受限安全分支写操作并回写。

## Contract

本 Skill 是 `branch-state-lifecycle` 的唯一 Owner，只产生 `branch-state`。它按 `git_policy` 创建/识别任务分支，判断 protected/main/release/active-PR/behind/diverged/conflict/remote-only 状态，输出 `branch-state`，并在合并后验证源分支是否已删除；需实际删除已合并源分支时只移交 restricted `branch-cleanup`。本 Skill 不负责：实现、形成 Commit、创建/更新 PR、Code Review、Validation、Owner 决定或合并授权。

## Steps

0. **PRIMARY_MODE 默认（V3 工作区模型）**：除非任务显式要求或从 Issue/PR 上下文必然推导出隔离理由，否则**直接在授权的当前 checkout 上串行执行**，不得仅因开始任务就创建额外 worktree。需要隔离时必须先说清 **WHY**（如"按指令的 per-instruction 构建隔离"），且目标须位于仓库外安全目录（build/、tools/、.codebuddy/、.codegraph/、.agents/ 等仓库内路径一律不是合法隔离目标）；任务完成前须登记外部 worktree 清理。机器门禁见 `tools/ai-governance/check_git_delivery_boundaries.py` 的 `evaluate_workspace_mode`（GDB40x）。
1. **确认范围**：读取 Issue/PR 与 `git_policy`，确认目标分支、base 分支、范围和授权边界。无 GitHub 事实源则只输出检查清单。
2. **读取分支状态**：检查本地/远端分支、base 分支、PR 状态和关联 Issue，识别是否为 main、release、受保护或活动 PR 分支。
3. **判断同步风险**：判断是否落后 main、冲突、rebase/merge、非快进更新。有冲突或非快进风险则停止并回写。
4. **输出 branch-state**：低风险输出安全 `branch-state` 与建议；高风险说明为何停止及所需授权。
5. **执行前确认**：仅在明确授权、无停止条件、目标清晰时执行写操作，且不触碰 main/release/受保护或他人活动 PR 分支。
6. **回写结果**：将检查结果、风险判断、停止条件或执行结果回写 Issue/PR；Chat reply 仅简短摘要。

## Validation

- `git_policy` 与分支命名一致，分支合法。
- 已确认目标分支不是 main、release 或受保护分支。
- 已确认开放 PR 是否使用该分支。
- 已确认非快进、冲突、强制更新、覆盖远端分支风险。
- 已确认 branch-cleanup 与 branch-lifecycle 职责边界。
- 执行写操作时记录授权来源与操作结果。

## GitHub write-back

- 将 `branch-state`、风险判断、停止条件或执行结果回写 Issue/PR。
- Chat reply 仅简短摘要与 GitHub 记录位置。

## Forbidden

- Push directly to `main`.
- Merge directly into `main` outside PR workflow.
- Rewrite protected branches.
- Force-push unless Owner Gate explicitly authorizes the exact branch and reason.
- Continue after merge/rebase conflict without human resolution.
- Delete a branch before confirming all related PRs are closed/merged, or delete/rewrite a branch used by an open PR.
- Treat branch-lifecycle as permission to perform branch-cleanup deletion.
- Hide non-fast-forward, conflict, or divergence risk.
- Create an extra worktree solely because a task started, without an articulated isolation reason (PRIMARY_MODE default is to reuse the current checkout).
- Use repo-internal paths (build/, tools/, .codebuddy/, .codegraph/, .agents/, docs/, apps/, services/, cmake/, dependence/, deploy/, archive/, assets/, tests/) as a separate-worktree isolation target.

## Stop conditions

Stop and write back to Issue / PR when:

- Target branch is `main`, release, stable, protected, or long-lived.
- Target branch ownership is ambiguous.
- The branch is used by an open PR and the operation could affect that PR.
- Rebase or merge has conflicts, or the operation requires force-push.
- Push would be non-fast-forward, or remote branch has commits not present locally.
- Local branch has uncommitted changes that could be overwritten.
- Deleting a branch is requested but PR merge/closure cannot be verified.
- The request would bypass PR review, Owner Gate, or Atomic Task Gate, or exceeds the linked Issue/PR scope.
- A separate worktree is requested with no isolation reason, a repo-internal target, or without registered cleanup at completion (workspace-isolation fail-closed).

## Handoff

- `branch-state` 安全且可继续 → `coding`。
- 任务分支上可形成 Commit → `git-commit`。
- PR 状态已存在或需创建/更新 → `pr`。
- 需实际删除已合并源分支 → restricted `branch-cleanup`。
- 受保护/release/历史重写/权限决策 → `owner-gate`。
