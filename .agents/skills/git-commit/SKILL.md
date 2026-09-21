---
name: git-commit
description: "Prepare Huayan git commits with safe branch and PR boundaries. This Skill may craft commit messages and inspect staged changes, but must not commit on main, push directly to main, force-push, bypass PR review, or treat commit preparation as permission to publish changes."
contract_version: "1"
ownership: commit-formation
consumes: change-set-handoff|branch-state|validation-evidence|git-policy
produces: commit-record
handoff_to: pr|coding|owner-gate
---

# git-commit

## Purpose

本 Skill 形成当前任务分支上的本地 Commit：核对 staged diff 与 Issue scope、检查敏感信息和未授权文件、输出 `commit-record`。它是 commit-preparation 和 local-branch hygiene Skill，不是写 `main` 或发布变更的许可。Coding Agents must never push directly to `main`。

## When to use

- Before any commit on an authorized Huayan task branch.
- Before pushing a task branch to remote.
- After `git add` and before `git commit`.
- When preparing a PR from one or more commits, or reviewing whether staged changes are safe to commit.

Do not use this Skill on `main` except to inspect status and stop.

## Inputs

- `change-set-handoff`：Coding 交付的变更范围与目标。
- `branch-state`：当前分支是否安全、可提交。
- `validation-evidence`：Issue/PR 要求或已完成的验证证据。
- `git-policy`：Registry 冻结的分支、提交与 PR 规则。

## Outputs

`commit-record`：提交 SHA、message、changed files、关联 Issue，或 blocker 列表、回写摘要。No output from this Skill may claim changes were pushed to `main`.

## Main branch rule

`main` is read-only for Coding Agents. Allowed on `main`: inspect branch/status, read files, report that work must move to a task branch. Forbidden on `main`: commit, amend, push, merge, rebase with write intent, reset, tag release, change protected branch settings. If current branch is `main`, stop before committing and write back the blocker.

## Contract

本 Skill 是 `commit-formation` 的唯一 Owner，只产生 `commit-record`。它核对 staged diff 与 Issue scope，检查敏感信息、本地制品和未授权文件，在安全任务分支上形成本地 Commit，并输出 commit SHA、message、changed files 和关联 Issue 的 `commit-record`。

本 Skill 不拥有：分支创建/同步、push 发布、PR 创建/Ready、Validation PASS、Review、Merge、Issue 关闭或源分支删除。固定全仓 encoding / QML / CMake / Validation 门禁由 validation 和 change-set-handoff 提供，本 Skill 只核对 staged 范围和敏感信息。

## Steps

1. **Confirm branch safety**：结合 `branch-state` 确认当前分支为安全任务分支。若为 `main` 立即停止；若为 release/stable/protected/long-lived 分支，停止并请求 Owner Gate。确认分支已关联 Issue/PR。
2. **Review staged diff**：审查 staged diff 与 changed files，确认无无关文件、生成垃圾、密钥、构建制品、本地配置或越界文件。
3. **Secret and authorization check**：检查 staged diff 中是否含密钥、密码、token、私有 URL、客户数据或生产配置；核对 staged 文件是否属 Issue 允许范围。
4. **Craft commit message**：使用冻结格式 `<type>(<scope>): <summary>` + `Refs #<issue>`。commit message `type` 必须来自 `git_policy.commit_types`；分支 class 必须来自 `git_policy.branch_classes` —— 两者是**不同**的事实，不得用 commit type 推导或授权分支前缀。`Closes #N` 只写 PR，不要求写入每个 Commit。
5. **Commit only on safe branch**：仅当分支为任务分支且检查通过时 commit；不 skip hooks；未经明确授权不 amend 或重写共享历史。
6. **Verify**：确认 commit 保留在任务分支上，输出 `commit-record` 并交 `pr`，不推送到 `main`。

## Validation

- Current branch is not `main`.
- Current branch is not a release/protected/stable/long-lived branch unless Owner Gate authorizes inspection-only work.
- Staged diff matches the linked Issue/PR scope.
- Secret and production-config checks are clean.
- Commit message references the linked Issue and uses `git_policy` type.
- PR path follows the declared edge: `feature -> develop`；`release/hotfix -> main`（不存在 universal main 集成路径）。

## GitHub write-back

- Commit and validation summary must be written back to PR or Issue.
- Chat reply only summarizes the commit preparation result.

## Forbidden

- Commit on `main`, or push directly to `main`.
- Force-push unless Owner Gate explicitly authorizes the exact branch and reason.
- Bypass PR review, auto-merge a PR, or close an Issue based only on local commit preparation.
- Skip hooks or remove validation to make a commit pass.
- Stage secrets, credentials, production config, customer data, or local-only files.
- Create/sync branches, create/Ready a PR, claim Validation PASS, perform Review/Merge, or delete source branches.
- Hide non-fast-forward, divergence, or conflict risk.

## Stop conditions

Stop and write back the blocker when:

- Current branch is `main`, or release/stable/protected/long-lived.
- Branch is not linked to a GitHub Issue/PR.
- Staged changes exceed the Issue/PR scope, or include secrets or local config.
- Commit would require force-push or history rewrite, or validation cannot run with no NOT-RUN rationale.
- The request asks to push directly to `main`.

## Handoff

- 已有 `commit-record` 且 PR 可创建/更新 → `pr`。
- Commit 需先修复或重新形成变更 → `coding`。
- 提交/历史重写/权限决策 → `owner-gate`。
