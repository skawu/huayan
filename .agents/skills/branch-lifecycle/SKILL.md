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

## DEFAULT EXECUTION MODE

默认以 **PRIMARY_MODE** 执行：当前 Huayan checkout 是默认执行面，且 **active checkout root 必须等于 canonical `repo_root`**（不得用 `<repo>/.git`、`<repo>/build` 等子目录冒充 checkout root）。machine fact 必须显式表达 primary 是否可安全执行：`primary_clean=True` 且 `primary_unknown_user_state=False`；unknown/uncommitted 用户状态或事实缺失时 PRIMARY_MODE 不得 PASS。无 extra worktree request 且 primary safe → PASS。

**EXTERNAL_WORKTREE_MODE（条件）**：仅当 Issue 显式给出 issue-scoped 隔离理由（`isolation_reason`）时才允许申请额外 worktree。target canonical path 必须 **不等于 `repo_root` 且不是 `repo_root` 的任何 descendant**；任何 `<repo>/**` target（含未知目录，不使用目录白名单）一律 FAIL。target 必须是 external/safe target；cleanup registration 按 #2266 保持。Windows 必须保留并规范化 drive/UNC/case；`..`/symlink 须 realpath 后再做包含关系判断。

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
- PRIMARY_MODE isolation violation: a worktree is requested without an explicit issue-scoped isolation reason, or the target equals `repo_root` / is any `repo_root` descendant (`<repo>/**` always FAILS), or primary safety facts are missing/dirty (GDB400..GDB407).
- The active checkout root is presented as a repo descendant (e.g. `<repo>/.git`, `<repo>/build`) instead of the canonical `repo_root`.

## Handoff

- `branch-state` 安全且可继续 → `coding`。
- 任务分支上可形成 Commit → `git-commit`。
- PR 状态已存在或需创建/更新 → `pr`。
- 需实际删除已合并源分支 → restricted `branch-cleanup`。
- 受保护/release/历史重写/权限决策 → `owner-gate`。

## Closure & Cleanup Gate

本 Skill 输出的 `branch-state` 必须包含 Closure 维度，供执行环境与 `branch-cleanup` 在任务收口时校验。以下为冻结契约（不得绕过，即使任务标记 completed）：

### Entry Gate（清洁隔离）
- 执行多 Child / 多 PR 任务前，先 `git fetch --prune`，从 remote actual `main` 读取并机械校验 base/head SHA。
- 治理/批量清理类任务必须在**新 isolated disposable worktree**（从 remote actual `main` 建独立 task branch）执行，不得 dirty primary 工作区或误改治理文件于 primary。
- 未知 pre-existing untracked 文件 / local tag / user branch 一律标记 HOLD，禁止自动删除或改写。

### Child-transition isolation
- 每个 Ordered Child 在独立 worktree 或独立分支完成；Child 间仅通过已回写的 PR / Issue 事实传递，不得在本地偷偷复用未提交改动。
- 每次 Child 完成 / canonical result 发布前，临时文件与临时 worktree 必须清零。

### Exit Closure（收口）
- disposable worktree 必须移除；local task branch 删除（remote PR branch 保留供 review）。
- `git fetch --prune` 清理 stale tracking ref；工作区 temp 计数 = 0。
- 未知 user data 保持 HOLD；task 创建的 temp tag 计数 = 0。
- `completed` 状态不得用于绕过上述任一 closure 检查。

### Branch & tag taxonomy
- merged 源分支：PR 合并后由 `branch-cleanup` 删除 remote + local。
- closed-unmerged 分支：保留（preservation），不删，等 Owner 归档或显式裁决。
- release tag（`v*`）：唯一、受保护，不得移动或删除。
- archive tag（`archive/branch/<name>/<date>`）：已批准保全，不得删除或改写。
- task temp tag（如 `tmp/<agent>/<task>`）：禁止创建；若发现必须清除并追责。
- 未知/外部 tag：HOLD，不自动删除。

### PR lifecycle
- PR 不自动合并；由授权角色裁决。
- 合并后源分支清理（见 `branch-cleanup`）；无法安全删除时建 branch-cleanup Atomic Task。
- 分支删除前必须确认所有关联 PR 已 closed/merged，且分支未被任何 open PR 使用。
