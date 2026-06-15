# Huayan 文档索引

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: docs/00-project/documentation-index.md
> Issue: #443、#387、#668、#670

## 1. 目的

本文是 Huayan 文档信息架构重基线后的顶层文档索引。

它用于防止 Agent、贡献者和维护者继续把过期路线图、旧状态页、旧发布记录、旧任务队列、旧架构文档或旧交接文档当作当前事实源。

大多数第三方读者应先阅读 `docs/README_CN.md` 或 `docs/README.md`，再进入本文。

## 2. 最高项目定义

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。

SCADA/HMI 只是 Huayan 内部的一种 Runtime 可视化、监控交互和交付形态，不得作为项目顶层定义。

## 3. 主入口

| 入口 | 语言 | 用途 |
|---|---|---|
| `README.md` | EN | GitHub 默认根入口和项目概览。 |
| `README_CN.md` | CN | 中文根入口。 |
| `docs/README.md` | EN | 英文文档中心入口。 |
| `docs/README_CN.md` | CN | 中文文档中心入口。 |
| `docs/00-project/project-status_CN.md` | CN | 面向评审者和贡献者的当前项目状态。 |
| `docs/01-product/capability-map_CN.md` | CN | 产品能力成熟度矩阵。 |
| `AGENTS.md` | EN/CN mixed | AI Agent 统一入口。 |

## 4. 文档类别

| 类别 | 目录 | 受众 |
|---|---|---|
| 项目 / 治理 | `docs/00-project/` | Maintainer、PO、评审者、AI Agent。 |
| 产品 / 业务 | `docs/01-product/` | PO、评审者、业务负责人。 |
| 路线图 / 规划 | `docs/02-roadmap/` | PO、Release Manager、评审者。 |
| 架构 / 模型 | `docs/03-architecture/` | 架构师、开发者、AI Agent。 |
| 开发 / 工程 | `docs/04-development/` | 开发者、维护者。 |
| AI Project OS | `docs/05-ai-project-os/` | AI Worker、PO Agent、维护者。 |
| 设计 / UX / 资产 | `docs/06-design/` | UI/UX、产品、前端开发者。 |
| 发布 / QA | `docs/07-release/` | QA、Release Manager、用户。 |
| Archive / Historical | `docs/archive/` 和 `archive/` | 维护者、审计追溯。 |

## 5. 当前文档治理集合

| 范围 | 文档 |
|---|---|
| 信息架构与双语规则 | `docs/00-project/documentation-information-architecture_CN.md` |
| Information architecture and bilingual rules | `docs/00-project/documentation-information-architecture_EN.md` |
| 文档治理标准 | `docs/00-project/documentation-governance-standard.md` |
| 目标目录树 | `docs/00-project/documentation-target-tree.md` |
| 文档索引 | `docs/00-project/documentation-index.md` / `documentation-index_CN.md` |
| 决策记录 | `docs/00-project/decision-log.md` |

## 6. 当前推荐阅读顺序

### 6.1 评审者 / 产品 / 业务

1. `README.md` 或 `README_CN.md`
2. `docs/README.md` 或 `docs/README_CN.md`
3. `docs/00-project/project-positioning.md`
4. `docs/00-project/project-status_CN.md`
5. `docs/01-product/product-definition.md`
6. `docs/01-product/capability-map_CN.md`
7. `docs/02-roadmap/`

### 6.2 架构师 / 开发者

1. `docs/README.md` 或 `docs/README_CN.md`
2. `docs/03-architecture/README.md` 或 `docs/03-architecture/README_CN.md`
3. `docs/03-architecture/project-schema.md`
4. `docs/03-architecture/page-schema.md`
5. `docs/03-architecture/runtime-bindings.md`
6. `docs/03-architecture/runtime-actions.md`
7. `docs/04-development/local-build-test-baseline.md`
8. `tests/README.md`

### 6.3 AI Agent / Worker / PO Agent

1. `AGENTS.md`
2. `.agents/README.md`
3. `docs/05-ai-project-os/README.md` 或 `README_CN.md`
4. `docs/05-ai-project-os/huayan-light-omo-runbook.md`
5. 当前 GitHub Issue 或 PR

高风险任务还必须读取 `AGENTS.md`、`agent-handoff-index.md` 和当前 Issue 指向的完整 AI Project OS 文档。

### 6.4 QA / Release

1. `docs/00-project/project-status_CN.md`
2. `docs/01-product/capability-map_CN.md`
3. `docs/07-release/`
4. `docs/04-development/local-build-test-baseline.md`
5. 后续新增的具体发布验证报告

## 7. 双语命名规则

根 README 例外：

```text
README.md       英文 GitHub 默认入口，不加 _EN
README_CN.md    中文根入口
```

docs README 例外：

```text
docs/README.md       英文 docs 默认入口，不加 _EN
docs/README_CN.md    中文 docs 入口
```

普通长期文档：

```text
<topic>_CN.md
<topic>_EN.md
```

现有未加后缀的长期文档属于迁移债务，必须由后续 Atomic Task 处理。

## 8. 不得单独作为当前事实源的文档

以下文档类别可用于追溯，但不能覆盖当前 canonical 集合：

- 历史 current-state 文档；
- 旧发布记录；
- 旧产品路线图；
- 旧 AI 队列评论；
- 已归档流程记录；
- 架构重基线前的设计交接文档；
- 旧 UI 范围任务 PRD；
- 等待迁移的旧目录文档。

## 9. 清理规则

不能因为文档旧就直接删除。必须先通过文档迁移计划或专项清理审计分类。

允许动作：

- keep；
- update；
- translate / pair；
- rename；
- move-to-target-directory；
- move-to-archive；
- merge-into-canonical；
- delete-after-review。

Worker 清理任务必须在审计清单被接受后拆成独立 Atomic Task。

## 10. 本文完成范围

本文只索引文档信息架构基线，不负责一次性移动、删除或翻译所有旧文档。
