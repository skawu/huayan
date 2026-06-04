# Huayan 文档中心

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-29
> Pair: docs/README.md
> 关联：#443、#387、#619、#622、#624

这是 Huayan 的文档中心。

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。本文档中心正在围绕用户角色、文档类别和 CN / EN 成对文档规则重建。

[English](README.md)

---

## 按用户角色查找文档

| 用户角色 | 从这里开始 | 用途 |
|---|---|---|
| 评估者 | `../README.md`、`01-product/`、`02-roadmap/` | 了解 Huayan 是什么、成熟度和版本边界 |
| 试用者 | `../README.md`、`07-release/`、`examples/` | 运行示例、理解当前限制 |
| 产品 / PO / 业务负责人 | `01-product/`、`02-roadmap/` | 产品定位、业务架构、路线图、发布门禁 |
| 架构师 | `03-architecture/` | 技术架构、模型、Runtime / Designer 边界 |
| 开发者 / 贡献者 | `04-development/`、`../tests/README.md` | 构建、测试、依赖、安全、CI、贡献流程 |
| 设计师 / UI/UX | `06-design/` | 设计系统、交互规范、视觉资产、高保真交接 |
| QA / 发布负责人 | `07-release/`、`02-roadmap/` | 发布说明、发布检查、验证报告、已知限制 |
| AI Worker / PO 代理 | `../AGENTS.md`、`05-ai-project-os/README.md`、`05-ai-project-os/README_CN.md` | 接手、执行协议、Batch、PO / worker 协调 |
| 维护者 / 治理负责人 | `00-project/` | 文档治理、决策记录、归档规则 |

---

## 按文档类别查找文档

| 类别 | 目录 | 当前职责 |
|---|---|---|
| Project / Governance | `00-project/` | 项目事实源、文档治理、决策记录、当前状态 |
| Product / Business | `01-product/` | 产品定位、业务架构、产品边界 |
| Roadmap / Planning | `02-roadmap/` | 路线图、里程碑、release gate |
| Architecture / Model | `03-architecture/` | 技术架构、ProjectDocument、Runtime、Designer、协议/数据/事件模型 |
| Development / Engineering | `04-development/` | 构建、测试、依赖、安全、CI、贡献规则 |
| AI Project OS | `05-ai-project-os/` | AI 接手、worker 协作、Batch、PO 代理规则 |
| Design / UX / Assets | `06-design/` | 设计系统、UI/UX、视觉资产 |
| Release / QA | `07-release/` | 发布说明、发布检查、验证报告、已知限制 |
| Archive / Historical | `archive/` | 历史资料，只读追溯，不作为当前事实源 |

---

## 当前文档治理事实源

| 文档 | 用途 |
|---|---|
| `00-project/documentation-information-architecture_CN.md` | 文档分类、用户入口、双语命名规则 |
| `00-project/documentation-information-architecture_EN.md` | 上述文档的英文配对版本 |
| `00-project/documentation-governance-standard.md` | 文档治理、状态、生命周期、PR 要求 |
| `00-project/documentation-target-tree.md` | 目标目录结构与目录职责 |
| `00-project/documentation-index.md` | 文档索引与 canonical 阅读顺序 |

---

## 当前产品与架构事实源

| 文档 | 用途 |
|---|---|
| `01-product/product-definition.md` | 产品定义 |
| `01-product/product-rebaseline.md` | 产品重基线 |
| `01-product/business-architecture.md` | 业务架构 |
| `03-architecture/technical-architecture.md` | 技术架构 |
| `03-architecture/runtime-frontend-backend-mqtt-architecture.md` | Runtime 前后端与 MQTT 架构 |
| `02-roadmap/v0.1-runtime-release-gate.md` | V0.1 发布门禁 |
| `00-project/decision-log.md` | 项目决策日志 |

---

## 当前开发与 AI 协作入口

| 文档 | 用途 |
|---|---|
| `04-development/local-build-test-baseline.md` | 本地构建与 CTest 基线 |
| `04-development/ci-cost-and-trigger-strategy.md` | CI 成本与触发策略 |
| `../tests/README.md` | 测试文档 |
| `../AGENTS.md` | AI 统一入口 |
| `05-ai-project-os/README.md` | AI Project OS 目录索引与文件状态地图 |
| `05-ai-project-os/README_CN.md` | AI Project OS 目录索引中文入口 |
| `05-ai-project-os/agent-handoff-index.md` | AI Agent 接手索引 |
| `05-ai-project-os/huayan-agent-context-pack.md` | Agent Context Pack |
| `05-ai-project-os/po-worker-coordination-hard-gate.md` | PO / worker 协调交互硬门禁 |
| `05-ai-project-os/ai-project-os-core.md` | 工具无关的 AI Project OS 通用内核 |
| `05-ai-project-os/huayan-implementation-profile.md` | AI Project OS Core 的 Huayan 项目适配说明 |
| `05-ai-project-os/tool-adapter-policy.md` | 工具适配器与外部工具治理策略 |

---

## 迁移期提醒

以下旧目录在迁移期可能仍然存在，但不得作为当前入口或事实源：

```text
product/
design/
release/
developer/
architecture/
project-brain/
ai-governance/
epics/
records/
roles/
user/
02-architecture/
03-design/
06-epics/
07-audits/
08-records/
09-archive/
```

这些目录只作为迁移、归档或删除对象。当前事实源必须来自上方 canonical 目录、当前 GitHub Issue / PR 和根 README。

---

## Archive 规则

`archive/` 是只读历史资料。它可以用于追溯，但不能覆盖 canonical 文档，也不能被 worker 当作任务来源。
