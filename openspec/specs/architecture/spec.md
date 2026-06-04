---
title: Huayan Architecture Specification
version: 1.0.0
status: draft
domain: architecture
maintainer: Project Owner
sources:
  - docs/03-architecture/technical-architecture.md
  - docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md
  - docs/03-architecture/project-document-model.md
  - docs/03-architecture/deployment-architecture.md
  - docs/03-architecture/repository-implementation-map.md
  - docs/03-architecture/runtime-embedded-backend-boundary-v0.1.md
  - docs/03-architecture/core-services.md
  - docs/05-ai-project-os/standard-cpp-backend-architecture.md
---

# Huayan Architecture Specification

## 1. Overview

Huayan is a model-driven industrial application platform. Its technical architecture supports model authoring, runtime verification, multi-terminal interaction, backend business services, deployment profiles, diagnostics, delivery evidence, and future distributed runtime nodes.

Primary architecture split:

```text
ProjectDocument = engineering fact source
Designer = engineering IDE for offline modeling and online commissioning
Runtime Frontend = user interaction layer
Runtime Backend Services = business execution layer
Communication Boundary = optional and deployment-profile dependent
Data Access = protocol adapters and external service bridges
Deployment Profile = single-machine, multi-process, container or K3S deployment
AI = engineering and diagnostic assistant, not runtime control authority
```

## 2. Overall Architecture Layers

### 2.1 Engineering Model Layer

**Purpose**: Define and validate the project fact source.

**Responsibilities**:
- Hold ProjectDocument / ProjectModel as the single engineering fact source
- Define schema, validation rules, versioning, and model migration
- Represent tags, pages, components, bindings, actions, data sources, alarms, and trends

**Boundaries**:
- Designer edits ProjectDocument; Runtime loads it read-only
- AI produces modelDraft or analysis, not hidden project changes
- External data values are runtime state, not engineering fact
- Service configuration belongs to ProjectDocument extension, deployment profile, or controlled service config

### 2.2 Engineering IDE Layer (Designer)

**Purpose**: Industrial application engineering IDE.

**Responsibilities**:
- Offline engineering: create project, edit model, configure pages/tags/actions/alarms/trends, validate model, generate package
- Online commissioning: connect to runtime backend, observe live values/status, update backend configuration, deploy application, inspect diagnostics

**Boundaries**:
- Designer is not Runtime frontend
- Designer does not do Runtime page rendering
- Designer edits ProjectDocument schema, page layout (QML page structure), protocol configuration (data source nodes, tag mapping), deployment orchestration (mode, container config), online configuration, and environment diagnostics

### 2.3 Runtime Frontend Layer

**Purpose**: User interaction layer for runtime operation.

**Responsibilities**:
- Render pages and components from model
- Display tag values, quality, alarms, trends, diagnostics
- Collect user interaction and send action requests to backend
- Show acknowledgement, result, or error state

**Boundaries**:
- Must not own protocol access, storage access, or business execution rules
- Must not directly access Modbus, MQTT, serial, socket, or field devices
- Must not bypass RuntimeDataBridge / ActionExecutor for runtime state writes
- May be PC desktop, tablet, mobile, kiosk, or diagnostics console

### 2.4 Runtime Backend Services Layer

**Purpose**: Business execution layer.

**Target service groups**:

| Service | Responsibility |
|---|---|
| ProjectService | load and expose model snapshot |
| TagService | current values, quality, timestamp |
| BindingService | model-to-frontend binding updates |
| ActionService | action request, validation, routing, acknowledgement |
| AlarmService | alarm rule evaluation and state |
| TrendService | recent trend data and sampling |
| HistoryService | historical data query |
| AdapterService | controlled external data access |
| DiagnosticsService | health, logs, service readiness |
| AuditService | operation and delivery evidence records |
| DeploymentService | deployment status, service lifecycle, profile execution |

**Boundaries**:
- Services may be in-process (V0.1) and separated later by deployment profile
- Backend can be containerized; supports single-machine, multi-process, or K3S
- Backend does not render UI directly

### 2.5 Communication Boundary Layer

**Purpose**: Connect frontends and backend services.

**Options** (deployment-profile dependent):

| Profile | Communication Method |
|---|---|
| embedded-single-process | direct call / in-process event bus |
| local-multiprocess | local IPC, local API, MQTT, or hybrid |
| container-local | service network, MQTT, or local API |
| distributed-multinode | MQTT, message broker, or reviewed service communication |

