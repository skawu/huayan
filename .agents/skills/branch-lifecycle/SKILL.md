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
- 需检查任务分支是否落后 develop/main、冲突或非快进风险。
- 需判断分支状态并输出 `branch-state`。
- 合并后需验证源分支是否已由 GitHub 自动删除。

## Inputs

- `gate-record`：Atomic Task Gate 对分支是否需要存在的裁决。
- `git-policy`：Registry 冻结的分支命名与保护规则。
- `repository-state`：本地/远端分支、当前分支、base 分支、PR 状态、mergeability、冲突状态。
- `pr-state`：开放 PR 的 head 分支、base、状态与关联 Issue。

## Outputs

Default output `branch-state`：分支类别（main/develop/release/protected/active-PR/task）、completion level、是否落后对应事实基线、diverged/conflict/remote-only、阻塞原因与建议、回写摘要。Authorized output：仅在明确授权且无停止条件时执行受限安全分支写操作并回写。

## Contract

本 Skill 是 `branch-state-lifecycle` 的唯一 Owner，只产生 `branch-state`。它按 `git_policy` 创建/识别任务分支，判断 protected/main/develop/release/active-PR/behind/diverged/conflict/remote-only 状态，输出 `branch-state`，并在合并后验证源分支是否已删除；需实际删除已合并源分支时只移交 restricted `branch-cleanup`。本 Skill 不负责：实现、形成 Commit、创建/更新 PR、Code Review、Validation、Owner 决定或合并授权。

## Steps

1. **确认范围**：读取 Issue/PR 与 `git_policy`，确认目标分支、base 分支、completion level、范围和授权边界。无 GitHub 事实源则只输出检查清单。
2. **读取分支状态**：检查本地/远端分支、base 分支、PR 状态和关联 Issue，识别是否为 main、develop、release、受保护或活动 PR 分支。
3. **判断同步风险**：普通开发相对 current `develop` 判断；release/hotfix 相对 current `main` 判断。识别冲突、rebase/merge、非快进更新。有冲突或非快进风险则停止并回写。
4. **输出 branch-state**：低风险输出安全 `branch-state`、truth level 与建议；高风险说明为何停止及所需授权。
5. **执行前确认**：仅在明确授权、无停止条件、目标清晰时执行写操作，且不绕过 protected/long-lived branch 的 PR/Owner Gate。
6. **回写结果**：将检查结果、风险判断、停止条件或执行结果回写 Issue/PR；Chat reply 仅简短摘要。

## Validation

- `git_policy` 与分支命名一致，分支合法。
- 已确认目标 truth level：development 或 release。
- 已确认 feature 基于 develop、release/hotfix 使用合法 main 路径。
- 已确认开放 PR 是否使用该分支。
- 已确认非快进、冲突、强制更新、覆盖远端分支风险。
- 已确认 branch-cleanup 与 branch-lifecycle 职责边界。
- 执行写操作时记录授权来源与操作结果。

## GitHub write-back

- 将 `branch-state`、truth/completion level、风险判断、停止条件或执行结果回写 Issue/PR。
- Chat reply 仅简短摘要与 GitHub 记录位置。

## Forbidden

- Push directly to `main` or `develop` as ordinary development.
- Merge directly into `main` outside release/hotfix PR workflow.
- Merge ordinary feature PR directly into `main`.
- Rewrite protected branches.
- Force-push unless Owner Gate explicitly authorizes the exact branch and reason.
- Continue after merge/rebase conflict without human resolution.
- Delete a branch before confirming all related PRs are closed/merged, or delete/rewrite a branch used by an open PR.
- Treat branch-lifecycle as permission to perform branch-cleanup deletion.
- Hide non-fast-forward, conflict, or divergence risk.

## Stop conditions

Stop and write back to Issue / PR when:

- Target branch/base/PR edge violates the declared Git Flow truth level.
- Target branch ownership is ambiguous.
- The branch is used by an open PR and the operation could affect that PR.
- Rebase or merge has conflicts, or the operation requires force-push.
- Push would be non-fast-forward, or remote branch has commits not present locally.
- Local branch has uncommitted changes that could be overwritten.
- Deleting a branch is requested but PR merge/closure cannot be verified.
- The request would bypass PR review, Owner Gate, or Atomic Task Gate, or exceeds the linked Issue/PR scope.

## Handoff

- `branch-state` 安全且可继续 → `coding`。
- 任务分支上可形成 Commit → `git-commit`。
- PR 状态已存在或需创建/更新 → `pr`。
- 需实际删除已合并源分支 → restricted `branch-cleanup`。
- 受保护/release/历史重写/权限决策 → `owner-gate`。

## Git Flow two-level truth / Completion Gate

`branch-state` 必须显式携带 `development` 或 `release` truth level，禁止用一个 `completed` 字样混淆开发完成与发布完成。

### Development Truth

1. Git Flow 激活后，普通开发开始/恢复/Review/Acceptance/Merge 前 fresh-read current `develop`，并把 develop SHA 作为 development branch-state / delivery baseline。
2. `feature/*` 必须从 fresh `develop` 创建并 PR 到 `develop`；未合入 develop 的 feature/PR head 只是候选。
3. Review/Acceptance PASS + merged PR + merge result 为 current develop ancestor，才能形成 `DEVELOPMENT_ACCEPTED` / `DEVELOPMENT_COMPLETE`。
4. Development completion 可以终结 ordinary feature/Atomic Task，但不能把所属版本/发布里程碑标记 `RELEASED`。

