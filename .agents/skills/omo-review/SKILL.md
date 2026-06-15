---
name: omo-review
description: Use Oh-My-OpenAgent review roles as bounded PR review helpers, without granting merge, close, or Owner Gate authority.
---

## Purpose

将 Oh-My-OpenAgent 的复核能力限制在 PR 范围检查、质量检查和证据整理上，防止工具复核变成项目裁决。

## When to use

- PR 已创建并需要自审。
- 需要检查实现是否忠实于 Issue。
- 需要整理 review evidence。
- 需要专项检查 Qt/QML、CMake、文档或 workflow。

## Inputs

- PR 编号。
- 关联 Issue。
- PR diff。
- 验证证据。
- `.agents/templates/review-evidence.md`。

## Steps

1. 读取 PR 和关联 Issue。
2. 对比 diff 与 Issue 范围。
3. 检查验证证据是否完整。
4. 检查是否触发 Owner Gate。
5. 用模板回写复核证据。
6. 如发现阻断项，只标记 blocked，不自行合并。

## Outputs

- Review Evidence comment。
- must-fix 清单。
- risk note。
- ready / needs-rework / blocked 状态。

## Validation

- 复核证据引用 PR 和 Issue。
- 阻断项明确可执行。
- 未出现自动合并或自动关闭行为。

## Forbidden

- 不合并 PR。
- 不关闭 Issue。
- 不替代 Owner Gate。
- 不扩大 review 范围到无关文件。
- 不把 `.omo/` 状态作为事实源。

## Blocked conditions

- PR 未引用 Issue。
- PR 缺少验证证据。
- diff 明显超出 Issue 范围。
- Owner Gate 触发但无裁决记录。
