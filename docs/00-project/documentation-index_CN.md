# Huayan 文档索引

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: docs/00-project/documentation-index.md
> Issue: #677

## 1. 目的

本文索引 Huayan 的稳定文档入口。

长期文档描述产品目标、模型规格、架构边界、交付规则和运行规则。实现进度、任务记录和短期状态由 Issue、PR、Release 记录承载。

## 2. 产品定义

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。

SCADA/HMI 是 Huayan 内部的一种运行时可视化和交付形态，不作为顶层产品定义。

## 3. 主入口

| 入口 | 用途 |
|---|---|
| `README.md` | 项目概览。 |
| `README_CN.md` | 中文项目概览。 |
| `docs/README.md` | 英文文档中心。 |
| `docs/README_CN.md` | 中文文档中心。 |
| `docs/00-project/product-target_CN.md` | 产品目标规格。 |
| `docs/01-product/capability-map_CN.md` | 产品能力规格。 |
| `AGENTS.md` | 维护者和 Agent 入口。 |

## 4. 文档类别

| 类别 | 目录 |
|---|---|
| 项目 / 治理 | `docs/00-project/` |
| 产品 / 业务 | `docs/01-product/` |
| 路线图 / 规划 | `docs/02-roadmap/` |
| 架构 / 模型 | `docs/03-architecture/` |
| 开发 / 工程 | `docs/04-development/` |
| AI Project OS | `docs/05-ai-project-os/` |
| 设计 / UX / 资产 | `docs/06-design/` |
| 发布 / QA | `docs/07-release/` |
| Archive / Historical | `docs/archive/` 和 `archive/` |

## 5. 推荐阅读顺序

### 产品

1. `README.md` 或 `README_CN.md`
2. `docs/README.md` 或 `docs/README_CN.md`
3. `docs/00-project/product-target_CN.md`
4. `docs/01-product/product-definition.md`
5. `docs/01-product/capability-map_CN.md`
6. `docs/02-roadmap/`

### 架构与开发

1. `docs/03-architecture/README.md` 或 `docs/03-architecture/README_CN.md`
2. `docs/03-architecture/project-schema.md`
3. `docs/03-architecture/page-schema.md`
4. `docs/03-architecture/runtime-bindings.md`
5. `docs/03-architecture/runtime-actions.md`
6. `docs/04-development/local-build-test-baseline.md`
7. `tests/README.md`

### 维护与自动化

1. `AGENTS.md`
2. `.agents/README.md`
3. `docs/05-ai-project-os/README.md` 或 `README_CN.md`
4. 当前 Issue 或 PR

## 6. 命名规则

根 README 保留约定名称：

```text
README.md
README_CN.md
```

长期双语文档使用：

```text
<topic>_CN.md
<topic>_EN.md
```

## 7. 历史材料

归档和历史文档只用于追溯，不定义产品目标或实现要求。
