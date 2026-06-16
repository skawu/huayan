# Huayan 架构目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Pair: docs/03-architecture/README.md
> Issue: #451, #687, #713, #714

本目录是 Huayan 当前技术架构、模型、Runtime 边界、Designer 边界、部署结构、后台服务能力域、仓库目录结构治理、资源边界治理和 shared service 边界治理文档的统一入口。

## 服务对象

- 维护 Huayan canonical 技术结构的架构师。
- 在修改 Runtime、Designer、共享模型、服务、适配器、资源或仓库结构前需要先确认实现边界的开发者。
- 必须将实现任务锚定到当前架构基线的 AI worker。

## 目录职责

- 保存当前技术架构与 ProjectDocument 模型事实源。
- 说明 Runtime Frontend、Runtime Backend Services、Designer、协议、部署、embedded backend、仓库目录结构、资源和 shared service 边界。
- 明确 Service Contract、Backend Service、Adapter Service、Infrastructure Service 的术语边界。
- 将架构决策与产品规划、开发流程和发布证据分离。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `architecture-terminology-correction.md` | 技术架构术语纠偏基线，防止把 C++ 接口、内嵌实现、后台服务和微服务混用。 |
| `backend-service-catalog.md` | Runtime Backend Services / Adapter Services / Platform Backend Services 服务能力域清单。 |
| `technical-architecture.md` | 顶层技术架构基线。 |
| `project-document-model.md` | ProjectDocument 结构与模型边界。 |
| `runtime-frontend-backend-mqtt-architecture.md` | Runtime 前后端与通信架构。 |
| `deployment-architecture.md` | 部署边界与当前部署模型。 |
| `repository-structure-governance.md` | 仓库目录事实源、目标结构、命名边界、shared / 资源 / 工具目录治理基线。 |
| `resources-qrc-inventory.md` | `resources.qrc` 清单、资源分组策略与后续 qrc 拆分顺序。 |
| `shared-service-contracts-boundary.md` | `shared/core/services` 分类、service contracts 边界与分阶段迁移顺序。 |

## Worker 必读提醒

涉及 Runtime、Backend、Adapter、DeploymentProfile、协议接入、数据存储或服务拆分的任务，Worker 必须先读取：

1. `architecture-terminology-correction.md`
2. `backend-service-catalog.md`
3. `technical-architecture.md`
4. `deployment-architecture.md`
5. `shared-service-contracts-boundary.md`

## 不应放入本目录的内容

- 产品需求或路线图优先级内容。
- 应属于 `../04-development/` 的构建、CI 或验证流程规则。
- 历史架构草稿，这类内容后续应进入 `../archive/`。

## 与旧目录的迁移关系

- `docs/03-architecture/` 是当前架构与模型文档的目标目录。
- `docs/architecture/`、`docs/02-architecture/` 等旧目录仍属于迁移债务，不能继续作为并列入口。
- 本任务不迁移旧架构文件，只补齐目标入口。

## Archive 提醒

- 已归档的架构材料只用于追溯，不能覆盖本目录中的当前 canonical 架构。
- superseded 的架构文档应由后续 Atomic Task 迁入 `../archive/`。
