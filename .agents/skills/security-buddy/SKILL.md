---
name: security-buddy
description: Compatibility redirect for security review of the current Pull Request.
replaced_by: code-review
---

# security-buddy

## Purpose

保留旧安全审查调用名称，确保当前 PR 的安全风险进入统一 finding 和结论体系。

## Redirect

当前 PR 的凭据、注入、路径、日志、敏感数据、依赖许可证和不安全默认值检查转交：

```text
.agents/skills/code-review/SKILL.md
```

周期或跨任务安全治理必须由明确 Audit 任务直接选择 `audit`，不通过本 redirect 维护第二目标。

## Forbidden

- 不同时指向 code-review 和 audit；
- 不维护独立 OWASP severity、规则、命令或结论；
- 不引用目标 Skill 的步骤编号；
- 不在本兼容文件继续扩展逻辑。
