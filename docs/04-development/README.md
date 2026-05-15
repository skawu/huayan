# 04-development

本目录存放 Huayan 的开发规则、PR 门禁、构建验证、CI 规则、分支管理、审计制度、AI 开发环境、Agent Profile 和发布检查文档。

## 内容范围

- PR Merge Gate。
- 分支和 PR 工作流。
- 构建、安装、验证和 CI 规则。
- 代码质量、编码检查和回归验证要求。
- 项目审计制度：`audit-system.md`。
- AI Agent Runtime Profile。
- DeepSeek TUI 二次开发环境。

所有开发规则必须与 GitHub Issue、PR、CI、审计层级、AI Project OS 和 merged-main 完成口径保持一致。

## 必读文档

- `audit-system.md`：定义 L0-L6 审计层级、触发条件、输出要求、归档规则和发布审计要求。
- `agent-runtime-profiles.md`：定义 AI Agent Runtime Profile 的分层结构和职责边界。
- `agent-profiles/README.md`：Agent Profile 目录索引。
- `agent-profiles/deepseek-tui.md`：DeepSeek TUI Agent Profile。
- `agent-profiles/trae.md`：Trae Agent Profile。
- `agent-profiles/codex.md`：Codex Agent Profile。
- `deepseek-tui-development-environment.md`：定义 Windows + Qt + DeepSeek TUI 的标准二次开发环境、环境锁定、操作分工、验证链和 GitHub 回写流程。
