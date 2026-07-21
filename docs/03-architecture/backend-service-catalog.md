# Huayan Runtime Backend Services 服务清单

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Related: `architecture-terminology-correction.md`, `technical-architecture.md`, `deployment-architecture.md`

## 1. 文件定位

本文定义 Huayan 在模型驱动工业应用平台定位下，除 Designer 与 Runtime Frontend 之外的后台服务能力域。

本文中的“服务”指 Runtime Backend Service、Adapter Service 或 Platform Backend Service，不指 `shared/core/services` 中的 C++ 接口头文件，也不等同于当前进程数量。

早期版本允许这些服务以内嵌模块形式运行在单进程 Runtime 中；后续根据 DeploymentProfile 逐步演进为本地多进程、本地容器或 K3S Pod。

## 2. 服务拆分原则

1. 服务能力域先于进程拆分。
2. V0.1 / V0.2 可以内嵌实现，但接口、数据模型和职责边界必须按目标服务设计。
3. Runtime Frontend 不直接访问设备协议、数据库、对象存储或外部基础设施。
4. Adapter Service 负责外部工业数据接入，不承载 UI 逻辑。
5. Infrastructure Service 是运行依赖，不是 Huayan 业务服务。
6. 独立服务的语言选择必须服从许可证、可离线部署、ARM64 可用性、工业现场可维护性和团队技术栈。

## 3. 目标后台服务总表

| 服务名称 | 中文说明 | 职责边界 | 建议开发语言 | 主要依赖关系 |
|---|---|---|---|---|
| Project Service | 工程模型服务 | 加载、校验、版本化并暴露 ProjectDocument / ProjectModel 快照；负责运行包可用模型视图；不负责实时采集、设备读写和 UI 渲染。 | C++20 / Qt Core；后续可提供 Go API wrapper | 依赖 ProjectDocument schema、ProjectValidator、文件系统或 PostgreSQL；被 Designer、Runtime Frontend、Binding Service、Action Service、Alarm Service、Deployment Service 读取 |
| Deployment Service / Runtime Orchestrator | 部署与运行编排服务 | 管理 DeploymentProfile、运行实例、服务生命周期、启动参数、节点状态和版本信息；不执行业务动作、不直接采集点位。 | Go 优先；单机内嵌阶段可 C++20 / Qt Core | 依赖 Project Service、Diagnostics Service、Audit Service、Docker / Compose / systemd / K3S；被 Designer 在线部署与运维界面调用 |
| Tag Service | 点位服务 | 维护点位当前值、质量码、时间戳、stale 状态、实时缓存和订阅发布；不直接实现具体协议驱动，不做 UI 绑定表达式。 | C++20 / Qt Core 优先 | 上游依赖 Adapter / Protocol Gateway、Simulation Source；下游被 Binding Service、Alarm Service、Trend Service、History Service、Runtime Frontend 订阅 |
| Binding Service | 绑定服务 | 执行 Tag 到 Runtime Frontend 属性的绑定计算、表达式转换、刷新节流、质量策略和 fallback；不持久化历史、不直接读写设备。 | C++20 / Qt Core 优先 | 依赖 Project Service 的绑定模型和 Tag Service 的实时数据；向 Runtime Frontend 或通信边界发布属性更新 |
| Action Service | 动作服务 | 接收 Runtime Frontend 操作请求，执行权限校验、互锁校验、动作编排、写点路由、确认与回执；不允许 Frontend 绕过该服务直接写设备。 | C++20 / Qt Core 优先 | 依赖 Project Service、Auth Service、Tag Service、Adapter / Protocol Gateway、Audit Service、Diagnostics Service；向 Runtime Frontend 返回 ack/error |
| Alarm Service | 报警服务 | 负责报警规则计算、状态机、确认、抑制、恢复、联动触发和报警状态发布；不负责长期历史归档。 | C++20 / Qt Core 优先 | 依赖 Project Service 的报警规则、Tag Service 的实时值、Action Service 的联动边界、Audit Service；向 Runtime Frontend、History Service、Diagnostics Service 发布事件 |
| Trend Service | 实时趋势服务 | 负责短周期采样、实时趋势缓存、趋势订阅、降采样预处理；不承担长期归档库管理。 | C++20 / Qt Core 优先 | 依赖 Tag Service；向 Runtime Frontend 提供实时趋势数据；可向 History Service 推送采样数据 |
| History Service | 历史数据服务 | 负责历史数据归档、查询边界、时间范围检索、降采样查询和时序库访问；不直接参与 UI 刷新和动作执行。 | Go 或 C++20；时序写入高频场景优先 C++20 | 依赖 Tag Service / Trend Service、TDengine、PostgreSQL；被 Runtime Frontend、Designer 在线诊断、AI 分析边界查询 |
| Adapter / Protocol Gateway Service | 协议网关服务 | 负责 Modbus、MQTT、OPC UA、REST、CAN、Video 等外部数据源接入、连接状态、协议读写、地址映射和设备通信隔离；不做业务规则和 UI 渲染。 | C++20 优先；具体适配器可按协议选 C++/Go | 依赖协议库、设备网络、配置模型、Diagnostics Service；向 Tag Service 上报数据，接受 Action Service 的受控写入请求 |
| Auth / Permission Service | 认证与权限服务 | 负责用户、角色、权限、会话、操作授权和安全边界；不保存业务点位和历史数据。 | Go 优先；本地单机可 C++20 内嵌 | 依赖 PostgreSQL 或本地安全存储；被 Designer、Runtime Frontend、Action Service、Audit Service 调用 |
| Audit Service | 审计服务 | 记录用户操作、动作执行、配置变更、服务事件、部署证据和交付追溯；不替代普通运行日志。 | Go 优先；嵌入式阶段可 C++20 | 依赖 Auth Service、Action Service、Deployment Service、PostgreSQL / 文件日志；被 Designer、Diagnostics Service、发布流程查询 |
| Diagnostics / Health Service | 诊断与健康服务 | 汇总服务健康、连接状态、点位延迟、队列积压、协议错误、节点状态、告警诊断和可观测性事件；不直接修改业务状态。 | Go 优先；本地内嵌可 C++20 | 依赖所有 Backend / Adapter 服务的 health endpoint 或事件；向 Designer、Runtime Frontend、Deployment Service 提供状态 |
| Asset / Resource Service | 资源服务 | 管理图片、图标、视频资源、工程附件、模板资源、发布包资源和对象存储边界；不管理实时点位与控制动作。 | Go 优先 | 依赖 RustFS / 本地文件系统 / PostgreSQL metadata；被 Designer、Project Service、Runtime Frontend、Deployment Service 调用 |
| Message Broker / Communication Gateway | 消息通信网关 | 统一承载 Frontend 与 Backend、服务与服务之间的 MQTT/WebSocket/NATS/gRPC 网关策略；这是通信基础设施适配层，不承载业务规则。 | 采用成熟开源 Broker；网关适配可 Go | 依赖 MQTT Broker / NATS / WebSocket / gRPC；被 Runtime Frontend、Backend Services、Diagnostics Service 使用 |

