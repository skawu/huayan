# Huayan 发布目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/07-release/README.md
> Issue: #451

本目录是 Huayan 当前发布证据、发布资产和发布相关验证文档的统一入口。

## 服务对象

- 需要读取发布证据和打包参考的 QA 与发布负责人。
- 需要理解当前发布相关材料的用户与评估者。
- 需要知道发布资产和验证证据应放在哪里的贡献者。

## 目录职责

- 保存发布资产、发布证据规则和发布相关支撑文档。
- 在用户阅读本目录文件前，先将其指向 `../02-roadmap/` 中当前有效的 release gate。
- 将当前发布支撑材料与 archive 中的历史发布包分离。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `../02-roadmap/v0.1-runtime-release-gate.md` | 当前有效的发布门禁与最小闭环标准。 |
| `v0.1-release-readiness-checklist.md` | V0.1 发布就绪检查清单 — 构建、测试、编码、验证检查项。 |
| `v0.1-manual-acceptance.md` | V0.1 人工验收手册 — Designer/Runtime 启动、标签元数据、Offline/Online 验证。 |
| `release-assets-v1.md` | 发布资产清单与打包支撑材料。 |
| `screenshot-and-visual-evidence-policy.md` | 截图与视觉证据要求。 |
| `release-gates-v1.md` | 保留用于对照与后续清理规划的旧发布门禁材料。 |

## 不应放入本目录的内容

- 应属于 `../02-roadmap/` 的产品路线图和发布优先级决策。
- 技术架构或实现边界文档。
- 历史 release notes 和旧发布包，这类内容应放在 `../archive/release/`。

## 与旧目录的迁移关系

- `docs/07-release/` 是当前发布相关支撑材料的目标目录。
- `docs/release/` 等旧目录仍属于迁移债务，旧版本发布包后续应迁入 `../archive/release/`。
- 本任务不迁移发布正文，只补齐目标目录入口配对。

## Archive 提醒

- `../archive/release/` 只用于历史追溯，不是当前发布事实源。
- 当发布文档不再属于当前活跃发布边界时，应由后续 Atomic Task 归档，而不是继续与当前入口并存。
