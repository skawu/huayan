---
name: opencode-execution
description: "Execute a scoped Huayan Issue through OpenCode or an equivalent local coding runtime, only on an authorized task branch and only through PR delivery. Direct push to main, direct main edits, auto-merge, issue auto-close, external automation chains, and scope expansion are forbidden."
---

# opencode-execution

## Purpose

约束 OpenCode 或等效本地 Coding Agent 的执行行为，使其只在已授权 Issue 范围内修改文件，并通过任务分支、验证证据和 PR 交付。

OpenCode / Coding Agent 不允许直接 push 到 `main`。

## When to use

- Issue 已通过 Atomic Task Gate。
- 已回写执行计划。
- Owner Gate 状态为 not-required 或已裁决通过。
- 已有授权任务分支。
- 需要由 OpenCode 或等效本地 coding runtime 执行有限范围文件修改。

Do not use this Skill on `main` except to inspect and stop.

## Inputs

- GitHub Issue。
- GitHub PR 或执行计划。
- 当前任务分支名。
- 允许变更的文件范围。
- 验证命令。
- Owner Gate 状态。

## Execution boundary

Allowed:

- Read files needed for the approved Issue.
- Modify files inside the approved scope on an authorized task branch.
- Run validation commands.
- Prepare commits on the task branch.
- Create or update a PR.
- Write validation and blocker summaries back to Issue / PR.

Forbidden:

- Edit files on `main`.
- Commit on `main`.
- Push directly to `main`.
- Force-push without explicit Owner Gate.
- Auto-merge PR.
- Auto-close Issue.
- Expand Issue scope.
- Enable external automation chains, MCP, hooks, webhook, or external Skill Pack without explicit governance approval.

## Steps

1. **Confirm gate state**
   - Confirm Issue passed Atomic Task Gate.
   - Confirm Owner Gate is not-required or approved.
   - Confirm task scope and allowed files.

2. **Confirm branch safety**
   - Confirm current branch is not `main`.
   - Confirm current branch is not release, stable, protected, or long-lived.
   - Confirm branch is linked to the Issue / PR.
   - If branch safety is unclear, stop and write back blocker.

3. **Execute scoped change**
   - Read and modify only files in the approved scope.
   - Make the smallest sufficient change.
   - Do not introduce unrelated refactors.

4. **Validate**
   - Run `git diff --check`.
   - Run `python tools/ai-governance/check_text_encoding.py` when available.
   - Run task-required build, CTest, smoke, or UI validation.
   - Record NOT-RUN with reason when validation cannot run.

5. **Prepare PR delivery**
   - Create or update PR from task branch to `main`.
   - PR body must include scope, validation, risks, NOT-RUN reasons, and linked Issue.
   - Do not merge the PR unless explicitly authorized and permitted by governance.

6. **Write back**
   - Write PR link and validation summary to the Issue.
   - Chat reply only summarizes the result.

## Outputs

- Branch commit or proposed diff on authorized task branch.
- PR body.
- Validation evidence table.
- Blocked record or ready-for-review record.
- Issue / PR write-back summary.

## Validation

- Current branch is not `main`.
- Current branch is an authorized task branch.
- Changed files match the Issue / PR scope.
- `git diff --check` passes.
- Encoding check passes or NOT-RUN is recorded.
- Required build / CTest / smoke validation passes or NOT-RUN is recorded.
- PR exists for delivery into `main`.
- No direct push to `main` occurred.

## Forbidden

- 不直接推 main。
- 不在 main 上编辑、提交、merge、reset、rebase 或 tag。
- 不扩大 Issue 范围。
- 不启用 MCP、hooks、webhook 或外部 Skill Pack。
- 不写入凭据、生产配置或客户数据。
- 不自动合并 PR。
- 不自动关闭 Issue。
- 不跳过验证或隐藏验证失败。
- 不通过 force-push 覆盖远端分支，除非 Owner Gate 明确授权具体分支和原因。

## Stop conditions

- 当前分支是 `main`。
- 当前不是独立任务分支。
- 当前分支是 release、stable、protected 或 long-lived 分支。
- Issue 未通过 Atomic Task Gate。
- Owner Gate required 但未裁决。
- 验证失败且原因未分类。
- Issue 范围与开放 PR 冲突。
- 变更需要外部凭据或生产配置。
- 用户要求直接 push main、跳过 PR 或自动合并。
- 操作需要 force-push、非快进推送或历史重写。

## 3O alignment

- `atomic-task-gate` determines whether execution can start.
- `planning` provides execution plan but cannot authorize scope expansion.
- `branch-lifecycle` checks branch safety.
- `git-commit` prepares safe commits.
- `local-validation` and `validation` provide evidence.
- `pr` owns the PR delivery path.
- Owner Gate is required for protected branch changes, force-push, release actions, external automation, or scope expansion.
