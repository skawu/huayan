---
name: issue-splitter
description: Compatibility redirect to the canonical Planning Skill.
replaced_by: planning
---

# issue-splitter

## Purpose

保留旧调用名称的兼容入口，确保历史配置转入当前唯一拆分流程。

## Redirect

所有非 Atomic 任务的拆分 proposal、DAG、子任务范围、validation profile、Owner Gate、依赖和停止条件必须转交：

```text
.agents/skills/planning/SKILL.md
```

调用 Planning 前必须已有 `atomic-task-gate` 的非 claimable 记录。

## Forbidden

- 不保留独立拆分 Steps、QA、模块规则或 GitHub 命令；
- 不机械要求“一模块一任务”；
- 不自行创建子 Issue、改标签或关闭 Parent；
- 不在本兼容文件继续增加拆分逻辑。
