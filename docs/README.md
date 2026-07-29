# Huayan 文档中心

Huayan 正在按 V7.1 方案重构文档体系。本文是语言、角色和迁移状态入口，不承载第二份产品或架构事实。

## 语言入口

- [简体中文](zh-CN/README.md)：唯一人类可读源语言，正在建设
- [English](en-US/README.md)：受控译文入口
- [Deutsch](de-DE/README.md)：受控译文入口
- [Русский](ru-RU/README.md)：受控译文入口

其他语言只在存在合格译文时创建对应类别，不通过空目录伪造覆盖率。

## 迁移期事实规则

1. 只有 `lifecycle_code: effective` 且 `source_role: canonical` 的文档可以作为当前唯一事实源。
2. `draft` 和 `in-review` 文档只能用于编写与评审，不得被根入口表述为已生效规范。
3. 字段级契约优先以 `schemas/`、代码、CMake、部署清单和测试为准。
4. `docs/00-project`～`07-release`、`docs/architecture` 和 `docs/huayan` 是迁移输入，禁止新增新的长期正式文档。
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

以上新目录当前处于迁移建设阶段；进入具体文档后必须先检查本地化状态和适用基线。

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
- [迁移任务 #932](https://github.com/skawu/huayan/issues/932)

## 规划与迁移（Alpha-1，迁移期）

> 以下为 Alpha-1 阶段规划与架构重置基线，属于迁移期输入，不进入长期正式规范。

- [Alpha-1 新旧架构依赖与迁移矩阵](architecture/alpha-1-migration-matrix.md)
- [架构重置 T1–T9 高级开发任务基线](../architecture-blueprint/SENIOR-DEV-TASK-PROMPTS.md)
