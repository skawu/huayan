---
name: ci-workflow-review
description: Compatibility redirect for reviewing workflow changes in the current Pull Request.
replaced_by: code-review
---

# ci-workflow-review

## Purpose

保留旧调用名称，确保当前 PR 中的 workflow diff 进入统一 pre-merge Review。

## Redirect

所有当前 PR 的 workflow permissions、secrets、runner、trigger、checkout、外部访问和 Owner Gate 检查转交：

```text
.agents/skills/code-review/SKILL.md
```

仓库级、周期或跨 workflow 治理必须由明确 Audit 任务直接选择 `audit`，不通过本 redirect 分流。

## Forbidden

- 不同时指向 code-review 和 audit；
- 不引用目标 Skill 的步骤编号；
- 不保留独立 workflow 规则、命令、严重度或结论；
- 不在本兼容文件继续扩展逻辑。
