---
name: pr-review
description: Compatibility redirect to the canonical current Pull Request review owner.
replaced_by: code-review
---

# pr-review

## Purpose

保留旧 PR Review 调用名称，统一进入当前 `review.pr` route。

## Redirect

当前 PR 的范围、正确性、验证证据及条件安全/workflow/QML/CMake/docs 检查全部转交：

```text
.agents/skills/code-review/SKILL.md
```

## Forbidden

- 不同时指向 code-review 和 audit；
- 不引用目标 Skill 的步骤编号；
- 不保留独立 scope、security、CI、严重度或结论；
- 不在本兼容文件继续扩展逻辑。
