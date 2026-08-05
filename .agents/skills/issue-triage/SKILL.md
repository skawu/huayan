---
name: issue-triage
description: Compatibility redirect to the canonical Atomic Task Gate.
replaced_by: atomic-task-gate
---

# issue-triage

## Purpose

保留旧调用名称的兼容入口，防止历史命令或 Agent 配置静默失效。

## Redirect

所有执行资格、classification、claimability、依赖/冲突检查和 next action 必须转交：

```text
.agents/skills/atomic-task-gate/SKILL.md
```

需要 Issue 标签、milestone、assignee 或模板字段建议时，另行手动调用 `issue-gardener`；它不替代 Gate。

## Forbidden

- 不保留独立 Steps、QA、GitHub 命令或 verdict；
- 不自行输出 claimable/blocked/needs-splitting；
- 不修改 Issue 元数据；
- 不在本兼容文件继续增加逻辑。
