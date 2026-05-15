# Agent Runtime Profiles

Huayan 使用统一流程规范与具体工具 Profile 两层结构。

统一流程规范由 `AGENTS.md`、`docs/05-ai-project-os/README.md`、`docs/05-ai-project-os/ai-project-os.md` 定义。

本文件记录各类 AI 工具的运行差异，不覆盖统一流程。

## Profiles

| Runtime | Status | Notes |
|---|---|---|
| DeepSeek TUI | active | low-cost local AI development helper |
| Trae | optional | IDE-based development helper |
| Codex | optional | GitHub task and PR helper |
| Claude Code | candidate | local coding runtime after deployment |
| OpenClaw | candidate | orchestration runtime after selection |

## Rule

Every runtime must read `AGENTS.md`, follow GitHub Issue / PR workflow, create changes on a branch, verify locally, create PR, and use the project completion rule.
