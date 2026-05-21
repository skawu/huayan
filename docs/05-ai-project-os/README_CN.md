# Huayan AI Project OS 目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/05-ai-project-os/README.md
> Issue: #451

本目录是 Huayan 当前 AI 接手、worker 协调、批处理执行和 AI 开发规则的统一入口。

## 服务对象

- 需要读取当前接手入口和执行规则的 AI worker。
- 负责 Issue、PR 复核、返工与批处理协调的 PO 代理。
- 审计 AI 执行边界和本地验证要求的维护者。

## 目录职责

- 保存当前 AI 接手索引、上下文包、开发规范、branch-cleanup 规则和协调硬门禁。
- 定义 worker 如何读取 GitHub 任务、执行 Atomic Task、进行本地验证并回写结果。
- 将 AI 协调规则与通用工程基线、业务架构文档分离。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `agent-handoff-index.md` | AI worker 统一接手索引。 |
| `huayan-agent-context-pack.md` | 普通任务默认上下文包。 |
| `ai-development-standard.md` | 当前汇总后的 AI 执行总规范。 |
| `po-worker-coordination-hard-gate.md` | 当前 PO 代理与 worker 协调硬门禁。 |
| `atomic-task-local-validation-branch-cleanup.md` | Atomic Task、本地验证与源分支清理规则。 |

## 不应放入本目录的内容

- 产品定义或发布规划内容。
- 应属于 `../04-development/` 的通用构建、依赖或 CI 规则。
- 历史流程日志，这类内容后续应进入 `../archive/process/`。

## 与旧目录的迁移关系

- `docs/05-ai-project-os/` 是当前 AI 执行与协作规则的目标目录。
- `docs/ai-governance/`、`docs/roles/` 等旧目录仍属于迁移债务，不能覆盖当前入口。
- 本任务只补齐目录入口配对，不修改 AI Project OS 规则语义。

## Archive 提醒

- Archive 材料只用于追溯，不能覆盖本目录中的当前 AI 执行规则。
- 已 superseded 的 AI 协调材料应由后续 Atomic Task 迁入 `../archive/process/` 或其他归档位置。
