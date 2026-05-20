# Huayan Technical Architecture

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #368

## 1. Positioning

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

The technical architecture must support model authoring, runtime verification, multi-terminal interaction, backend business services, deployment profiles, diagnostics, delivery evidence, and future distributed runtime nodes.

Core decision confirmed by Project Owner:

```text
ProjectDocument = engineering fact source
Designer = engineering IDE for offline modeling and online commissioning
Runtime Frontend = user interaction layer, not limited to PC desktop
Runtime Backend Services = business execution layer
Communication Boundary = optional and profile-dependent, MQTT is one candidate
Deployment Profile = single-machine, multi-process, container or K3S-oriented deployment plan
AI = engineering and diagnostic assistant, not runtime control authority
```

## 2. Target Architecture

```text
Designer / AI Draft Tools
        ↓
ProjectDocument / ProjectModel / ProjectValidator
        ↓
DeploymentProfile / RuntimePackage
        ↓
Runtime Frontend(s)
        ↔ Communication Boundary
        ↔ Runtime Backend Services
        ↔ Data Access / Adapter Services
        ↔ Diagnostics / Audit / Delivery Services
```

The current V0.1 Runtime may remain local and compact. The target architecture defines service boundaries early so future refactoring can be staged.

## 3. Architecture Layers

| Layer | Responsibility |
|---|---|
| Engineering Model | ProjectDocument, schema, validation and model versioning |
| Engineering IDE | Designer for offline modeling, online commissioning, service configuration and deployment operation |
| Runtime Frontends | PC desktop UI, tablet app, mobile app, kiosk view and diagnostics UI |
| Runtime Backend Core | tag, binding, action, alarm, trend, history, audit and diagnostic services |
| Communication Boundary | local API, IPC, MQTT or other reviewed communication method between frontends and backend services |
| Data Access | protocol adapters, mock/static data and future external service bridges |
| Deployment Profile | single-process, local multiprocess, container and multi-node deployment description |
| Container Runtime | backend services may be containerized; K3S is a candidate for multi-node deployment |
| AI Engineering and Analysis | model draft generation, validation support, runtime/historical data analysis and diagnostic support |
| Governance | validation, release gate, dependency review, security policy and delivery records |

## 4. ProjectDocument Rules

ProjectDocument remains the single engineering fact source.

- Designer edits ProjectDocument.
- Designer may also edit deployment profile and backend service configuration.
- AI produces modelDraft or analysis result, not hidden project changes.
- modelDraft must be applied to a project copy, validated, previewed as diff, then confirmed.
- Runtime loads ProjectDocument and deployment profile into runtime state.
- Runtime frontends render model-derived pages and components.
- Backend services own running data, service state, diagnostics and execution boundaries.
- External data values are runtime state, not engineering fact.
- Service configuration should be represented by ProjectDocument extension, deployment profile or controlled service config.


## 6. Deployment Architecture

### 部署拓扑

```text
单机模式 (V0.1):
  ┌─────────────────────────────┐
  │ Designer (IDE)              │
  └──────┬──────────────────────┘
         │ ProjectDocument (.hy)
         ↓
  ┌─────────────────────────────┐
  │ Runtime (Frontend+Backend)  │
  │  ├─ QML UI                  │
  │  ├─ TagService              │
  │  ├─ BindingEngine           │
  │  ├─ ActionExecutor          │
  │  └─ ProtocolAdapter         │
  └─────────────────────────────┘

分离模式:
  ┌──────────┐    MQTT     ┌──────────────────┐
  │ Frontend │ ←─────────→ │ Backend Services │
  │ (QML UI) │   WebSocket │  ├─ TagService   │
  └──────────┘             │  ├─ BindingEngine │
                           │  ├─ ActionExecutor│
                           │  ├─ ProtocolAdapter│
                           │  └─ 可容器化      │
                           └──────────────────┘

K3S 集群模式:
  ┌──────────┐             ┌──────────────────────┐
  │ Frontend │──MQTT──→    │ K3S Cluster          │
  │ (PC/Tab) │             │  ├─ TagService Pod   │
  ├──────────┤             │  ├─ BindingEngine Pod │
  │ Frontend │──MQTT──→    │  ├─ ActionExecutor   │
  │ (Mobile) │             │  ├─ ProtocolAdapter  │
  └──────────┘             │  └─ 容器化 Backend   │
                           └──────────────────────┘
```

