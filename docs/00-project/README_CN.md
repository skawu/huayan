# Huayan 项目治理目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/00-project/README.md
> Issue: #451

本目录是当前项目事实源、文档治理规则、目录重构规则和项目级决策记录的统一入口。

## 服务对象

- 需要读取当前项目事实和文档规则的维护者。
- 负责目录边界和迁移顺序裁决的 Project Owner 与治理 worker。
- 在读取任务 Issue / PR 前需要先进入 canonical 文档索引的 AI worker。

## 目录职责

- 定义文档信息架构、目标目录树和迁移计划。
- 记录项目定位、项目宪章、决策日志和文档盘点结果。
- 提供当前文档事实源与治理基线的总索引。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `documentation-index.md` | 当前文档索引与阅读顺序。 |
| `documentation-information-architecture_CN.md` | 用户入口、目录边界与双语维护规则。 |
| `documentation-governance-standard.md` | 文档状态、生命周期与治理基线。 |
| `documentation-target-tree.md` | 目标 docs 目录树与目录职责。 |
| `documentation-migration-plan.md` | 迁移、归档与删除计划。 |

## 不应放入本目录的内容

- 产品需求、PRD 或面向市场的路线图内容。
- 应属于 `../03-architecture/` 或 `../04-development/` 的技术实现规格。
- 仅为追溯保留的历史材料，这类内容应进入 `../archive/`。

## 与旧目录的迁移关系

- `docs/00-project/` 是当前项目与治理文档的目标目录。
- `docs/project-brain/` 现已降级为过渡入口；有效文档已拆分到 `docs/00-project/`、`docs/01-product/`、`docs/02-roadmap/`、`docs/03-architecture/`、`docs/05-ai-project-os/` 与 `docs/archive/project-brain/`。
- 本任务不迁移、不重命名现有项目文档，只补齐目录入口。

## Archive 提醒

- Archive 中的材料不是当前事实源。
- 当项目或治理文档进入 superseded 状态时，应由后续 Atomic Task 迁入 `../archive/`，而不是继续与当前入口并存。
