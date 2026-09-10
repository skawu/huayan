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

管理 Huayan / OpenHuayan task branch 的完整生命周期：按 Registry `git_policy` 创建/识别唯一任务分支，输出 `branch-state`，判断 main/protected/active-PR/behind/diverged/conflict/remote-only 状态，并在 merge、abandon、supersede 后给出唯一 closure disposition。本 Skill 不拥有 Commit、PR、Review、Validation、Owner 决定或 merge 授权。

## When to use

- 新 Atomic Task / Work Goal 需要进入 task branch。
- correction / resume 需要确认是否继续原 branch。
- 需要判断 behind、diverged、conflict、非快进风险。
- PR merge、close-unmerged、abandon、supersede 后需要收口 branch。

## Inputs

- `gate-record`：Atomic Task Gate 结果。
- `git-policy`：Registry 冻结的 branch/PR/merge 规则。
- `repository-state`：远端 main、当前/local/remote branch、HEAD、dirty/worktree 状态。
- `pr-state`：OPEN/CLOSED/MERGED PR、head/base、关联 Issue/Work Goal。

## Outputs

`branch-state`：task identity、branch 名、是否匹配 policy、是否 grandfathered、active PR、behind/diverged/conflict、唯一性、closure disposition（`safe-delete|needs-recovery|retain|owner-only`）及证据摘要。实际删除动作仍交 restricted `branch-cleanup`。

## Contract

本 Skill 是 `branch-state-lifecycle` 的唯一 Owner，只产生 `branch-state`。它按 `git_policy` 创建/识别任务分支，判断 protected/main/release/active-PR/behind/diverged/conflict/remote-only 状态并决定 branch lifecycle disposition；需实际删除远端 source branch 时移交 `branch-cleanup`。本 Skill 不负责实现、形成 Commit、创建/更新 PR、Code Review、Validation、Owner 决定或合并授权。

## Steps

1. **读取事实**：从当前 Issue/PR、Registry git_policy、remote actual main、branch/ref/PR 读取真实状态；不可读即 fail-closed。
2. **确认唯一 carrier**：同一 Issue/Work Goal 同时最多一个 active task branch、一个 OPEN delivery PR。correction / resume 必须继续原 branch/PR。
3. **确认命名**：新 branch 必须匹配 `git_policy.branch_pattern`。历史不匹配分支仅在 `existing_branches_grandfathered=true` 且 ref 已存在时允许继续收口，绝不作为新分支模板。
4. **确认同步安全**：检查 main ancestry、behind/diverged/conflict、非快进与共享 branch 风险；冲突、历史重写或 force 需求立即停止。
5. **输出 active 状态**：活动任务输出可继续/阻断原因；默认分支只允许 plan/read，第一笔 tracked write 前必须切到 canonical task branch。
6. **输出 closure disposition**：merged、closed-unmerged、abandoned、superseded 均按 Closure Matrix 分类，不允许无限悬挂。
7. **回写**：把 branch-state、证据、disposition 与 handoff 写回 Issue/PR。

## Closure Matrix

- **merged**：main 已承接且无 OPEN PR 使用 → `safe-delete`；交 `branch-cleanup` 删除 remote+local 并 read-back。
- **closed-unmerged / abandoned / superseded**：
  - 无 unique-unmerged value，或完整 delta 已由 main/后继 PR 承接 → `safe-delete`；
  - 存在 unique-unmerged value → `needs-recovery`，必须绑定 canonical Issue/PR 再评审；
  - 仍被 OPEN PR / active Work Goal 合法占用 → `retain`；
  - 用户分支、release/archive、归属不明、证据冲突 → `owner-only`。
- **禁止 preservation-by-default**：closed-unmerged 不是自动长期保留理由。
- **禁止 task preservation tag**：不得创建 Tag 只是为了保留 abandoned/superseded branch；release/archive tag 必须有独立明确语义。

## Validation

- 新 branch 匹配 Registry `branch_pattern`；历史例外有 grandfathered 证据。
- one-Issue-one-active-branch、one-Issue-one-open-PR 成立。
- current branch 不是 main/release/protected，且与当前 task identity 一致。
- correction/resume 没有创建 replacement carrier。
- behind/diverged/conflict/非快进/force 风险已分类。
- terminal task branch 已得到四态 disposition，未留下无归属 orphan ref。

## GitHub write-back

- 回写 `branch-state`、closure disposition、风险与所需 handoff。
- Chat 仅提供状态摘要和 GitHub 指针。

## Forbidden

- Push directly to `main`；Merge directly into `main` outside PR workflow。
- Force-push 或非快进覆盖已发布 history。
- 因 Draft→Ready、Connector/UI 故障创建 replacement branch/PR。
- correction/resume 绕开原 branch/PR。
- 删除仍被 OPEN PR 使用的 branch。
- 把 closed-unmerged 自动等同于永久 preservation。
- 用 Tag 代替 task branch cleanup。

## Stop conditions

- Target 是 main/release/stable/protected/long-lived。
- branch ownership / Issue / Work Goal / PR 绑定不清。
- 同 Issue 存在第二 active branch 或第二 OPEN PR。
- merge/rebase 冲突、非快进、force/history rewrite 才能继续。
- 删除前无法证明 merged-main、superseded carry-forward 或 unique-delta 状态。
- 请求会绕过 PR Review、Owner Gate、Atomic Task Gate 或超出 Issue 范围。

## Handoff

- `branch-state` 可安全进入实现 → `coding`。
- 任务分支可形成 Commit → `git-commit`。
- PR 需创建/更新/状态变化 → `pr`。
- `safe-delete` 且需实际删除 → restricted `branch-cleanup`。
- `needs-recovery` → `pr` / `owner-gate` 按事实恢复。
- `owner-only`、保护分支或历史重写 → `owner-gate`。