## 4. 当前阶段优先级

| 阶段 | 优先服务 | 说明 |
|---|---|---|
| V0.1 / V0.2 | Project、Tag、Binding、Action、Alarm、Trend、Adapter、Diagnostics | 可以保持单进程内嵌，但必须按服务边界组织代码和接口。 |
| V0.3 / V1.x | History、Auth、Audit、Deployment、Asset、Communication Gateway | 逐步进入本地多进程或容器化验证。 |
| V1.x / V2.x | 服务拆分、服务注册、K3S Pod、跨节点通信、统一观测 | 按现场规模和部署 Profile 决定，不默认强推 K3S。 |

## 5. 语言选择原则

- 实时数据、绑定、动作、报警、协议适配优先 C++20 / Qt Core，便于复用现有领域模型、Qt 事件循环和工业运行时逻辑。
- 认证、审计、部署、资源、诊断和平台 API 优先 Go，便于独立服务、容器化、HTTP/gRPC API、部署运维和 ARM64 交付。
- Runtime Frontend 使用 Qt 6 / QML / Qt Quick，但不得承载后台业务规则。
- 不允许为了微服务形式而过早拆散 V0.1 最小闭环。
- 不允许引入 GPL-only、Commercial-only 或许可证不可控依赖。

## 6. 与当前代码的关系

当前仓库中的 `shared/core/services` 只能视为历史阶段的代码级接口、内嵌实现和适配器混合目录，不能代表本文定义的后台服务架构。

后续迁移应遵循：

```text
shared/core/services/*
    → core/services/contracts/
    → runtime/embedded/
    → runtime/bootstrap/
    → adapters/protocol/
    → services/*
```

任何 Worker 在领取涉及后台服务、协议、Runtime 核心或部署架构的任务前，必须同时阅读：

1. `architecture-terminology-correction.md`
2. `backend-service-catalog.md`
3. `technical-architecture.md`
4. `deployment-architecture.md`
5. `shared-service-contracts-boundary.md`
