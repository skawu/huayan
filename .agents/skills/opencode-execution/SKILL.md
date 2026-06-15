---
name: opencode-execution
description: Execute a scoped Huayan Issue through OpenCode or an equivalent local coding runtime, with branch, validation, and PR evidence.
---

## Purpose

约束 OpenCode 执行行为，使其只在已授权 Issue 范围内修改文件，并通过分支、验证和 PR 交付。

## When to use

- Issue 已通过 Atomic Task Gate。
- 已回写执行计划。
- Owner Gate 状态为 not-required 或已裁决通过。

## Inputs

- GitHub Issue。
- 执行计划。
- 分支名。
- 变更文件范围。
- 验证命令。

## Steps

1. 确认当前分支不是 main。
2. 只读取和修改计划内文件。
3. 实施最小必要变更。
4. 运行任务所需验证。
5. 整理变更文件和验证证据。
6. 创建或更新 PR。
7. 将 PR 链接和验证摘要回写 Issue。

## Outputs

- 分支提交。
- PR body。
- 验证证据表。
- blocked 记录或 ready 记录。

## Validation

- `git diff --check`
- `python tools/ai-governance/check_text_encoding.py`
- 任务要求的构建、CTest 或 smoke。

## Forbidden

- 不直接推 main。
- 不扩大 Issue 范围。
- 不启用 MCP、hooks、webhook 或外部 Skill Pack。
- 不写入凭据、生产配置或客户数据。
- 不自动合并 PR 或关闭 Issue。

## Blocked conditions

- 当前不是独立任务分支。
- 验证失败且原因未分类。
- Issue 范围与开放 PR 冲突。
