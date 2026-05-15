# Agent Profiles

本目录存放 Huayan 项目中已实际使用或已正式接入的 AI Agent Runtime Profile。

## 定位

Huayan AI Project OS 使用两层结构：

1. 统一流程规范：由 `AGENTS.md`、`docs/05-ai-project-os/README.md`、`docs/05-ai-project-os/ai-project-os.md` 定义。
2. Agent Profile：说明某个具体工具如何安装、启动、接入 GitHub、执行验证和回写结果。

Agent Profile 只能说明工具差异，不重新定义 Huayan 的统一流程、Owner Gate、completed Gate、PR 规则和分支生命周期规则。

## 当前 Profile

| Agent | 文档 | 状态 |
|---|---|---|
| DeepSeek TUI | `deepseek-tui.md` | 当前优先使用 |
| Trae | `trae.md` | 已作为开发工具纳入规范 |
| Codex | `codex.md` | 已作为任务执行工具纳入规范 |

## 候选工具

Claude Code、OpenClaw 等工具在正式部署或实际用于 Huayan 后，再建立对应 Profile。