### 容器化策略

- Runtime Backend Services 可容器化（Docker image）。
- 单机模式 Frontend + Backend 同一进程，不引入容器开销。
- 分离模式下 Backend 作为独立服务进程或容器运行。
- K3S 模式下 Backend 服务分拆为多个 Pod，通过 K3S 内置 MQTT/NATS 通信。

### 部署配置

部署模式由配置文件决定，不通过修改代码切换。描述文件包含：
- 部署模式（single / separated / k3s）
- MQTT Broker 地址（分离/集群模式必需）
- 容器镜像标签（容器化模式）
- 存储与数据目录映射


## 5. Designer Architecture Role

Designer is an industrial application engineering IDE.

It must eventually support two modes:

| Mode | Responsibility |
|---|---|
| Offline engineering | create project, edit model, configure pages/tags/actions/alarms/trends, validate model, generate package |
| Online commissioning | connect to runtime backend, observe live values/status, update backend configuration, deploy application, inspect diagnostics |

Designer is not Runtime frontend. It may connect to Runtime Backend for commissioning and deployment, but it does not replace runtime user interaction clients.

Designer should eventually support:

- ProjectDocument editing,
- industry template instantiation,
- deployment profile editing,
- backend service configuration,
- local simulation and online commissioning,
- application deployment to prepared runtime environment,
- K3S-oriented deployment assistance when the environment is ready,
- AI engineering assistant workflow.

## 6. Runtime Frontend

Runtime frontend is the user interaction layer.

It may be:

- PC desktop application,
- tablet application,
- mobile application,
- kiosk display,
- diagnostics console.

Responsibilities:

- load runtime package or connect to backend model snapshot,
- render pages and components,
- display values, quality, alarms, trends and diagnostics,
- collect user interaction,
- send action requests to backend services,
- show acknowledgement, result or error state.

Runtime frontend should not own protocol access, storage access or business execution rules.

## 7. Runtime Backend Services

Backend services own business implementation. They may run on the same machine, another machine or a server. In longer-term deployment, backend services should generally be containerized.

Target service groups:

| Service | Responsibility |
|---|---|
| ProjectService | load and expose model snapshot |
| TagService | current values, quality and timestamp |
| BindingService | model-to-frontend binding updates |
| ActionService | action request, validation, routing and acknowledgement |
| AlarmService | alarm rule evaluation and state |
| TrendService | recent trend data and sampling |
| HistoryService | historical data boundary |
| AdapterService | controlled external data access |
| DiagnosticsService | health, logs and service readiness |
| AuditService | operation and delivery evidence records |
| DeploymentService | deployment status, service lifecycle and profile execution |

Services may be in-process in early versions and separated later by deployment profile.

## 8. DataFlow and EventFlow

### DataFlow

```text
Mock / Static / Adapter Source
    → AdapterService or DataSourceProvider
    → TagService
    → BindingService or message boundary
    → Runtime frontend property update
```

DataFlow must handle value, quality, timestamp and stale-data semantics explicitly.

### EventFlow

```text
Runtime frontend event
    → action request
    → ActionService
    → validation / routing
    → tag write, page switch, service request or log
    → acknowledgement / error / diagnostic / audit record
```

EventFlow must include acknowledgement and failure behavior. A frontend request is not equal to successful backend execution.

## 9. Communication Boundary

MQTT is an important candidate, but it is not the only communication option.

Communication boundary choices should be deployment-profile dependent:

| Deployment profile | Candidate communication method |
|---|---|
| embedded-single-process | direct call or in-process event bus |
| local-multiprocess | local IPC, local API, MQTT or hybrid |
| container-local | service network, MQTT or local API |
| distributed-multinode | MQTT, message broker or other reviewed service communication mechanism |
| mobile/tablet frontend | network API, MQTT gateway or app-specific bridge |

