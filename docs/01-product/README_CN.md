# Huayan 产品目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/01-product/README.md
> Issue: #451

本目录是 Huayan 当前产品定位、产品基线和业务架构文档的统一入口。

## 服务对象

- 需要理解产品边界和价值定义的 Product Owner、产品经理与业务负责人。
- 在阅读详细架构或发布材料前，需要先了解当前产品基线的评估者。
- 需要理解实现任务背后产品意图的 AI worker 与贡献者。

## 目录职责

- 汇总当前产品定义与产品重基线文档。
- 说明业务架构和产品侧的范围边界。
- 提供当前产品入口，避免旧产品目录继续被当作事实源。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `product-definition.md` | 当前产品定义与顶层定位。 |
| `business-architecture.md` | 业务架构与平台角色边界。 |
| `product-rebaseline.md` | 产品重基线与更新后的产品语言对齐。 |

## 不应放入本目录的内容

- 发布证据、发布检查表或最终验证报告，这些内容应放在 `../07-release/`。
- 技术架构或协议边界，这些内容应放在 `../03-architecture/`。
- 历史产品策略草稿，这类内容后续应进入 `../archive/product/`。

## 与旧目录的迁移关系

- `docs/01-product/` 是当前产品与业务文档的目标目录。
- `docs/product/` 及 archive 中的旧产品材料仍属于迁移债务，不是当前入口。
- 本任务不迁移、不重命名旧产品文档，只明确目标目录入口。

## Archive 提醒

- Archive 材料可以用于追溯，但不能覆盖本目录中的当前产品事实。
- 当产品文档不再属于 canonical 状态时，应由后续 Atomic Task 迁入 `../archive/product/`。
