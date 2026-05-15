# Agent Runtime Profiles

Huayan 使用统一流程规范与具体工具 Profile 两层结构。

统一流程规范由以下文件定义：

- `AGENTS.md`
- `docs/05-ai-project-os/README.md`
- `docs/05-ai-project-os/ai-project-os.md`

Agent Runtime Profile 用于说明具体工具的安装、启动、适用任务、成本边界、操作差异和验证方式，不重新定义项目流程。

## Profile 目录

正式 Profile 位于：

```text
docs/04-development/agent-profiles/
```

## 当前正式 Profile

| Runtime | Profile | 状态 | 用途 |
|---|---|---|---|
| DeepSeek TUI | `agent-profiles/deepseek-tui.md` | active | 低成本本地开发辅助、中文任务理解、文档与代码辅助 |
| Trae | `agent-profiles/trae.md` | active | IDE 型开发辅助、本地代码阅读与局部开发 |
| Codex | `agent-profiles/codex.md` | active-limited | GitHub Issue / PR 型任务执行，受额度限制 |

## 候选 Runtime

| Runtime | 状态 | 建立 Profile 条件 |
|---|---|---|
| Claude Code | candidate | 本地部署并正式用于 Huayan 后建立 |
| OpenClaw | candidate | 选型确认并正式接入 Huayan 后建立 |

## 统一规则

所有 Runtime 必须读取 `AGENTS.md`，遵守 GitHub Issue / PR 工作流，在分支上完成修改，执行验证，创建 PR，并使用项目统一完成口径：

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```

Profile 不得覆盖 Huayan AI Project OS 的统一流程、Owner Gate、completed Gate、PR 规则和分支生命周期规则。
