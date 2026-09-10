---
name: branch-cleanup
description: Delete task branches only after a mechanically proven lifecycle disposition, with read-back evidence and no active-work loss.
---

## Purpose

执行 Huayan task branch 的受限清理。该 Skill 不再把 closed-unmerged 自动视为永久 preservation；它只消费 `branch-lifecycle` 已给出的 `safe-delete` disposition，或在 cleanup Issue 中重新机械证明同等事实后执行删除。

## When to use

- merged PR 的 source branch 尚未删除；
- closed-unmerged / abandoned / superseded branch 已被判定 `safe-delete`；
- repository-wide Git lifecycle cleanup 需要执行一批已证明安全的删除。

## Inputs

- Source Issue / Work Goal / PR。
- Source branch name。
- `branch-state` / closure disposition。
- main ancestry、OPEN PR usage、unique-unmerged value / carry-forward 证据。

## Outputs

- 删除前事实快照：PR 状态、main/head SHA、OPEN PR 使用、disposition。
- remote + local branch 删除结果。
- 删除后 read-back：remote ref absence、stale tracking prune、worktree/temp closure。
- GitHub Issue result comment。

## QA scenario

- Source branch 本地已消失但 remote 仍存在：必须以 GitHub/Git remote read-back 为准重新删除；只有 remote ref 确认不存在才能完成。

## Steps

1. 读取 cleanup Issue 与 `branch-state`，确认 exact branch identity。
2. 重新读取 OPEN PR：任何 OPEN PR 使用该 branch → BLOCK。
3. 重新验证 disposition：
   - merged branch：PR 已 MERGED 且 main 已承接；
   - closed-unmerged / abandoned / superseded：必须已有 `safe-delete`，并证明无 unique-unmerged value 或完整 delta 已由 main/后继 carrier 承接。
4. 若结果为 `needs-recovery|retain|owner-only`，停止，不删除。
5. 删除 remote task branch，再删除 local task branch/worktree；不得碰 main/release/archive/user refs。
6. `git fetch --prune`，确认 remote ref absence、local task branch/worktree/temp 均已收口。
7. 回写删除证据与最终 disposition。

## Closure & safe deletion boundary

- **merged**：默认 `safe-delete`，普通 closure 不需要 Human Owner 二次确认。
- **closed-unmerged / abandoned / superseded**：只有 `safe-delete` 才能自动删除；不得用“closed-unmerged”本身作为保留或删除依据。
- **needs-recovery**：有 unique-unmerged value，先恢复到 canonical Issue/PR，禁止删除。
- **retain**：仍由 active Work Goal / OPEN PR 合法占用，禁止删除。
- **owner-only**：用户分支、release/archive、未知归属或冲突事实，禁止自动删除。
- **Tag taxonomy**：`v*` release tag 与明确 archive tag 不得移动/删除；禁止新建 task-preservation tag；未知 tag HOLD。
- `completed`、`closed`、`not_planned` 等 Issue 状态不能绕过上述事实证明。

## Validation

- Source branch 没有 OPEN PR usage。
- disposition 精确为 `safe-delete`。
- merged 路径有 merge/main read-back；closed-unmerged 路径有 unique-delta / carry-forward 证明。
- 删除后 `git ls-remote --heads origin <branch>` 为空，GitHub branch API 返回不存在。
- local branch/worktree、stale tracking ref、task temp 均已收口。

## GitHub write-back

- 删除前写 claimed/target/disposition；删除后写 result + read-back。
- Chat 只返回状态和 GitHub 记录位置。

## Forbidden

- 修改产品代码/文档或创建 delivery PR。
- 删除 main/release/stable/protected/archive/user/unknown branch。
- 删除仍被 OPEN PR 使用的 branch。
- 把 closed-unmerged 自动当作永久 preservation。
- 为 abandoned/superseded task branch 创建 preservation Tag。
- 在无法证明 unique-unmerged value 状态时猜测删除。

## Blocked conditions

- OPEN PR 仍使用 source branch。
- disposition 不是 `safe-delete`。
- main ancestry / carry-forward / unique-delta 事实不可读或互相冲突。
- branch ownership 不明确，或删除会触及用户/外部/release/archive ref。
- 删除失败且无法安全恢复或 read-back。
