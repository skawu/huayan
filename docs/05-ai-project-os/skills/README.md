# Huayan AI Agent 技能治理与映射

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-27
> 关联：#566

本目录是 Huayan 共享技能的治理、索引和映射入口。

## 目的

- 将技能治理、索引和运行时映射集中在一个位置。
- 将仓库可发现的共享技能体保持在 `.agents/skills/` 下。
- 避免创建同一技能内容的多个完整副本。

## canonical 技能源

`.agents/skills/` 是**唯一 canonical** 的技能源目录。

当前 `.agents/skills/` 包含 23 个技能：

规范治理（6）：`branch-cleanup`、`pr-review`、`docs-migration`、`local-validation`、`issue-triage`、`context-pruning`

开发治理（10）：`spec-aligner`、`issue-gardener`、`repo-cartographer`、`qt-cmake-qml-debug`、`debug-radar`、`code-review`、`pr-narrator`、`docs-whisperer`、`security-buddy`、`retrospective-bot`

版本管理（4）：`git-commit`、`issue-splitter`、`ci-workflow-review`、`release-executor`

发布证据（2）：`screenshot-capture`、`screen-recording`

外部引用（1）：`ui-ux-pro-max`（直接引用 [nextlevelbuilder/ui-ux-pro-max-skill](https://github.com/nextlevelbuilder/ui-ux-pro-max-skill)，MIT）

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
