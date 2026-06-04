# Huayan 路线图目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/02-roadmap/README.md
> Issue: #451

本目录是 Huayan 当前路线图、里程碑和发布门禁文档的统一入口。

## 服务对象

- 需要读取当前交付边界的 Project Owner 与发布负责人。
- 需要了解当前版本成熟度和发布条件的评估者。
- 在规划实现前需要先确认当前路线图或 release gate 的贡献者。

## 目录职责

- 保存当前有效的路线图与发布门禁事实源。
- 说明版本推进与里程碑级别的规划边界。
- 将路线图决策与发布证据、历史归档材料分离。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `v0.1-runtime-release-gate.md` | 当前 V0.1 Runtime 发布门禁与最小闭环标准。 |
| `v0.2.0.0-roadmap.md` | V0.2+ 系列版本路线图（设备模型系统→Designer→微服务→Runtime 工业能力）。 |

## 不应放入本目录的内容

- 最终发布说明、截图或发布证据包，这些内容应放在 `../07-release/`。
- 产品定义类内容，这些内容应放在 `../01-product/`。
- 已过期的 epic 或旧路线图草稿，这类内容后续应进入 `../archive/`。

## 与旧目录的迁移关系

- `docs/02-roadmap/` 是当前路线图与发布门禁事实的目标目录。
- `docs/epics/` 现已降级为过渡入口，旧 Epic 材料已迁入 `docs/archive/epics/`。
- `docs/06-epics/` 现已降级为 superseded 过渡入口，不再作为当前 roadmap、队列或 Epic 事实源入口。

## Archive 提醒

- 已归档的路线图或发布规划材料只用于追溯，不能替代本目录中的当前门禁。
- 失效的 milestone 材料应由后续 Atomic Task 迁入 `../archive/`。