**Boundaries**:
- MQTT is an important candidate but not the only or mandatory option
- Communication choices must be evaluated per deployment profile
- All runtime messages include: schemaVersion, projectId, runtimeId, source, timestamp, payload

### 2.6 Data Access / Protocol Adapter Layer

**Purpose**: Controlled external data access.

**Responsibilities**:
- ProtocolAdapter services for device protocols (e.g., Modbus)
- Mock / static data for validation
- Future external service bridges
- Tag / point / device data ingestion

**Boundaries**:
- QML must not directly access protocols
- Protocol access must enter Runtime data link via ProtocolAdapter -> TagService / RuntimeDataBridge
- External data flows through boundary objects into domain or runtime services

### 2.7 Deployment Profile Layer

**Purpose**: Define how the runtime application is deployed.

**Profiles**:

| Profile | Description | Target Stage |
|---|---|---|
| embedded-single-process | frontend and backend in one process | V0.1 / V0.2 |
| local-multiprocess | frontend, backend, adapters on one machine | V0.2 / V0.3 |
| container-local | backend services as local containers | V0.3 / V1.x |
| k3s-multinode | backend services on K3S | V1.x / V2.x |
| distributed-multinode | across machines | V2.x+ |
| headless-runtime-node | backend without frontend | V2.x+ |
| engineering-simulation | mock/static data for validation | V0.1+ |

### 2.8 AI Engineering & Analysis Layer

**Purpose**: Engineering assistance and diagnostic analysis.

**Allowed roles**:
- Model draft generation, tag suggestion, binding/action/alarm draft suggestion
- Project review, documentation, runtime condition analysis
- Historical data analysis, diagnostic explanation
- Sensor-like analysis result exposed through controlled data boundary

**Prohibited**:
- Direct command execution, bypassing ActionService, bypassing model validation
- Modifying runtime control state without human-approved model or service boundary
- Storing unreviewed secrets or private data in model/API prompts

## 3. Standard C++ Backend Architecture

### 3.1 Layering Principle

Standard C++ backend business / domain runtime is a first-class mainline, not a QML glue layer.

```text
Huayan mainline = Qt/QML engineering UI and runtime shell
                + Standard C++ backend business / domain runtime
                + CMake project system
```

### 3.2 Layer Definitions

#### 3.2.1 UI / Shell Layer

**Purpose**: Interaction, presentation, engineering interface, industrial visualization, Runtime/Designer shell.

**Responsibilities**:
- QML pages, controls, layout, interaction state
- Designer / Runtime shell orchestration
- Convert user operations to commands, events, or ViewModel/Facade calls
- Present backend business results and runtime status

**Prohibited**:
- Directly hosting core business rules
- Directly connecting protocols or data sources
- Directly modifying ProjectDocument deep structure
- Stacking complex scheduling, strategy, or industrial logic in QML

#### 3.2.2 Application / Use Case Layer

**Purpose**: Bridge UI/Runtime shell to domain and services.

**Responsibilities**:
- Accept use case requests from UI / Runtime Shell
- Orchestrate domain objects, runtime services, data sources, and protocol adapters
- Control transaction boundaries, execution order, error handling, and result return
- Provide stable interfaces suitable for QML / Runtime calls

**Requirements**:
- Interfaces must be clear, testable, mockable
- Must not depend on specific QML components
- Must not encode domain rules as UI state branches

#### 3.2.3 Domain Layer

**Purpose**: Business concepts, rules, and invariants.

**Responsibilities**:
- Domain models
- Business rules
- Engineering object constraints
- Runtime rules, state machines, computation logic, validation logic

**Requirements**:
- Use standard C++ types and clear interfaces
- Must be testable without QML environment
- Depend on abstractions only, no direct UI dependency

#### 3.2.4 Runtime Service Layer

**Purpose**: Coordinate project runtime, scheduling, data flow.

**Responsibilities**:
- Runtime lifecycle
- ProjectDocument to runtime model assembly
- Data link, scheduling, binding, action, alarm, scripting, or rule execution coordination
- Runtime First value delivery

**Requirements**:
- Must not be reverse-contaminated by Designer UI logic
- Must not allow QML to directly own runtime core state
- Must retain observability, logging, error propagation, and validation entry points

#### 3.2.5 Data / Protocol Adapter Layer

**Purpose**: Adapt external protocols, storage, tags, data sources.

**Responsibilities**:
- ProtocolAdapter
- DataSourceNode
- Tag / point / device data ingestion
- External protocol, storage, time-series, message, file format adaptation