### Release Truth

5. `main` 是稳定发布基线。`release/*` 从 develop milestone/version candidate 创建并 PR 到 main；`hotfix/*` 从 fresh main 创建并 PR 到 main。
6. release/hotfix merged 且 merge result 为 current main ancestor，只形成 `RELEASE_ACCEPTED`。
7. 若该 Release/Milestone 声明 required Tag，只有 exact main commit 上的 immutable annotated Tag 已创建并 readback 后才形成 `RELEASED`。
8. release/hotfix 完成后必须 `main -> develop` 同步；同步结果必须可回读，保证 Development Truth 包含 Release Truth。

### ADS control plane

9. 未合入 develop 的 ADS feature/PR head永远不是 Authority。F28 Git Flow activation 前继续使用现行 accepted `origin/main` control plane；activation 后 development projection 必须由**一个 maintained stage-aware selector**明确选择，不能从 repository default branch、workspace、Agent/model 猜测。
10. ADS V4.0 Freeze / release truth 必须最终来自 main + `ads-v4.0` annotated Tag。

### Canonical edges & merge method（F28 #2812）

New work 只允许 **`feature/*`、`release/*`、`hotfix/*`** 三类（机器事实源：`git_policy.branch_classes`）。分支 class 与 commit message type（`git_policy.commit_types`）是两个**不同**事实，不得互相推导。

| class | base | target | merge method |
|---|---|---|---|
| `feature/*` | fresh `develop` | `develop` | `git_policy.canonical_merge_method`（merge / no-ff 等价） |
| `release/*` | 已验收 `develop` candidate | `main` | merge / no-ff 等价 |
| `hotfix/*` | fresh `main` | `main` | merge / no-ff 等价 |
| controlled sync | `main` | `develop` | merge / no-ff 等价（`main -> develop` 收口边） |

- post-F28 **不得再把 squash 视作 canonical merge method**；canonical/forbidden merge method 一律以 `git_policy` 为准。
- grandfathered 旧 carrier（`governance/*`、`fix/*`、`docs/*`、`test/*`、`build/*`、`chore/*`、`refactor/*`、`design/*` 及其它 legacy）**只允许显式列名** grandfather，绝不因前缀自动获得新工作授权。

## Closure & Cleanup Gate

本 Skill 输出的 `branch-state` 必须包含 Closure 维度，供执行环境与 `branch-cleanup` 在任务收口时校验。以下为冻结契约（不得绕过，即使任务标记 completed）：

### Entry Gate（清洁隔离）
- 执行多 Child / 多 PR 任务前，先 `git fetch --prune`，从对应 truth baseline（development=`develop`；release=`main`）读取并机械校验 base/head SHA。
- 治理/批量清理类任务必须遵循当前 Human-authorized workspace boundary，不得自行创建 clone/worktree/repo-copy，也不得 dirty/覆盖其它 active work。
- 未知 pre-existing untracked 文件 / local tag / user branch 一律标记 HOLD，禁止自动删除或改写。

### Child-transition isolation
- 每个 Ordered Child 使用其唯一 canonical carrier；Child 间仅通过已回写的 PR / Issue 事实传递，不得在本地偷偷复用未提交改动。
- 每次 Child 完成 / canonical result 发布前，任务产生的临时文件必须清零。

### Exit Closure（收口）
- 任务 carrier 的 ref/branch 清理由 Owner + `branch-cleanup` 按 PR terminal facts 处理；不得为清理自行创建 worktree/clone。
- `git fetch --prune` 清理 stale tracking ref；工作区 temp 计数 = 0。
- 未知 user data 保持 HOLD；task 创建的 temp tag 计数 = 0。
- `completed` 状态不得用于绕过上述任一 closure 检查。

### Branch & tag taxonomy
- merged 源分支：PR 合并后由 `branch-cleanup` 删除 remote + local。
- closed-unmerged 分支：必须做 **terminal classification** —— `safe-delete` / `retain` / `needs-recovery` / `owner-only`；**不得默认一律 preservation**。只有 exact Owner disposition = `safe-delete` 才进入删除候选。
- 被任何 open PR 使用的分支：**永不删除**；PR closed 之后仍必须 fresh-read 是否另有 open PR 使用同一分支。
- release tag（`v*` / `ads-v*`）：唯一、受保护、annotated，不得移动或删除。
- milestone tag（`milestone/*`）：仅预声明 milestone 在 release truth 达成后创建，不得移动或删除。
- task temp tag（如 `tmp/<agent>/<task>`）：禁止创建；若发现必须清除并追责。
- 未知/外部 tag：HOLD，不自动删除。

### PR lifecycle
- PR 不自动合并；由授权角色裁决。
- feature PR 的正常目标是 develop；release/hotfix PR 的正常目标是 main。
- 合并后源分支清理（见 `branch-cleanup`）；无法安全删除时建 branch-cleanup Atomic Task。
- 分支删除前必须确认所有关联 PR 已 closed/merged，且分支未被任何 open PR 使用。
- 删除候选还必须 fresh-prove：源分支不是 `main`/`develop`、same repository（非 fork）、exact ref SHA == closed PR head SHA、repository setting `delete_branch_on_merge=true`；删除后必须 exact **absence readback**。
- 自动 cleanup 只允许 `feature/*`、`release/*`、`hotfix/*`；legacy/grandfathered 前缀一律交 Owner 分类（`OWNER_CLASSIFICATION_REQUIRED`）。