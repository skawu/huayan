# Huayan 部署架构

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Correction baseline: `architecture-terminology-correction.md`
> Service catalog: `backend-service-catalog.md`

## 1. 部署口径纠偏

本文件描述 Huayan 的部署形态，不用于统计 C++ 接口数量。

后续 Worker 必须区分以下概念：

- Designer：工程 IDE，不是后台服务。
- Runtime Frontend：运行态人机交互层，不直接访问设备、数据库、对象存储或协议驱动。
- Runtime Backend Services：后台业务执行能力域，可按 DeploymentProfile 以内嵌、多进程、容器或 Pod 运行。
- Adapter Services：外部工业数据接入能力，如 Modbus、MQTT、OPC UA、REST、CAN、Video。
- Infrastructure Services：MQTT Broker、NATS、PostgreSQL、TDengine、RustFS、K3S、日志与观测系统等运行依赖，不是 Huayan 业务服务。

`shared/core/services` 下的 C++ 文件不等于部署级后台服务，也不等于微服务数量。

## 2. 部署模式总览

Huayan 支持多种部署模式，由 DeploymentProfile 决定：

| 模式 | 适用场景 | Runtime Frontend | Runtime Backend Services | 通信方式 | 阶段建议 |
|------|----------|----------|---------|----------|----------|
| 单机 embedded-single-process | V0.1 本地验证兼容模式、小型演示 | 同一进程 | 同一进程内嵌模块 | 进程内调用 / 事件总线 | V0.1 / V0.2 |
| 本地多进程 local-multiprocess | 单机工程交付、服务边界验证 | 独立进程 | 本机独立进程 | IPC / Local API / MQTT / WebSocket | V0.2 / V0.3 |
| 本地容器 container-local | 产线级部署、可维护后台服务 | PC/Tablet/Mobile | 本地 Docker / Compose 容器 | Service network / MQTT / API | V0.3 / V1.x |
| 集群 k3s-multinode | 大型项目、高可用、多站点 | 多终端独立连接 | K3S 集群 Pod | MQTT / NATS / gRPC / API Gateway | V1.x / V2.x |
| 分布式 distributed-multinode | 多站点、多节点工业应用 | 多端、多站点 | 跨节点服务 | 消息总线 / 网关 / 服务网络 | V2.x+ |

服务能力域不自动等于进程、容器或 Pod 数量。DeploymentProfile 决定最终部署布局。

## 3. 单机模式：embedded-single-process

Designer 与 Runtime 可运行在同一台机器上。

```text
Designer (Engineering IDE)
  └─ 创建/编辑/校验 ProjectDocument + DeploymentProfile
        ↓
Runtime executable (Frontend + Embedded Backend in one process)
  ├─ Runtime Frontend (QML UI)
  ├─ Embedded Project / Tag / Binding / Action services
  ├─ Embedded Alarm / Trend / Diagnostics services
  └─ Embedded Adapter implementation or Mock / Static source
```

- 构建产物：`HyRuntime` 可执行文件，单进程启动。
- 数据流与事件流都在进程内完成。
- 适用于本地验证、演示、小型单站项目。
- 这是兼容实现，不代表目标架构已经放弃后台服务边界。
- 即使单进程运行，代码也必须按后台服务能力域设计职责边界。

## 4. 本地多进程模式：local-multiprocess

Runtime Frontend 与 Backend Services 在同一台机器上分离为多个进程。

```text
Runtime Frontend (PC / Kiosk / diagnostics UI)
  └─ QML UI + local communication client

        ↓ IPC / Local API / MQTT / WebSocket

Local Backend Processes
  ├─ Project / Tag / Binding / Action
  ├─ Alarm / Trend / History
  ├─ Auth / Audit / Diagnostics
  └─ Adapter / Protocol Gateway
```

- Frontend 不执行业务逻辑。
- Backend 进程可独立重启、诊断和日志采集。
- 该模式用于验证服务边界，不要求所有服务一开始全部拆成独立进程。

## 5. 本地容器模式：container-local

Backend Services 作为本地容器运行，Runtime Frontend 可以是桌面端、平板端、移动端或大屏端。

```text
Runtime Frontend(s)
        ↓ API / MQTT / WebSocket
Docker / Compose Host
  ├─ project-service / deployment-service
  ├─ tag-service / binding-service / action-service
  ├─ alarm-service / trend-service / history-service
  ├─ auth-service / audit-service / diagnostics-service
  ├─ asset-service
  └─ adapter / protocol-gateway services

Infrastructure
  ├─ MQTT Broker / NATS / API Gateway
  ├─ PostgreSQL
  ├─ TDengine
  └─ RustFS / local file storage
```

- Backend 可作为 Docker 容器运行。
- MQTT Broker / NATS / PostgreSQL / TDengine / RustFS 属于基础设施依赖，不是业务服务本身。
- 支持多个 Runtime Frontend 终端同时连接。

## 6. K3S 集群模式：k3s-multinode

Runtime Backend Services 以 Pod 形式在 K3S 集群中运行，多 Runtime Frontend 通过通信网关或 Broker 接入。

