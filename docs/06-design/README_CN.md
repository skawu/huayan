# Huayan 设计目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/06-design/README.md
> Issue: #451

本目录是 Huayan 当前设计系统、UI/UX、视觉基线和资产规范文档的统一入口。

## 服务对象

- 维护当前视觉与交互基线的设计师。
- 需要读取设计系统与资产规范的前端贡献者。
- 希望先理解当前 UI/UX 方向、而不是先读历史 handoff 材料的产品和评审角色。

## 目录职责

- 保存当前设计系统、设计 token、视觉基线和工业资产规范。
- 提供当前设计入口，避免旧设计目录继续充当默认入口。
- 将当前设计基线与历史 handoff 包、过期视觉研究分离。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `product-visual-baseline.md` | 当前产品视觉基线。 |
| `product-design-system-v1.md` | 当前产品设计系统基线。 |
| `design-tokens-v1.md` | 当前设计 token 与系统化样式规则。 |
| `industrial-asset-guidelines.md` | 工业资产与场景视觉规范。 |

## 不应放入本目录的内容

- 历史高保真 handoff 包，这类内容应放在 `../archive/design/`。
- 发布证据或 Runtime 验证截图，这些内容应放在 `../07-release/`。
- 产品需求或架构规则。

## 与旧目录的迁移关系

- `docs/06-design/` 是当前设计系统与视觉规范内容的目标目录。
- `docs/design/`、`docs/03-design/` 等旧目录仍属于迁移债务，不能继续作为当前默认入口。
- 本任务不迁移、不翻译设计正文，只补齐目标目录入口配对。

## Archive 提醒

- Archive 中的设计材料只用于只读追溯，不能覆盖本目录中的当前视觉基线。
- 当设计 handoff 或视觉研究进入 superseded 状态时，应由后续 Atomic Task 迁入 `../archive/design/`。
