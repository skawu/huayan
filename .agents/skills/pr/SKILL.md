---
name: pr
description: Manage the full GitHub Pull Request lifecycle for Huayan: create from branch, update with validation evidence, link to Issue, and prepare for merge.
---

## Purpose

管理 Huayan Pull Request 的完整生命周期：从独立分支创建 PR，关联 Issue，回写验证证据，直至满足合并条件。不包含合并决策（合并须经 PO 代理或 Owner 裁决）。

## When to use

- 代码变更完成且本地验证通过后，需要创建 PR。
- 需要将验证证据、变更说明回写到 PR。
- 需要检查 PR 是否满足合并前置条件。
- Issue 要求创建或更新 PR。

## Inputs

| 输入 | 来源 | 说明 |
|---|---|---|
| GitHub Issue | `gh issue view` | 关联的任务 Issue |
| 源分支名 | `git branch --show-current` | 当前工作分支 |
| 变更文件 | `git diff --name-only` | 变更内容概述 |
| 验证证据 | 本地验证输出 | 构建/测试/编码检查结果 |

## Outputs

| 产出 | 路径/形式 | 验证标准 |
|---|---|---|
| Pull Request | `gh pr view <number>` | 标题引用 Issue，正文含 `Closes #N`，标签匹配源 Issue |
| PR 描述 | PR body | 含 Issue 引用、变更摘要、验证结果分类、Owner Gate 状态 |
| 验证证据引用 | PR body / Issue comment | PR 与 Issue 之间证据交叉引用完整，不重复 |
| Issue 回写 | GitHub Issue comment | 含 PR 链接（`PR: #N`）和验证摘要 |
| 审查请求 | PR reviewers / label | 无 Owner Gate 时已指定审查人；有 Gate 时不请求审查 |

## Steps

1. 确认当前分支独立且变更已提交。
2. 确认本地验证已通过且证据已整理。
3. 创建 PR：`gh pr create --base main --title "<title>" --body "<body>"`，body 中必须引用 Issue。
4. 若 PR 已存在，更新 PR body 补充验证证据。
5. 确认 PR 描述包含：Issue 引用、变更摘要、验证结果分类、Owner Gate 状态（如适用）。
6. **QA 验证**：`gh pr view <pr> --json title,body,state,headRefName,baseRefName`，确认字段完整、Issue 引用正确。

## Validation

- `gh pr view <pr> --json title,body,state,headRefName,baseRefName`
- PR body 包含 `#<issue-number>` 引用
- 验证证据在 PR body 或 comment 中可见
- PR 状态为 `OPEN`

## GitHub write-back

- PR 创建或更新后，PR URL 回写到 Issue comment。
- 验证证据写入 PR body 或 comment。
- Chat reply 仅输出 PR URL 和状态摘要（≤ 3 行）。

## Forbidden

- 不可在 PR 中引用不存在的 Issue。
- 不可在验证未通过时创建 PR（除非 Issue 明确要求 draft PR）。
- 不可自行合并 PR（合并须经 PO 代理或 Owner 裁决）。
- 不可使用 force-push 修改已推送的分支。

## Blocked conditions

- 无关联 Issue（每个 PR 必须引用 Issue）。
- 本地验证未通过且无法修复。
- 源分支名与其他 PR 冲突。
- PR 创建被 GitHub API 限制。