**Requirements**:
- QML must not directly connect protocols
- Protocol access must enter Runtime data link
- External data must pass through boundary objects to domain or runtime services

#### 3.2.6 Infrastructure Layer

**Purpose**: Platform boundary services.

**Responsibilities**:
- File system
- Time, thread, task queue
- Logging
- Local configuration
- Persistence
- Platform adaptation

**Requirements**:
- Must not host business rules
- Called by upper layers through interfaces
- Platform details must not leak into domain layer

### 3.3 Dependency Direction

**Required**:

```text
UI / Shell -> Application -> Domain
Application -> Runtime Service
Runtime Service -> Data / Protocol Adapter
Adapters -> Infrastructure
```

**Prohibited**:
1. Domain reverse-depending on QML
2. Domain reverse-depending on Designer pages
3. ProtocolAdapter reverse-depending on QML components
4. Infrastructure owning business rules
5. Runtime core state directly written by QML

Boundary connections are allowed through abstract interfaces, events, commands, DTOs, ViewModels, and Facades.

### 3.4 Business Logic Placement Rules

**Must enter C++ backend layer if** (any match):
- Rule is reused across multiple pages, Runtime scenarios, or projects
- Logic involves ProjectDocument, runtime model, binding, action, alarm, protocol, data source, or scheduling
- Logic requires unit tests, regression tests, or long-term evolution
- Logic includes state machines, strategies, computation, validation, permissions, error handling, or recovery
- Logic affects Runtime First product value
- Logic may be reused by CLI, service, automation, tests, or other UI

**May stay in QML/UI layer only if** (all match):
- Only affects visual presentation
- Only handles lightweight interaction state
- No protocol, data source, ProjectDocument deep write, or Runtime core state involvement
- No cross-page reuse needed
- No impact on business rules or runtime logic

**Must split if** QML logic contains both interaction and business rules:

```text
QML interaction
  -> ViewModel / Facade
  -> Application Service
  -> Domain / Runtime Service
```

## 4. Module Boundaries

### 4.1 Repository Module Map

| Directory | Architecture Role | V0.1 Status |
|---|---|---|
| `shared/core/` | Core model and services | Active: ProjectModel, TagService, BindingEngine, ActionExecutor, RuntimeDataBridge, ProtocolAdapter interfaces |
| `runtime/` | Runtime single-process embedded backend | Active: Runtime entry + QML UI, loads ProjectDocument |
| `designer/` | Designer IDE | Active: QML UI + C++ core via ProjectDocumentController |
| `tests/unit/` | Unit tests | Active: 8 test programs covering core modules |
| `tests/smoke/` | Smoke tests | Active: Runtime load + tag metadata validation |
| `schemas/` | JSON Schema | Active: ProjectDocument, TagService schema definitions |
| `examples/` | Example projects | Planning: industry templates |
| `third_party/` | Third-party dependencies | Active: libmodbus v3.1.12 submodule |

### 4.2 Build Targets

| Target | Source Directory | Role |
|---|---|---|
| `HuayanShared` (lib) | `shared/core/` | Core library linked by Runtime and Designer |
| `SCADARuntime` (exe) | `runtime/` | Runtime single-process entry point |
| `SCADADesigner` (exe) | `designer/` | Designer IDE entry point |
| `test_*` (exe) | `tests/unit/`, `tests/smoke/` | Test programs: 8 unit + 1 smoke |

### 4.3 Designer / Runtime Boundary

| Domain | Designer | Runtime |
|---|---|---|
| Project basic fields | Create, edit | Read-only load |
| Pages structure | Create, edit | Read-only load |
| Items layout | Create, edit | Read-only load |
| Properties | Edit | Read + drive |
| Bindings/BindingModels | Edit | Consume and execute |
| Actions/ActionModels | Edit | Consume and execute |
| Tags | Edit | Read + update values |
| Theme | Edit | Read |
| DataSources | Future | Via service/config in V0.1 |
| Alarms | Future | Ignored or read-only in V0.1 |
| Trends | Future | Ignored or read-only in V0.1 |

### 4.4 V0.1 Runtime Embedded Backend

```text
HyRuntime executable
├─ Runtime Frontend
│  └─ QML app / windows / scene / components
└─ Embedded Backend Services
   ├─ TagService
   ├─ RuntimeDataBridge
   ├─ BindingEngine
   ├─ ActionExecutor
   ├─ FlowRuntime
   └─ ProtocolAdapter implementations
```

