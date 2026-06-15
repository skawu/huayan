---
name: light-omo-workflow
description: Run the Huayan OpenSpec + OpenCode + Oh-My-OpenAgent light workflow without enabling high-autonomy modes.
---

## Purpose

将 GitHub Issue 转换为可执行、可验证、可回写的轻量 AI 工作流。该技能只组织流程，不替代 Owner Gate、PR review 或最终验收。

## When to use

- 需要把 Issue 接入 OpenSpec、OpenCode、Oh-My-OpenAgent 组合流程。
- 需要避免多 Agent 高自治执行。
- 需要把聊天任务收敛到 GitHub Issue / PR。

## Inputs

- GitHub Issue 编号。
- `AGENTS.md`。
- `docs/05-ai-project-os/huayan-light-omo-runbook.md`。
- `.agents/templates/` 下的回写模板。

## Steps

1. 读取 Issue，并确认聊天只作为指针。
2. 执行 Atomic Task Gate。
3. 判断是否需要 OpenSpec 或 Markdown Spec。
4. 回写执行计划。
5. 判断 Owner Gate。
6. 创建独立分支。
7. 使用 OpenCode 或等价执行工具在范围内修改。
8. 运行本地验证。
9. 创建 PR 并写入验证证据。
10. 执行自审或工具复核。

## Outputs

- Issue intake comment。
- Atomic Task Plan comment。
- PR。
- 验证证据。
- Review Evidence。

## Validation

- `python tools/ai-governance/check_agent_assets.py`
- `python tools/ai-governance/check_pr_writeback.py`
- PR body 包含范围、不做范围、变更文件、验证证据。

## Forbidden

- 不启用 Team Mode、Ultrawork 或自动修复循环。
- 不自动合并 PR。
- 不自动关闭 Issue。
- 不把 `.omo/` 输出作为 canonical 事实源。
- 不将 Issue 范围扩大为工具治理重构。

## Blocked conditions

- Issue 未通过 Atomic Task Gate。
- Owner Gate 触发但没有裁决。
- 存在开放 PR 冲突。
