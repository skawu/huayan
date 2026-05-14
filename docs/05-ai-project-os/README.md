# 05-ai-project-os

本目录存放 Huayan AI Project OS 相关文档，用于规范全 AI 项目的接手、治理、审计、Action Plan 和人工确认流程。

## 主要文件

- `new-chat-handoff.md`：新 AI / 新聊天接手项目的最小流程。
- `ai-project-os.md`：AI Project OS 的总体设计。
- `role-skills.md`：AI 角色与能力边界。
- `governance-engine.md`：治理规则、检查项和状态判断。
- `action-dispatcher.md`：Action Plan 与 GitHub 写操作确认机制。
- `memory-and-audit.md`：项目记忆、审计归档和追溯机制。
- `rfc-process.md`：重大治理变更的 RFC 流程。

## 原则

AI Project OS V1 以 GitHub 为事实源，工具默认 dry-run，不自动合并 PR、不删除分支、不关闭 Issue、不直接写 main。任何 GitHub 写操作都必须先形成 Action Plan，并经过用户确认。