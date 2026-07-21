> ⚠️ **Reconciliation notice (2026-07-21).** This document is under reconciliation against the ratified ADRs in `architecture-blueprint/ADR-INDEX.md` (the authoritative decision registry):
> - Its NATS / gRPC communication options conflict with **ADR-008** (event bus = lightweight Domain/Application events, NOT Kafka/RabbitMQ/NATS).
> - Its `./data` and `/tmp` path references conflict with **ADR-011** (unified data dir `/userdata/huayan/`; never `/tmp`, `/home`, `./data`, or project dir).
> - Its framing of `shared/core/services` as the service-architecture reference conflicts with the canonical DDD + Clean layering (ADR-001) and `src/*` being the business core.
> The authoritative technical architecture entry remains `docs/architecture/technical-architecture.md` (per `AGENTS.md`). Treat the ADR registry as source of truth.

# Huayan Technical Architecture

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-06-16
> Issue: #368
> Correction baseline: `architecture-terminology-correction.md`
> Service catalog: `backend-service-catalog.md`

## 1. Positioning

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

SCADA/HMI is only one delivery and runtime interaction form of Huayan. It must not be used as the upper-level technical boundary.

The technical architecture must support model authoring, runtime verification, multi-terminal interaction, backend business services, deployment profiles, diagnostics, delivery evidence, and future distributed runtime nodes.

Core decision confirmed by Project Owner:

```text
ProjectDocument = engineering fact source
Designer = engineering IDE for offline modeling, online commissioning and deployment operation
Runtime Frontend = user interaction layer, not limited to PC desktop
Runtime Backend Services = business execution layer
Adapter Services = controlled industrial data access layer
Communication Boundary = optional and profile-dependent; MQTT is one candidate, not a mandatory default
Deployment Profile = single-process, local multiprocess, container or K3S-oriented deployment plan
AI = engineering and diagnostic assistant, not runtime control authority
```

## 2. Mandatory terminology correction

All architecture discussion, Issue, PR, implementation task and Worker handoff must follow `architecture-terminology-correction.md`.

The following terms must not be mixed:

| Term | Correct meaning | Forbidden misuse |
|---|---|---|
| Designer | Engineering IDE | Do not call it a backend service or Runtime Frontend. |
| Runtime Frontend | Runtime human interaction layer | Do not let it access protocols, devices, databases or object storage directly. |
| Runtime Backend Services | Backend business execution capability domains | Do not equate them with C++ interface files under `shared/core/services`. |
| Service Contract | Code-level interface / DTO / schema | Do not call it a microservice. |
| Embedded Runtime Implementation | Single-process backend implementation | Do not claim it is already an independently deployed service. |
| Adapter Service | Controlled external industrial data access service | Do not put UI logic or business rules inside it. |
| Infrastructure Service | Broker, database, time-series DB, object storage, K3S, observability | Do not mix it into Huayan business service list. |
| Microservice | Independently deployable, observable and configurable backend service unit | Do not count header files as microservices. |

`shared/core/services` is a historical code directory that currently mixes contracts, embedded implementations, factories, bridges and adapters. It is not the source of truth for platform service architecture.

## 3. Target Architecture

```text
ProjectDocument
    ↓
Designer / AI Draft Tools
    ↓
ProjectModel / ProjectValidator
    ↓
RuntimePackage + DeploymentProfile
    ↓
Runtime Frontend(s)
    ↔ Communication Boundary
    ↔ Runtime Backend Services
    ↔ Adapter Services
    ↔ Data / Asset / Message Infrastructure
```

The current V0.1 Runtime may remain local and compact. The target architecture defines service capability boundaries early so future refactoring can be staged without forcing premature microservice splitting.

## 4. Architecture Layers

| Layer | Responsibility |
|---|---|
| Engineering Model | ProjectDocument, schema, validation and model versioning |
| Engineering IDE | Designer for offline modeling, online commissioning, service configuration and deployment operation |
| Runtime Frontends | PC desktop UI, tablet app, mobile app, kiosk view and diagnostics UI |
| Communication Boundary | in-process call, local IPC, local API, MQTT, WebSocket, NATS, gRPC or hybrid method selected by DeploymentProfile |
| Runtime Backend Services | project, deployment, tag, binding, action, alarm, trend, history, auth, audit, diagnostics and asset service capability domains |
| Adapter Services | protocol adapters, mock/static data, Modbus, MQTT, OPC UA, REST, CAN, Video and future external service bridges |
| Data / Asset / Message Infrastructure | PostgreSQL, TDengine, RustFS, MQTT Broker, NATS, local file system, logging and observability |
| Deployment Profile | single-process, local multiprocess, container-local, K3S and multi-node deployment description |
| AI Engineering and Analysis | model draft generation, validation support, runtime/historical data analysis and diagnostic support |
| Governance | validation, release gate, dependency review, security policy and delivery records |