Controlled access paths:

| Frontend Need | Allowed Path | Prohibited Path |
|---|---|---|
| Read tag value | QML -> RuntimeDataBridge / TagService read-only | QML -> ProtocolAdapter / device |
| Refresh UI property | RuntimeDataBridge -> BindingEngine -> QML property | QML polling external protocol |
| Trigger action | QML event -> ActionExecutor -> backend service | QML direct device/protocol write |
| View diagnostics | Backend diagnostic -> Frontend display | Frontend self-diagnosing health |
| Protocol data | ProtocolAdapter -> TagService / RuntimeDataBridge | QML direct Modbus/MQTT/Socket |

### 4.5 Service Interface Layer

Current service skeleton under `shared/core/services/`:

| Interface | Purpose | V0.1 Implementation |
|---|---|---|
| ITagService | Tag interface for applications and QML | MockTagService (timer-driven mock) |
| IAlarmService | Alarm interface stub | None (placeholder only) |
| IHistoryService | History interface stub | None (placeholder only) |
| IAuthService | Auth interface stub | None (placeholder only) |

## 5. Data Flow

### 5.1 DataFlow

```text
Mock / Static / Adapter Source
    -> AdapterService or DataSourceProvider
    -> TagService
    -> BindingService or message boundary
    -> Runtime frontend property update
```

DataFlow handles value, quality, timestamp, and stale-data semantics explicitly.

### 5.2 EventFlow

```text
Runtime frontend event
    -> action request
    -> ActionService
    -> validation / routing
    -> tag write, page switch, service request, or log
    -> acknowledgement / error / diagnostic / audit record
```

EventFlow includes acknowledgement and failure behavior. A frontend request is not equal to successful backend execution.

### 5.3 Core Data Path (V0.1 Implementation)

```text
External data -> ProtocolAdapter -> TagService -> RuntimeDataBridge -> BindingEngine -> UI Property
                                                                           -> QML getTagInfo()
                                                                           -> QML snapshot()
```

### 5.4 Core Event Path (V0.1 Implementation)

```text
UI operation -> ActionModel -> ActionExecutor -> writeTag / switchPage / log
```

## 6. Deployment Architecture

### 6.1 V0.1 Single-Process Mode (Default)

Designer and Runtime on the same machine:

```text
Designer (IDE)
  -> creates/edits .hy project files
Runtime (Frontend + Backend same process)
  -> QML UI (Frontend)
  -> TagService / BindingEngine / ActionExecutor / ProtocolAdapter (Backend)
```

### 6.2 Separated Mode (Target)

```text
Frontend (PC/Tablet/Mobile)
  -> QML UI + MQTT Client
  -> data presentation and interaction only

     MQTT (topic + payload schema)

Backend Services (process or Docker)
  -> TagService / BindingEngine / ActionExecutor
  -> ProtocolAdapter / Alarm Engine / History
```

### 6.3 K3S Cluster Mode (Future)

Backend services as K3S pods, multi-frontend via MQTT Broker:

```text
MQTT Broker (cluster service or external)
  -> Frontend (PC) / Frontend (Tablet) / Frontend (Mobile)

K3S Cluster
  -> TagSvc Pod / BindingEngine Pod / ActionExec Pod
  -> ProtocolAdapter Pod / Alarm Engine Pod / History Pod
```

## 7. Non-Goals

The following are explicitly out of scope for the current architecture:
- K3S cluster deployment (V0.1)
- Dynamic frontend-backend switching (V0.1)
- Full MQTT Broker integration (V0.1)
- Multi-user / permission system (V0.1)
- Complete alarm/trend/history systems (V0.1)
- Microservice decomposition of the Runtime (premature for V0.1)
- AI runtime control authority

## 8. References

- `docs/03-architecture/technical-architecture.md` - Top-level technical architecture baseline
- `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` - Runtime split architecture
- `docs/03-architecture/project-document-model.md` - ProjectDocument structure and model boundary
- `docs/03-architecture/deployment-architecture.md` - Deployment mode definitions
- `docs/03-architecture/repository-implementation-map.md` - Repository-to-architecture alignment
- `docs/03-architecture/runtime-embedded-backend-boundary-v0.1.md` - V0.1 embedded backend boundary
- `docs/03-architecture/core-services.md` - Service skeleton definitions
- `docs/05-ai-project-os/standard-cpp-backend-architecture.md` - C++ backend layering governance
