---
name: atomic-task-gate
description: Decide whether a Huayan GitHub Issue is small, clear, bounded, and verifiable enough for one branch and one PR.
---

## Purpose

在执行前判断 Issue 是否可以直接开发，避免 Epic、Parent Task 或范围不清的任务进入代码修改阶段。

## When to use

- 接手任何新 Issue 时。
- 创建分支前。
- 发现任务范围跨多个模块时。
- PR review 发现范围漂移时。

## Inputs

- GitHub Issue 标题、正文、标签和评论。
- 开放 PR 列表。
- 相关规范和验收标准。

## Pass criteria

1. 一个明确目标。
2. 一个主要模块或一组直接相关文件。
3. 一个 PR 可以完成。
4. 有不做范围。
5. 有可验证验收标准。
6. 无未裁决 Owner Gate。
7. 无开放 PR 冲突。
8. 不依赖聊天正文作为事实源。

## Outputs

- 判定：atomic-task / needs-splitting / parent / epic / blocked。
- 理由：通过或阻断原因。
- 下一步：claim / split / block / ask-owner。

## Validation

- Issue comment 中存在 Gate 判定。
- 非 atomic 任务没有创建开发分支。
- blocked 任务写明阻断条件。

## Forbidden

- 不对非 atomic Issue 直接开发。
- 不从聊天中补全缺失验收标准。
- 不忽略开放 PR 冲突。
- 不把 Owner Gate 事项判定为普通任务。

## Blocked conditions

- 缺少验收标准。
- 范围跨越多个独立模块。
- 需要 Owner Gate 但没有记录。
- 已存在同范围开放 PR。
