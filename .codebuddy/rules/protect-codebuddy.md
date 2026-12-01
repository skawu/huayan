# 保护 .codebuddy 数据目录

`.codebuddy/` 是 IDE 数据目录，存放记忆（`memory/`）、MCP 配置（`mcp.json`）、设置（`settings.json`）与规则（`rules/`）。一旦丢失或污染，会导致跨会话上下文、工具配置与行为规范断裂。

## 约束

- 禁止删除、移动、重命名或清空 `.codebuddy/` 整体，也禁止删除其中的 `mcp.json`、`settings.json`、`rules/` 下文件。
- **允许**：`memory/` 下的工作记忆文件可由本 Agent 按系统指令正常追加 / 更新（这是 Agent 的常规操作，不构成"损坏"），但**不得删除或清空 `memory/`**。
- 禁止为"清理""重置""修复配置"等目的擅自改动 `mcp.json`、`settings.json`、`rules/` 下现有文件，除非用户明确要求。
- **例外优先级**：即便 `command-safety.md` 允许工作空间内删除，`.codebuddy/` 仍属于禁删例外，不得对其执行 `rm` / `del` / `rd` 等删除类操作——**但删除 `.codebuddy/` 下的非受保护临时文件（即非 `mcp.json`、`settings.json`、`rules/`、`memory/` 的文件，如 Agent 自建的 `pr_commit_msg.txt` 等）允许自动执行**，此类清理不构成数据损坏。
- 与 `command-safety.md` 的"统一判定规则"一致：`.codebuddy/` 下非受保护临时文件的删除 / 创建均为确定性放行，**不得因路径落在 `.codebuddy/` 保护区下而保守停顿**。保护边界仅限 `mcp.json`、`settings.json`、`rules/` 下文件及 `memory/`，此边界不因本规则的语气强调而放宽，也不因 `command-safety.md` 的放行而缩小。
