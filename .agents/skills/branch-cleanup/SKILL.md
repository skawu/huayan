---
name: branch-cleanup
description: Delete a merged PR source branch after verifying merged-main status, open PR usage, and GitHub write-back requirements for Huayan atomic branch-cleanup tasks.
---

## Purpose

Provide a minimal, reusable procedure for Huayan branch-cleanup atomic tasks.

## When to use

- The current GitHub Issue is explicitly a branch-cleanup task.
- A PR has already been merged into `main`.
- The remaining work is to verify and delete the remote source branch.

## Inputs

- GitHub Issue number for the cleanup task.
- Source Issue number.
- Source PR number.
- Source branch name.

## Outputs

- Confirmed PR merge state: `mergedAt` timestamp and `mergeCommit` SHA via `gh pr view <pr> --json state,mergedAt,mergeCommit`.
- Source branch not-in-use confirmation: no open PR references the source branch (`gh pr list --state open --head <branch>`).
- Remote branch deletion confirmation: branch `<name>` deleted from `origin` with success exit code.
- Re-verified branch absence: `git ls-remote --heads origin <branch>` returns empty; `gh api repos/<owner>/<repo>/branches/<branch>` returns 404.
- GitHub Issue result comment: posted with evidence commands and output links.
- Branch deletion evidence path: `gh api repos/<owner>/<repo>/branches/<branch>` → HTTP 404.

## QA scenario

- **Scenario**: Source branch appears deleted locally but still exists on remote. Worker verifies via `git ls-remote --heads origin <branch>` and `gh api`, detects the mismatch, re-issues remote deletion, then re-verifies absence before marking completed.

## Steps

1. Read the cleanup Issue and use it as the only task source.
2. Confirm the source PR is `MERGED` into `main`.
3. Confirm the source branch is not used by any open PR.
4. Confirm the remote source branch still exists.
5. Delete the remote source branch.
6. Re-check branch absence with both Git and GitHub API or equivalent GitHub CLI output.
7. Write detailed result back to the cleanup Issue.

## Closure & safe deletion boundary

本 Skill 在合并后清理源分支时，必须遵守以下冻结收口边界（来自 `branch-lifecycle` Closure Gate，不得绕过）：

1. **No disposable worktree semantics（F25/F27 frozen）**：clone / worktree / repo-copy 都不是合法容量或 ordinary cleanup 对象；`clone_created=0`、`worktree_created=0`、`repo_copy_created=0`。禁止把 `git worktree remove` 当作普通任务收口步骤。
2. **Local task branch deletion**：PR 合并且 remote 源分支已删后，删除本地 task branch（`git branch -d`；未合并则 `git branch -D` 需显式授权）。remote PR branch 保留供 review。
3. **Stale tracking ref prune**：`git fetch --prune` 清理本地 stale `origin/*` tracking ref。
4. **Task temp cleanup**：任务产生的临时文件与临时 tag 必须清零（temp=0, task temp tags=0）；不得遗留于工作区或 `.codebuddy/` 非保护区外；也不得为此创建 clone / worktree / repo-copy。
5. **Unknown HOLD**：pre-existing untracked 文件 / user branch / 外部 tag 一律 HOLD，不自动删除或改写。
6. **Tag taxonomy**：
   - release tag（`v*`）：唯一、受保护，禁止移动/删除。
   - archive tag（`archive/branch/<name>/<date>`）：已批准保全，禁止删除/改写。
   - task temp tag（`tmp/<agent>/<task>`）：禁止创建；发现即清除并追责。
   - 未知 tag：HOLD，不自动删除。
7. **merged vs closed-unmerged**：
   - merged 源分支：remote + local 均删。
   - closed-unmerged 分支：必须做 **terminal classification**（`safe-delete` / `retain` / `needs-recovery` / `owner-only`）；不得默认一律 preservation。只有 exact Owner disposition = `safe-delete` 才进入删除候选，其它 disposition 一律 zero deletion。
8. **Exact safe-delete preconditions**（全部 fresh-prove，任一不满足即 zero mutation）：
   - 源分支不是 `main` / `develop`（受保护分支无条件不删，即使 manual dispatch 也不行）；
   - 有 open PR 使用该分支 → 永不删除；
   - 必须是 same repository source（fork 分支不删）；
   - exact ref SHA == expected / closed-PR head SHA（drift 则 `REF_DRIFT_ZERO_DELETE`）；
   - repository setting `delete_branch_on_merge=true`（false 时 `SETTING_DRIFT` + fail closed + zero delete）；
   - ref 已不存在时按 `ALREADY_DELETED_NOOP_PASS` 处理，不报错。
9. **Remote absence readback**：DELETE 成功不算完成；必须再次 exact ref read，只有 ref absent 才算 PASS，否则 `DELETE_READBACK_FAIL`。
8. **completed can't bypass closure**：标记 completed 不得用于跳过上述任一清理步骤。

## Validation

- `gh pr view <pr> --json state,mergedAt,mergeCommit,headRefName,baseRefName`
- `gh pr list --state open --head <branch>`
- `git ls-remote --heads origin <branch>`
- `gh api repos/<owner>/<repo>/branches/<branch>`

## GitHub write-back

- Write `claimed` to the cleanup Issue before execution.
- Write `result` to the cleanup Issue after deletion and verification.
- Chat reply stays in three lines only.

## Forbidden

- Do not modify code or docs.
- Do not create a PR.
- Do not close unrelated Issues.
- Do not delete a branch before checking merged-main and open PR usage.

## Blocked conditions

- Source PR is not merged into `main`.
- Source branch is still used by an open PR.
- Branch deletion fails and the cause cannot be resolved safely.
- The cleanup Issue conflicts with current GitHub facts.
