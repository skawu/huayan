# Huayan 文档中心

Huayan 以 `docs/zh-CN/` 作为中文唯一人类可读事实源。本文是语言与角色入口，不承载第二份产品或架构事实。

## 语言入口

- [简体中文](zh-CN/README.md)：唯一人类可读源语言，已生效
- [English](en-US/README.md)：受控译文入口
- [Deutsch](de-DE/README.md)：受控译文入口
- [Русский](ru-RU/README.md)：受控译文入口

其他语言只在存在合格译文时创建对应类别，不通过空目录伪造覆盖率。

## 事实源规则

1. 只有 `lifecycle_code: effective` 且 `source_role: canonical` 的文档可以作为当前唯一事实源。
2. `draft` 和 `in-review` 文档只能用于编写与评审，不得被根入口表述为已生效规范。
3. 字段级契约优先以 `schemas/`、代码、CMake、部署清单和测试为准。
4. 已退役路径由 `tools/docs/rules.json` 的 `retired_roots` 阻止回归，不得恢复为当前文档根。
5. 动态任务、进度、交接、单次评审意见和下一步清单进入 GitHub Issue/PR。
6. AI 执行规则只从根 `AGENTS.md` 和 `.agents/` 读取。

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

进入具体文档后必须检查生命周期、来源角色和适用基线；未生效内容不得作为当前承诺。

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
