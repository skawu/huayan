# Huayan Archive 目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/archive/README.md
> Issue: #451

本目录是历史与 superseded 文档的顶层入口，只用于追溯，不是当前事实源。

## 服务对象

- 需要追踪文档演化过程的维护者。
- 需要读取历史流程或发布证据的审计角色。
- 需要先确认某份文档是否已归档、再决定能否当作当前事实的 worker。

## 目录职责

- 在文档退出当前目标目录后，保存历史产品、设计、发布和流程材料。
- 提供顶层警示，明确 archive 内容只用于只读追溯。
- 防止归档材料被误认为当前产品、架构、开发或 AI 协调事实。

## 推荐阅读入口

| 入口 | 作用 |
|---|---|
| `product/README.md` | 已归档的产品方向与早期规划材料。 |
| `design/README.md` | 已归档的设计 handoff 与视觉系统材料。 |
| `release/` | 历史发布包与发布记录。 |
| `process/` | 历史验证、清理与流程报告。 |

## 不应放入本目录的内容

- 仍在驱动实现或发布决策的当前 canonical 文档。
- 当前有效的产品、路线图、架构、开发或 AI 协调入口文档。
- 仅为方便查找而新建、但其实并未过期的“伪归档”文档。

## 与旧目录的迁移关系

- `docs/archive/` 是 superseded 或历史材料在后续清理任务中的目标目录。
- `docs/project-brain/`、`docs/epics/`、`docs/records/` 以及其他编号冲突目录仍属于迁移债务，需由后续任务决定归档、合并或删除。
- 本任务只补齐 archive 顶层入口，不迁移任何现有历史文档。

## Archive 提醒

- `docs/archive/` 下的所有内容都以追溯优先，绝不能当作当前事实源。
- 如果你需要当前答案，应返回 `../README.md` 或 `docs/00-project/` 到 `docs/07-release/` 的目标目录入口。
