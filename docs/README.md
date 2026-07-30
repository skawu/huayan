# Huayan 文档中心

本文是 Huayan 正式文档的语言与角色入口，不承载第二份产品、架构或执行事实。

## 语言入口

- [简体中文](zh-CN/README.md)：唯一 canonical 人类可读源语言
- [English](en-US/README.md)：受控派生译文入口（当前为 Draft）
- [Deutsch](de-DE/README.md)：受控派生译文入口（当前为 Entwurf）
- [Русский](ru-RU/README.md)：受控派生译文入口（当前为 Черновик）

派生语言只有在译文通过评审并取得对应本地化状态后，才能作为有效译文使用；不得把草稿描述为当前产品事实。

## 事实源规则

1. 只有 `lifecycle_code: effective` 且 `source_role: canonical` 的文档是当前正式人类可读事实源。
2. `draft` 和 `in-review` 文档仅用于编写与评审。
3. 字段级契约以 `schemas/`、代码、CMake、部署清单和测试为优先事实源。
4. 动态任务、进度、交接、单次评审意见和下一步清单进入 GitHub Issue/PR。
5. AI 执行规则只从根 `AGENTS.md` 和 `.agents/` 读取。
6. 已下线路径由 `tools/docs/rules.json` 的 `retired_roots` 阻止回流。

## 角色入口

| 角色 | 当前入口 |
|---|---|
| 产品与业务 | `zh-CN/02-产品定义/`、`zh-CN/03-需求规格/` |
| 架构与开发 | `zh-CN/04-系统架构/`、`zh-CN/05-软件设计/`、`zh-CN/07-开发指南/` |
| UX 与 Qt/QML | `zh-CN/06-体验设计/` |
| 安全与审计 | `zh-CN/08-安全合规/` |
| 交付与运维 | `zh-CN/09-部署运维/`、`zh-CN/12-用户文档/` |
| QA 与发布 | `zh-CN/10-测试验收/`、`zh-CN/11-版本发布/` |
| 文档维护者 | [文档治理入口](zh-CN/00-文档治理/README.md)、`docs/manifest.yaml`、`tools/docs/` |

进入具体文档后，应先检查本地化状态、适用基线和文档控制表。

## 治理与验证

```bash
python tools/docs/render_control_header.py --check
python tools/docs/validate_docs.py --changed-base origin/main
python tools/docs/inventory.py
```

- [文档治理标准](zh-CN/00-文档治理/文档治理标准.md)
- [文档信息架构](zh-CN/00-文档治理/文档信息架构.md)
- [文档分类与存放规则](zh-CN/00-文档治理/文档分类与存放规则.md)
- [文档编号与元数据规范](zh-CN/00-文档治理/文档编号与元数据规范.md)
- [文档状态与评审规范](zh-CN/00-文档治理/文档状态与评审规范.md)
- [文档编写规范](zh-CN/00-文档治理/文档编写规范.md)
- [事实源与基线管理规范](zh-CN/00-文档治理/事实源与基线管理规范.md)
- [多语言内容管理规范](zh-CN/00-文档治理/多语言内容管理规范.md)
- [项目术语表](zh-CN/00-文档治理/项目术语表.md)