MQTT adoption requires technical evaluation for:

- data real-time behavior,
- stale data handling,
- retained message policy,
- offline/reconnect behavior,
- command acknowledgement,
- service-to-service communication,
- security and permission boundary,
- client/broker license and deployment cost.

## 10. Deployment Profiles

| Profile | Description | Target stage |
|---|---|---|
| embedded-single-process | frontend and backend in one process or tightly coupled local modules | V0.1 / V0.2 |
| local-multiprocess | frontend, backend and adapters on one machine | V0.2 / V0.3 |
| container-local | backend services run as local containers | V0.3 / V1.x |
| k3s-multinode | backend services run on a prepared K3S environment | V1.x / V2.x |
| distributed-multinode | frontends, backends and adapters across machines | V2.x+ |
| headless-runtime-node | backend services without frontend | V2.x+ |
| engineering-simulation | mock/static data and replay for validation | V0.1+ |

## 11. AI Boundary

AI must not participate directly in runtime control.

Allowed AI roles:

- engineering model draft generation,
- point list and tag suggestion,
- binding/action/alarm draft suggestion,
- project review and documentation,
- runtime condition analysis,
- historical data analysis,
- diagnostic explanation,
- domain knowledge accumulation for a specific project,
- sensor-like analysis result exposed through controlled data boundary.

Not allowed:

- direct command execution,
- bypassing ActionService,
- bypassing model validation,
- modifying runtime control state without human-approved model or service boundary,
- storing unreviewed secrets or private data in model/API prompts.

AI analysis result may become a data input for business judgment, similar to a sensor result, but the final business behavior must still go through model/service rules.

## 12. Migration Strategy

| Stage | Goal |
|---|---|
| Stage 0 | keep V0.1 minimal trusted Runtime loop |
| Stage 1 | define service contracts and deployment profile schema |
| Stage 2 | separate Designer offline/online responsibilities |
| Stage 3 | introduce local backend boundary and diagnostics |
| Stage 4 | evaluate communication options, including MQTT |
| Stage 5 | prototype local multiprocess or container-local runtime |
| Stage 6 | introduce K3S-oriented deployment assistance |
| Stage 7 | support multi-node runtime profile |

## 13. Risks and Mitigation

| Risk | Mitigation |
|---|---|
| Over-splitting services too early | keep V0.1 compact and profile-based |
| MQTT treated as mandatory before evaluation | keep communication boundary optional and reviewable |
| UI retaining business rules | move execution gradually into backend services |
| Online configuration causing unsafe changes | require validation, audit and rollback path |
| K3S complexity increasing delivery burden | Designer should simplify deployment only after environment assumptions are defined |
| AI crossing into runtime control | keep AI as advisory/analysis/sensor-like input only |
| Missing stale-data semantics | define quality, timestamp and stale handling in DataFlow contracts |

## 14. Relationship with V0.1

This architecture does not require V0.1 to become distributed or containerized.

V0.1 remains focused on:

- ProjectDocument loading,
- DataFlow and EventFlow minimal loop,
- mock/static data validation,
- diagnostics and local tests,
- Runtime minimal demo.

## 15. Follow-up Issue Candidates

1. Designer offline/online architecture specification.
2. Runtime service boundary specification.
3. Runtime deployment profile specification.
4. Communication boundary evaluation: local IPC / API / MQTT.
5. Data stale handling and quality semantics specification.
6. Local multiprocess runtime spike.
7. Container/K3S deployment profile design.
8. Adapter service isolation design.
9. Diagnostics and heartbeat contract.
10. AI runtime analysis and sensor-like data boundary.

## 16. Conclusion

The preferred technical direction is a separated engineering IDE, multi-terminal runtime frontend, service-oriented backend, and profile-based deployment architecture.

MQTT is a strong candidate for runtime communication, but it must remain an evaluated option rather than an assumed mandatory default. Implementation must be staged and must not rewrite V0.1 prematurely.