## 5. ProjectDocument Rules

ProjectDocument remains the single engineering fact source.

- Designer edits ProjectDocument.
- Designer may also edit DeploymentProfile and controlled backend service configuration.
- AI produces modelDraft or analysis result, not hidden project changes.
- modelDraft must be applied to a project copy, validated, previewed as diff, then confirmed.
- Runtime loads ProjectDocument and DeploymentProfile into runtime state.
- Runtime Frontends render model-derived pages and components.
- Runtime Backend Services own running data, service state, diagnostics and execution boundaries.
- External data values are runtime state, not engineering fact.
- Service configuration should be represented by ProjectDocument extension, DeploymentProfile or controlled service config.

## 6. Designer Architecture Role

Designer is an industrial application engineering IDE.

| Mode | Responsibility |
|---|---|
| Offline engineering | create project, edit model, configure pages/tags/actions/alarms/trends, validate model, generate package |
| Online commissioning | connect to runtime backend, observe live values/status, update controlled backend configuration, deploy application, inspect diagnostics |

Designer is not Runtime Frontend. It may connect to Runtime Backend Services for commissioning and deployment, but it does not replace runtime user interaction clients.

Designer must not directly bypass model validation, Action Service, Audit Service or DeploymentProfile constraints when changing a running backend.

## 7. Runtime Frontend

Runtime Frontend is the user interaction layer.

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

Runtime Frontend must not own protocol access, storage access or business execution rules.

## 8. Runtime Backend Services

Runtime Backend Services are backend service capability domains. They may run in-process in early versions and separated later by DeploymentProfile.

The source-of-truth service matrix is `backend-service-catalog.md`.

Target service groups:

| Service | Chinese name | Responsibility summary |
|---|---|---|
| Project Service | 工程模型服务 | load, validate and expose ProjectDocument / ProjectModel snapshot |
| Deployment Service / Runtime Orchestrator | 部署与运行编排服务 | manage DeploymentProfile, runtime instances, service lifecycle and node status |
| Tag Service | 点位服务 | current value, quality, timestamp, stale state and realtime cache |
| Binding Service | 绑定服务 | model binding calculation and frontend property update |
| Action Service | 动作服务 | action request validation, routing, acknowledgement and failure feedback |
| Alarm Service | 报警服务 | alarm rule evaluation, state machine, acknowledgement and suppression |
| Trend Service | 实时趋势服务 | recent trend sampling, cache and subscription |
| History Service | 历史数据服务 | historical archive and query boundary |
| Adapter / Protocol Gateway Service | 协议网关服务 | controlled access to Modbus, MQTT, OPC UA, REST, CAN, Video and other sources |
| Auth / Permission Service | 认证与权限服务 | user, role, permission and authorization boundary |
| Audit Service | 审计服务 | operation records, service events and delivery evidence |
| Diagnostics / Health Service | 诊断与健康服务 | health, logs, service readiness, latency and node state |
| Asset / Resource Service | 资源服务 | images, icons, video resources, templates, attachments and object storage boundary |
| Message Broker / Communication Gateway | 消息通信网关 | communication infrastructure adapter for MQTT/WebSocket/NATS/gRPC; not a business rule service |

Services in this table are capability domains, not a declaration that each service is already an independent process or container in the current codebase.

## 9. DataFlow and EventFlow

### DataFlow

```text
Mock / Static / Adapter Source
    → Adapter Service or DataSourceProvider
    → Tag Service
    → Binding Service or message boundary
    → Runtime Frontend property update
```

DataFlow must handle value, quality, timestamp and stale-data semantics explicitly.

### EventFlow

```text
Runtime Frontend event
    → action request
    → Action Service
    → Auth / permission validation
    → interlock / model validation / routing
    → tag write, page switch, service request or log
    → acknowledgement / error / diagnostic / audit record
```

EventFlow must include acknowledgement and failure behavior. A frontend request is not equal to successful backend execution.

## 10. Communication Boundary

MQTT is an important candidate, but it is not the only communication option.

Communication boundary choices should be DeploymentProfile dependent:

| Deployment profile | Candidate communication method |
|---|---|
| embedded-single-process | direct call or in-process event bus |
| local-multiprocess | local IPC, local API, MQTT or hybrid |
| container-local | service network, MQTT, WebSocket, gRPC or local API |
| k3s-multinode | MQTT, NATS, gRPC, service network or other reviewed mechanism |
| distributed-multinode | message broker, gateway or other reviewed service communication mechanism |
| mobile/tablet frontend | network API, MQTT gateway, WebSocket gateway or app-specific bridge |

MQTT adoption requires technical evaluation for:

- data real-time behavior,
- stale data handling,
- retained message policy,
- offline/reconnect behavior,
- command acknowledgement,
- service-to-service communication,
- security and permission boundary,
- client/broker license and deployment cost.

## 11. Deployment Profiles

| Profile | Description | Target stage |
|---|---|---|
| embedded-single-process | Runtime Frontend and backend implementations run in one process or tightly coupled local modules | V0.1 / V0.2 |
| local-multiprocess | Frontend, backend and adapters run as local processes on one machine | V0.2 / V0.3 |
| container-local | backend services run as local containers | V0.3 / V1.x |
| k3s-multinode | backend services run in a prepared K3S environment | V1.x / V2.x |
| distributed-multinode | frontends, backends and adapters run across machines | V2.x+ |
| headless-runtime-node | backend services without frontend | V2.x+ |
| engineering-simulation | mock/static data and replay for validation | V0.1+ |

DeploymentProfile decides process/container/Pod layout. Service capability domains do not automatically equal process count.

## 12. AI Boundary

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
- bypassing Action Service,
- bypassing model validation,
- modifying runtime control state without human-approved model or service boundary,
- storing unreviewed secrets or private data in model/API prompts.

AI analysis result may become a data input for business judgment, similar to a sensor result, but the final business behavior must still go through model/service rules.

## 13. Migration Strategy

| Stage | Goal |
|---|---|
| Stage 0 | keep V0.1 minimal trusted Runtime loop |
| Stage 1 | define service capability domains, service contracts and deployment profile schema |
| Stage 2 | separate Designer offline/online responsibilities |
| Stage 3 | introduce local backend boundary, diagnostics and audit |
| Stage 4 | evaluate communication options, including MQTT / API / IPC / WebSocket |
| Stage 5 | prototype local multiprocess or container-local runtime |
| Stage 6 | introduce Deployment Service and K3S-oriented deployment assistance |
| Stage 7 | support multi-node runtime profile |

## 14. Risks and Mitigation

| Risk | Mitigation |
|---|---|
| Code-level service contract mistaken for microservice | Require `architecture-terminology-correction.md` and `backend-service-catalog.md` before backend tasks |
| Over-splitting services too early | keep V0.1 compact and profile-based |
| MQTT treated as mandatory before evaluation | keep communication boundary optional and reviewable |
| UI retaining business rules | move execution gradually into backend services |
| Online configuration causing unsafe changes | require validation, audit and rollback path |
| K3S complexity increasing delivery burden | Designer should simplify deployment only after environment assumptions are defined |
| AI crossing into runtime control | keep AI as advisory/analysis/sensor-like input only |
| Missing stale-data semantics | define quality, timestamp and stale handling in DataFlow contracts |
| Infrastructure mixed with business service | keep broker, database, object storage and observability as infrastructure dependencies |

## 15. Relationship with V0.1

This architecture does not require V0.1 to become distributed or containerized.

V0.1 remains focused on:

- ProjectDocument loading,
- DataFlow and EventFlow minimal loop,
- mock/static data validation,
- diagnostics and local tests,
- Runtime minimal demo.

V0.1 embedded backend mode is a compatibility implementation, not the final deployment architecture.

## 16. Follow-up Issue Candidates

1. Designer offline/online architecture specification.
2. Runtime service boundary specification.
3. Runtime deployment profile specification.
4. Backend service catalog implementation mapping.
5. Communication boundary evaluation: local IPC / API / MQTT / WebSocket.
6. Data stale handling and quality semantics specification.
7. Local multiprocess runtime spike.
8. Container/K3S deployment profile design.
9. Adapter service isolation design.
10. Diagnostics and heartbeat contract.
11. Auth / Audit / Permission boundary specification.
12. Asset / Resource service boundary specification.

## 17. Conclusion

The preferred technical direction is a separated engineering IDE, multi-terminal runtime frontend, service-oriented backend, adapter service isolation, and profile-based deployment architecture.

Service names in architecture documents are service capability domains. They must not be confused with C++ service contracts or current `shared/core/services` files.

MQTT is a strong candidate for runtime communication, but it must remain an evaluated option rather than an assumed mandatory default. Implementation must be staged and must not rewrite V0.1 prematurely.
