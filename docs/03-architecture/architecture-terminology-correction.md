# Huayan 技术架构术语纠偏基线

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16

## 1. 背景

本文件用于及时纠正 Huayan 技术架构讨论中的术语混用问题，避免后续开发继续将代码接口、进程内模块、后台服务和微服务混为一谈。

Huayan 的上位定义是模型驱动工业应用平台。SCADA/HMI 只是 Huayan 的一种运行展示、监控交互和工程交付形态，不能作为技术架构的上位边界。

## 2. 立即纠偏结论

后续讨论、Issue、PR、架构文档和代码目录治理必须区分以下概念：

| 概念 | 正确定义 | 禁止误用 |
|---|---|---|
| Designer | 工程 IDE，负责建模、配置、校验、调试、发布 | 不得称为后台服务或 Runtime Frontend |
| Runtime Frontend | 运行态人机交互层，负责显示、交互和操作请求 | 不得直接访问设备、协议、数据库或执行业务规则 |
| Runtime Backend Services | 后台业务执行层，可按部署 Profile 以内嵌、多进程、容器或 Pod 运行 | 不得等同于 C++ 接口头文件 |
| Service Contract | 代码级接口契约，例如 C++ interface、DTO、schema | 不得直接称为微服务 |
| Embedded Runtime Implementation | 单进程模式下内嵌的后台实现 | 不得冒充已经独立部署的服务 |
| Adapter Service | 外部数据和工业协议接入服务，如 Modbus、MQTT、OPC UA、REST、CAN、Video | 不得由 Runtime Frontend 直接承载 |
| Infrastructure Service | MQTT Broker、PostgreSQL、TDengine、RustFS、K3S、日志系统等基础设施 | 不得混入 Huayan 业务服务列表 |
| Microservice | 可独立部署、可观测、可配置、可生命周期管理的后台服务单元 | 不得把 shared/core/services 下的接口直接称为微服务 |

## 3. 正确架构主线

Huayan 技术架构主线应统一为：

```text
ProjectDocument
    ↓
Designer 工程建模 / 在线调试 / 发布
    ↓
RuntimePackage + DeploymentProfile
    ↓
Runtime Frontend(s)
    ↓
Communication Boundary
    ↓
Runtime Backend Services
    ↓
Adapter Services
    ↓
Data / Asset / Message Infrastructure
```

## 4. 目标后台服务能力域

以下为 Huayan 作为模型驱动工业应用平台的目标后台服务能力域。早期版本可以进程内内嵌实现，后续按部署 Profile 逐步拆分为多进程、容器或 K3S Pod。

| 服务能力域 | 职责 |
|---|---|
| Project Service | 加载、校验、暴露 ProjectDocument / 模型快照 |
| Runtime Orchestrator / Deployment Service | Runtime 实例、部署 Profile、服务生命周期、运行状态 |
| Tag Service | 点位当前值、质量码、时间戳、stale 状态、实时缓存 |
| Binding Service | 模型绑定计算、Tag 到前端属性映射、刷新策略、质量策略 |
| Action Service | 操作请求、权限校验、动作路由、执行回执、失败反馈 |
| Alarm Service | 报警规则、报警状态机、确认、抑制、联动 |
| Trend Service | 实时趋势采样、短周期缓存、趋势订阅 |
| History Service | 历史数据归档、查询边界、降采样、时序数据访问 |
| Adapter / Protocol Gateway Service | Modbus、MQTT、OPC UA、REST、CAN、Video 等外部接入 |
| Auth / Permission Service | 用户、角色、权限、操作授权 |
| Audit Service | 操作审计、服务事件、交付证据、追溯记录 |
| Diagnostics / Health Service | 服务健康、连接状态、数据延迟、节点状态、诊断事件 |
| Asset / Resource Service | 图片、图标、视频资源、工程附件、对象存储边界 |

## 5. 代码目录纠偏原则

当前 `shared/core/services` 不能继续作为平台级“服务”概念的事实源。后续治理应逐步拆分为：

```text
core/services/contracts/              # 代码级接口契约，不等于微服务
core/domain/                 # ProjectDocument、Tag、Action、Alarm 等领域模型
runtime/embedded/            # 单进程内嵌 Runtime Backend 实现
runtime/bootstrap/           # Runtime 装配、启动、生命周期
runtime/bridge/              # 前后端通信桥
services/                    # 可独立部署的后台服务
adapters/protocol/           # 协议适配器契约与实现
infrastructure/              # 数据库、消息、对象存储、观测性适配
shared/sdk/                  # 前后端共享 SDK、DTO、schema
```

## 6. 部署 Profile 解释

| Profile | 架构含义 | 阶段建议 |
|---|---|---|
| embedded-single-process | Runtime Frontend 与 Backend 实现同进程，后台服务为内嵌模块 | V0.1 / V0.2 |
| local-multiprocess | Frontend、Backend、Adapter 在同机多进程运行 | V0.2 / V0.3 |
| container-local | 后台服务以本地容器运行 | V0.3 / V1.x |
| k3s-multinode | 后台服务以 Pod 运行于已准备好的 K3S 环境 | V1.x / V2.x |
| distributed-multinode | 多前端、多后端、多节点分布式运行 | V2.x+ |

## 7. 禁止事项

- 禁止再用 `service` 这个词时不说明是 `Service Contract`、`Backend Service`、`Adapter Service` 还是 `Infrastructure Service`。
- 禁止把 `shared/core/services` 下的 C++ 接口数量当成 Huayan 后台服务数量。
- 禁止把 Designer 归入 Runtime Frontend。
- 禁止让 Runtime Frontend 直接读写设备、协议、数据库或对象存储。
- 禁止在未定义 DeploymentProfile 和通信边界前宣称已实现微服务架构。
- 禁止把 MQTT、NATS、PostgreSQL、TDengine、RustFS 等基础设施混称为 Huayan 业务服务。

## 8. 后续必做治理任务

1. 在 `technical-architecture.md` 中引用本纠偏基线。
2. 在 `deployment-architecture.md` 中补充“服务能力域不等于当前进程数量”的说明。
3. 在 `shared-service-contracts-boundary.md` 中明确 `shared/core/services` 只代表历史代码目录，不代表平台服务架构。
4. 新增或更新仓库目录治理文档，明确 `core/contracts`、`runtime/embedded`、`services`、`adapters` 的目标迁移方向。
5. 新建 Atomic Task 拆解服务边界治理，不允许在同一个 PR 中大规模移动代码和修改架构文档。

## 9. 本文件定位

本文件是 Huayan 技术架构术语纠偏基线。后续若 `technical-architecture.md`、`runtime-frontend-backend-mqtt-architecture.md`、`deployment-architecture.md` 或 `shared-service-contracts-boundary.md` 与本文件冲突，应优先提交架构治理 PR 统一口径，而不是在实现中各自解释。
