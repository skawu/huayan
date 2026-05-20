# Huayan 文档中心

> 状态：canonical-draft
> 维护者：Project Owner
> 更新时间：2026-05-20
> 关联：#387

## 1. 文档中心定位

本目录是 Huayan 项目的唯一文档入口。

Huayan 的项目定位是：

> 面向工业现场与工程交付的模型驱动工业应用平台。

任何历史文档、旧 roadmap、旧 release、旧 PRD、旧设计交接、旧 SCADA 定义、旧队列说明，如果与当前定位或 canonical 文档冲突，均不得作为当前事实源。

## 2. 当前必读事实源

### 项目与产品

| 顺序 | 文档 | 用途 |
|---:|---|---|
| 1 | `../README.md` / `../README_CN.md` | 仓库入口 |
| 2 | `00-project/project-positioning.md` | 项目定位 |
| 3 | `01-product/product-rebaseline.md` | 产品重基线 |
| 4 | `01-product/business-architecture.md` | 业务架构 |

### 技术架构

| 顺序 | 文档 | 用途 |
|---:|---|---|
| 1 | `03-architecture/technical-architecture.md` | 技术架构总览 |
| 2 | `03-architecture/runtime-frontend-backend-mqtt-architecture.md` | Runtime 前端 / 后端 / 通信架构 |
| 3 | `03-architecture/project-document-model.md` | ProjectDocument 工程事实源模型 |

### Roadmap 与发布

| 顺序 | 文档 | 用途 |
|---:|---|---|
| 1 | `02-roadmap/v0.1-runtime-release-gate.md` | 当前 V0.1 Runtime release gate |
| 2 | `07-release/` | 后续 release 文档目标目录 |

### AI 协作

| 顺序 | 文档 | 用途 |
|---:|---|---|
| 1 | `../AGENTS.md` | AI 统一接手入口 |
| 2 | `05-ai-project-os/agent-handoff-index.md` | Agent 接手索引 |
| 3 | `05-ai-project-os/huayan-agent-context-pack.md` | 压缩上下文入口 |
| 4 | `05-ai-project-os/ai-development-standard.md` | AI 开发规范 |

## 3. Clean-room 文档治理规则

本轮 #387 不再做零散修补，而是执行 clean-room 重建。

必须优先阅读：

| 文档 | 用途 |
|---|---|
| `00-project/documentation-governance-standard.md` | 文档治理硬规范 |
| `00-project/documentation-target-tree.md` | 目标目录结构 |
| `00-project/documentation-migration-plan.md` | 迁移、归档、删除计划 |

## 4. 目录状态

当前 `docs/` 仍处于迁移期。以下目录是目标结构中的当前目录：

```text
00-project/
01-product/
02-roadmap/
03-architecture/
04-development/
05-ai-project-os/
06-design/
07-release/
archive/
```

以下目录属于待迁移或待归档目录，不能继续作为长期目录使用：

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
07-audits/
```

## 5. 文档执行原则

1. 当前事实源只允许来自 canonical 文档、main 分支、开放 Issue / PR 与 PO 代理最新裁决。
2. 历史文档必须迁入 `archive/` 或删除，不能留在当前目录误导 worker。
3. 中文 canonical 文档不得无规则中英文混写。
4. 新文档必须进入目标目录，禁止继续新增未编号目录。
5. 删除类任务必须单独 Issue、单独 PR、逐项说明删除原因。
6. 文档目录重构不得与 Runtime / Designer 代码修改混在同一 PR。

## 6. 对 worker 的要求

worker 只能按 #236 最新 Batch 指针和对应 Atomic Task 执行。

禁止：

- 从旧 roadmap 直接领取任务；
- 从历史 release 文档直接判断版本状态；
- 从旧 PRD / 设计交接直接扩大开发范围；
- 自行批量删除文档；
- 把聊天内容当作任务事实源。
