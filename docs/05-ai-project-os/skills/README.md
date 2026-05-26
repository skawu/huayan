# Huayan AI Agent 技能治理与映射

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-26
> 关联：#566

本目录是 Huayan 共享技能的治理、索引和映射入口。

## 目的

- 将技能治理、索引和运行时映射集中在一个位置。
- 将仓库可发现的共享技能体保持在 `.agents/skills/` 下。
- 避免创建同一技能内容的多个完整副本。

## 仓库级共享技能

首个最小共享技能基线与 `.agents/skills/` 目录对齐。

当前预置基线（由系统注入）：

- `branch-cleanup`
- `pr-review`
- `docs-migration`
- `local-validation`
- `issue-triage`
- `context-pruning`

#566 全量治理新增（已合并）：

- `spec-aligner`、`issue-gardener`、`repo-cartographer`
- `qt-cmake-qml-debug`、`debug-radar`、`code-review`
- `pr-narrator`、`docs-whisperer`、`security-buddy`、`retrospective-bot`

每个技能必须提供 `SKILL.md`，包含 YAML 前置元数据和所需的 Huayan 执行段落。

推荐配对使用：

- 在 `branch-cleanup`、`pr-review`、`docs-migration`、`local-validation` 和 `issue-triage` 之前使用 `context-pruning`，以保持上下文精炼，同时不削弱 GitHub 事实核查或验证证据。

## Agent 开发辅助技能

- `agent-development-skills-evaluation.md` 定义了 Agent 开发辅助技能的评估标准、准入分类、Owner Gate 触发条件和使用边界。
- 辅助技能不是业务技能，不替代 GitHub Issue / PR 工作流。
- 外部技能保持 `reference-only`，直到有单独的 Atomic Task 记录其许可证、供应链、安全性和可维护性证据。

## 与 Worker Profile 的关系

- Worker profile 位于 `docs/05-ai-project-os/worker-profiles/`。
- Profile 定义角色、权限边界、默认读取路径和回写规则。
- Skill 定义可复用的任务流程。

## 为什么用 `.agents/skills/`

- Codex 支持 `.agents/skills/` 作为仓库级可发现路径。
- opencode 与 `.agents/skills/` 兼容。
- 一个共享仓库入口减少技能树重复。

## 为什么不同步 `.opencode/skills/`

- 本基线不创建 `.opencode/skills/` 完整副本，因为这会产生第二个技能源需要同步。
- 未来若需要 opencode 特定适配，应是最小指针层，而非第二个完整镜像。

## 治理边界

- 本目录是索引和映射层。
- 不替代 `AGENTS.md`。
- 不替代 `docs/05-ai-project-os/ai-development-standard.md`。
- 不授权非原子工作。