```text
                   ┌────────────────────────┐
                   │ Communication Gateway  │
                   │ MQTT / NATS / API      │
                   └───────────┬────────────┘
                               │
        ┌──────────────────────┼──────────────────────┐
        │                      │                      │
 ┌──────────────┐       ┌──────────────┐       ┌──────────────┐
 │ Frontend PC  │       │ Frontend Pad │       │ Mobile / Web │
 └──────────────┘       └──────────────┘       └──────────────┘

        K3S Cluster
 ┌─────────────────────────────────────────────────────────┐
 │ ┌────────────────┐ ┌────────────────┐ ┌──────────────┐ │
 │ │ Project/Deploy │ │ Tag/Binding    │ │ Action       │ │
 │ │ Services       │ │ Services       │ │ Service      │ │
 │ └────────────────┘ └────────────────┘ └──────────────┘ │
 │ ┌────────────────┐ ┌────────────────┐ ┌──────────────┐ │
 │ │ Alarm/Trend    │ │ History        │ │ Auth/Audit   │ │
 │ │ Services       │ │ Service        │ │ Services     │ │
 │ └────────────────┘ └────────────────┘ └──────────────┘ │
 │ ┌────────────────┐ ┌────────────────┐ ┌──────────────┐ │
 │ │ Diagnostics    │ │ Asset          │ │ Adapter      │ │
 │ │ Service        │ │ Service        │ │ Services     │ │
 │ └────────────────┘ └────────────────┘ └──────────────┘ │
 └─────────────────────────────────────────────────────────┘
```

- 各 Backend 服务可以作为独立 Pod，也可以按资源和现场复杂度合并部署。
- 服务间通信以 MQTT / NATS / gRPC / API 等协议连接，由 DeploymentProfile 决定。
- K3S 不内置 MQTT/NATS；Broker 或网关必须作为集群内服务或外部依赖显式部署。
- 适用于大型煤矿、电力、工厂等多站点监控。

## 7. 后台服务能力域与部署关系

完整服务说明见 `backend-service-catalog.md`。部署架构只定义服务如何运行，不重新定义业务职责。

| 服务能力域 | 单机 | 本地多进程 | 本地容器 | K3S | 说明 |
|---|---|---|---|---|---|
| Project Service | 内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 工程模型与模型快照 |
| Deployment Service / Runtime Orchestrator | 内嵌或暂缺 | 可独立 | 可容器化 | 可 Pod 化 | 部署 Profile、生命周期、节点状态 |
| Tag Service | 内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 实时值、质量码、时间戳、stale |
| Binding Service | 内嵌 | 可独立或与 Tag 合并 | 可容器化 | 可 Pod 化 | 绑定计算与前端属性更新 |
| Action Service | 内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 操作请求、校验、回执 |
| Alarm Service | 内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 报警规则与状态机 |
| Trend Service | 内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 实时趋势缓存与订阅 |
| History Service | 可选内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 历史归档与查询，依赖 TDengine / PostgreSQL |
| Adapter / Protocol Gateway Service | 内嵌或 Mock | 可独立 | 可容器化 | 可 Pod 化 | 工业协议与外部系统接入 |
| Auth / Permission Service | 可选内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 用户、角色、权限、操作授权 |
| Audit Service | 内嵌或文件日志 | 可独立 | 可容器化 | 可 Pod 化 | 审计与交付证据 |
| Diagnostics / Health Service | 内嵌 | 可独立 | 可容器化 | 可 Pod 化 | 健康、延迟、节点状态、诊断事件 |
| Asset / Resource Service | 本地文件 | 可独立 | 可容器化 | 可 Pod 化 | 工程资源、模板、附件、对象存储 |
| Message Broker / Communication Gateway | 不需要或可选 | 可选 | 基础设施容器 | 基础设施服务 | 通信基础设施，不是业务规则服务 |

## 8. 部署切换

部署模式通过 DeploymentProfile 切换，不通过业务代码硬编码：

```json
{
  "deployment": {
    "mode": "embedded-single-process | local-multiprocess | container-local | k3s-multinode | distributed-multinode",
    "communication": {
      "type": "in-process | ipc | mqtt | websocket | nats | grpc | hybrid",
      "broker": "tcp://192.168.1.100:1883"
    },
    "backend": {
      "image": "huayan/backend:0.1.0",
      "data_dir": "/var/huayan/data",
      "log_dir": "/var/huayan/logs"
    },
    "infrastructure": {
      "postgresql": "configured-by-profile",
      "tdengine": "configured-by-profile",
      "rustfs": "configured-by-profile"
    }
  }
}
```

## 9. 非目标

- V0.1 不做 K3S 集群功能实现。
- V0.1 不要求所有后台服务独立进程化。
- V0.1 不实现动态 Frontend-Backend 切换。
- 分离/集群模式所需的功能代码在 V0.2 之后分阶段实现。
- 当前 V0.1 的 Runtime 单进程架构保持不拆，但不得继续模糊后台服务能力边界。
- 不允许仅因目录名包含 `services` 就把 C++ 接口或内嵌实现称为微服务。

## 10. Worker 必读规则

涉及 Runtime、Backend、Adapter、DeploymentProfile、协议接入、数据存储或服务拆分的任务，Worker 必须先读取：

1. `architecture-terminology-correction.md`
2. `backend-service-catalog.md`
3. `technical-architecture.md`
4. `deployment-architecture.md`
5. `shared-service-contracts-boundary.md`

如果任务描述继续混用 Service Contract、Backend Service、Adapter Service 或 Infrastructure Service，Worker 必须先创建或要求补充架构纠偏 Issue，不能直接开发。
