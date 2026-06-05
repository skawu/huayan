# Product Definition

> Spec ID: product
> Domain: Product Definition
> Status: draft
> Sources: docs/01-product/product-definition.md, docs/01-product/business-architecture.md, docs/01-product/product-rebaseline.md, docs/01-product/product-philosophy.md, docs/01-product/product-strategy.md

---

## Chapter 1: Product Vision

### Purpose
Define the top-level product identity, core problem, and long-term direction. Every feature, architecture decision, and roadmap item must trace back to this vision.

### Rules

1. Huayan is a **model-driven industrial application platform** for industrial sites and engineering delivery. This is the single top-level position; all lower definitions must align.
2. SCADA/HMI visualization is one delivery form of the platform, not its boundary.
3. The platform is open-source, local-first, and under active development. It must not be represented as a production-ready field SCADA in its current version.
4. Any feature proposal must answer: does it improve engineering modeling, runtime verification, field delivery, diagnostics, delivery evidence, or reusable industry assets?

### Key Points

| Aspect | Definition |
|--------|-----------|
| Platform identity | Model-driven industrial application platform |
| Core problem | Turn industrial application delivery into a repeatable engineering production line |
| Business loop | Scenario -> Engineering Model -> Configuration -> Runtime Verification -> Delivery -> Diagnostics -> Reuse |
| Design principles | Model-driven (not UI-first), Local-first, Runtime-First, Data source isolation, Verifiable delivery |
| Technology foundation | Qt 6.8.3 / QML / C++20 / CMake 3.27+, cross-platform (Windows, Linux, ARM64) |

---

## Chapter 2: What Huayan Is Not

### Purpose
Guard against scope creep and mispositioning by explicitly documenting what Huayan does not do. These boundaries protect the product identity.

### Rules

1. Do not define Huayan as a traditional SCADA page editor or HMI drawing tool.
2. Do not make Designer the runtime frontend (Designer is an engineering IDE).
3. Do not place real business execution in QML (backend owns business logic).
4. Do not make MQTT the only runtime communication mechanism without technical evaluation.
5. Do not turn every service into a distributed microservice in V0.1.
6. Do not allow AI to participate directly in runtime control.

### Key Points

| Out of scope | Rationale |
|-------------|-----------|
| Traditional Web SCADA replacement | Huayan is local-first, not browser SCADA |
| Cloud-dependent platform | Core engineering and runtime work offline |
| Pure page editor | Designer serves the engineering model, not standalone drawing |
| Universal protocol platform | Protocol adapters are added on demand, not exhaustively |
| AI runtime control | AI assists engineering and diagnosis, does not write tags or execute actions |

---

## Chapter 3: Target Users

### Purpose
Define the user groups Huayan serves, their primary goals, and what value each group expects. User stratification drives feature priority and UX design.

### Rules

1. **Primary user (V0.1-V0.3)**: Engineering builder (industrial application engineer, automation engineer, project delivery engineer). The first phase must reduce their cost from requirements to runnable engineering.
2. **Secondary user (V0.3+)**: Industry template builder (industry solution engineer, system integrator, template developer). Mid-term competitiveness comes from asset reuse.
3. **Tertiary user (V0.2+)**: Field commissioning and operations personnel (commissioning engineer, operations engineer, project acceptance reviewer).
4. **Long-term user (V1.0+)**: Platform extender (protocol adapter developer, plugin developer, ecosystem partner).

### Key Points

| User group | Primary goal | Huayan value |
|------------|-------------|-------------|
| Engineering builder | Build runnable apps from requirements and point lists | Model-driven project creation and validation |
| Automation engineer | Configure data, actions, service behavior | DataFlow / EventFlow / backend service contracts |
| System integrator | Deliver repeatable solutions across sites | Templates, deployment profiles, delivery packages |
| Field commissioning engineer | Validate online behavior, diagnose problems | Runtime diagnostics, logs, quality state, online configuration |
| Operations user | Observe site state and historical behavior | Multi-terminal frontend, diagnostics, AI-assisted analysis |
| Industry solution team | Package repeatable domain knowledge | Industry objects, point templates, pages, alarms, reports |
| Platform extender | Add adapters, services, tools, AI capability | Stable model and service boundaries |

---

## Chapter 4: Business Architecture

### Purpose
Describe the business capability layers, business objects, and the core business loop that define how Huayan delivers value.

### Rules

1. **Engineering Model layer** holds the project fact source (ProjectDocument, schema, ProjectValidator). All other layers depend on this.
2. **Engineering IDE layer** (Designer) creates, validates, and packages the model. Designer supports two modes: offline engineering and online commissioning.
3. **Runtime Frontend layer** handles human interaction and visual delivery (PC, tablet, mobile). It renders pages and sends user actions to backend, but does not execute business logic.
4. **Runtime Backend layer** executes business services (tag, action, alarm, trend, history, audit, diagnostics). It may run in containers on local machine, separate machine, or server.
5. **Communication Boundary layer** connects frontend, backend, and services via local API, IPC, MQTT, or other reviewed method.
6. **Data Access layer** provides controlled external data access through ProtocolAdapter services. QML must not access devices directly.
7. **Deployment layer** runs backend and frontend in the selected profile (local process, container, K3S, server deployment).
8. **Delivery Governance layer** makes delivery reviewable with checklists, logs, reports, and version records.
9. **Industry Assets layer** packages reusable domain knowledge (point templates, pages, alarms, acceptance checklists).
10. **AI Engineering layer** assists generation, diagnosis, and knowledge accumulation without runtime control authority.

### Key Business Objects

| Object | Meaning | Owner |
|--------|---------|-------|
| Project | Deliverable engineering unit | Designer / ProjectService |
| ProjectDocument | Serialized engineering fact source | ProjectModel / ProjectValidator |
| Page | Interaction and display unit | Designer / frontend |
| Component | Reusable industrial UI element | Component library |
| Tag | Industrial data point or logical variable | TagService |
| DataSource | Logical source of tag values | Backend / AdapterService |
| Binding | DataFlow from data/model to frontend property | Frontend + backend contract |
| Action | EventFlow from event to service request | ActionService |
| Alarm | State rule and notification object | AlarmService |
| Trend / History | Time-series observation and replay | TrendService / HistoryService |
| DeploymentProfile | Single-machine or multi-node deployment config | Designer / deployment tooling |
| Industry Template | Reusable domain package | Industry package team |
| Delivery Package | Files, reports, validation logs, deployment profile | Delivery governance |

### Core Business Loop

```
1. Define scenario and delivery goal
2. Select or create industry template
3. Build ProjectDocument
4. Configure pages, components, tags, bindings, actions, alarms, trends
5. Configure backend services and deployment profile
6. Validate model and deployment consistency
7. Run offline simulation or online commissioning
8. Deploy Runtime UI and backend services
9. Verify DataFlow, EventFlow, diagnostics, audit evidence
10. Export delivery assets
11. Reuse the project as a template or industry package
```

---

## Chapter 5: Core Features by Version

### Purpose
Map product capabilities to version milestones. This chapter is the authoritative reference for what each version delivers and what waits for a later version.

### Rules

1. Features enter the roadmap only when they improve engineering modeling, runtime verification, field delivery, diagnostics, delivery evidence, or reusable industry assets.
2. Engineering capability enters the model first, then Runtime, then Designer or AI assistant.
3. Each version gate must have clear validation evidence (release gate, acceptance checklist).

### V0.1.x Series: Runtime Minimum Trusted Loop

#### V0.1.0.0: Runtime Minimal Trusted Loop

**Goal**: Prove the engineering model can be loaded, run, verified, and presented for demo review by Runtime.

| Capability | Status |
|-----------|--------|
| ProjectModel minimal expression | Required |
| DataFlow / EventFlow minimal loop | Required |
| TagQuality / RuntimeDataBridge / ActionDispatcher | Required |
| Mock / Static data source validation | Required |
| Runtime minimal demo and local test baseline | Required |
| Release gate aligned with main branch facts | Required |
| Concrete industrial protocol baseline | Not committed (requires separate gate) |

#### V0.1.1.0: Dev Infrastructure

**Goal**: Establish the specification system, code indexing, AI agent infrastructure, and CI/CD pipeline to support disciplined development.

| Capability | Status |
|-----------|--------|
| OpenSpec specification system | Required |
| CodeGraph code index | Required |
| Superpowers/Agent infrastructure (AI Worker, PO Agent, Batch Pipeline) | Required |
| CI/CD pipeline strategy (automated build, test, deployment) | Required |
| Worker Profile and Skill mechanism for AI agent specialization | Required |
| Atomic Task Gate for scope-verified task execution | Required |

#### V0.1.2.0: Governance Supplement

**Goal**: Add governance transparency with SBOM and formal release gate processes for all major versions.

| Capability | Status |
|-----------|--------|
| SBOM (Software Bill of Materials) specification | Required |
| V0.1.0.0 release gate process | Required |
| V0.2.0.0 release gate process | Required |
| V0.3.0.0 release gate process | Required |
| V1.0.0.0 release gate process | Required |

### V0.2.x Series: Engineering Core (IEC 61499)

#### V0.2.0.0: IEC 61499 Function Block Framework

**Goal**: Build the IEC 61499 function block type system and DeviceModel meta-model as the engineering core foundation.

| Capability | Status |
|-----------|--------|
| IEC 61499 function block type system (Composite/Basic/Service/Subapplication) | Required |
| DeviceModel meta-model with hierarchical structure | Required |
| `.hy` format upgrade supporting function blocks and device models | Required |
| No external dependencies (built directly on V0.1 foundation) | Required |

#### V0.2.1.0: Base Block Library

**Goal**: Provide an initial library of industrial standard function blocks (AI/AO/DI/DO/PID) with object storage.

| Capability | Status |
|-----------|--------|
| AI/AO/DI/DO/PID industrial standard function blocks | Required |
| RustFS object storage interface for project files | Required |
| Dependency on V0.2.0.0 | Required |

#### V0.2.2.0: Model Validator

**Goal**: Validate function block network correctness and type consistency.

| Capability | Status |
|-----------|--------|
| Function block network validity checking | Required |
| Type checking across connected blocks | Required |
| ProjectValidator for model-level validation | Required |
| ProjectDocument schema evolution boundary | Required |
| Independently developable without blocking V0.2.0.0/V0.2.1.0 | Required |

### V0.3.x Series: Designer Tools

#### V0.3.0.0: Model Editor

**Goal**: Enable device model creation, function block configuration, and drag-and-drop orchestration in Designer.

| Capability | Status |
|-----------|--------|
| Device model creation | Required |
| Function block configuration (parameter editing) | Required |
| Drag-and-drop function block orchestration with I/O connection | Required |
| Model-to-page component mapping | Required |
| Real-time model validation with error hints | Required |
| Dependency on V0.2.0.0 | Required |

#### V0.3.1.0: Canvas and Component Library

**Goal**: Deliver professional-grade editing canvas, component registry, and binding visual editor.

| Capability | Status |
|-----------|--------|
| Professional canvas with drag-and-drop, undo/redo, layer management, alignment grid | Required |
| Component registration, categorization, search, and property panel | Required |
| Binding visual editor (property panel, expression editing, binding preview) | Required |
| Dirty state indicator and unsaved change prompt | Required |

#### V0.3.2.0: Project Management

**Goal**: Support end-to-end project lifecycle operations in Designer.

| Capability | Status |
|-----------|--------|
| Project create/open/save/export/package | Required |
| Version metadata management | Required |
| Multi-page creation, navigation, and page configuration | Required |
| Cross-component Undo/Redo with dirty state management | Planned |

### V0.4.x Series: Microservices and Communication

#### V0.4.0.0: Real-time Data Service

**Goal**: Build a pure C++20 real-time data service with tag management, data caching, and protocol management.

| Capability | Status |
|-----------|--------|
| Real-time data service (C++20) with tag management | Required |
| Data caching and real-time forwarding | Required |
| Protocol management layer (registry center, gateway lifecycle, data routing) | Required |
| DataSourceNode persistence path | Required |

#### V0.4.1.0: MQTT Bus and Protocol Gateways

**Goal**: Establish MQTT 5.0 as the unified communication bus with Sparkplug B and industrial protocol gateways.

| Capability | Status |
|-----------|--------|
| MQTT 5.0 communication bus with Sparkplug B support | Required |
| Broker integration: NanoMQ (edge), EMQX (server), Mosquitto (development) | Required |
| Sparkplug B contract (device data topic naming, BIRTH/DEATH/DATA state) | Required |
| Modbus TCP gateway (C, via libmodbus) | Required |
| OPC UA gateway (C, via open62541) | Required |
| OPC DA gateway (C++20, via opcda library) | Required |

#### V0.4.2.0: Project Management Service

**Goal**: Backend ProjectDocument management service with PostgreSQL persistence.

| Capability | Status |
|-----------|--------|
| ProjectDocument backend management service (C++20) | Required |
| PostgreSQL basic integration (configuration storage, business data persistence) | Required |

#### V0.4.3.0: Designer Online Mode

**Goal**: Enable Designer to connect to backend, configure data sources, and deploy projects.

| Capability | Status |
|-----------|--------|
| Designer connects to local backend via MQTT | Required |
| Data source configuration (Modbus/OPC UA) and deployment | Required |
| Project deployment to Runtime | Required |
| Runtime connection and data source health status display | Required |
| Monorepo directory structure (`services/`, `gateways/`) | Required |
| Docker Compose deployment skeleton | Required |

### V0.5.x Series: Runtime Industrial Capabilities

#### V0.5.0.0: Industrial Deployment

**Goal**: Extend Runtime with Docker Compose orchestration while retaining single-process mode.

| Capability | Status |
|-----------|--------|
| Single-process mode retention (V0.1 compatibility) | Required |
| Docker Compose full microservice orchestration | Required |
| MQTT-based service registration and discovery | Required |
| Launcher with recent project list, quick start, running status indicator | Planned |

#### V0.5.1.0: Industrial Display

**Goal**: Industrial-grade visualization with real tag data, quality stamps, and multi-layer display.

| Capability | Status |
|-----------|--------|
| Real tag data driving UI components through real-time data service | Required |
| Tag quality stamps (Good/Bad/Uncertain) with link diagnostics | Required |
| Dark-theme industrial asset pack (normal/warning/alarm/offline/disabled states) | Required |
| Scene Overlay architecture for layered industrial display | Required |
| Industrial camera integration (RTSP stream, ONVIF device discovery) | Planned |
| HIK SDK local-mode camera protocol adapter (alarm, PTZ, video stream) | Planned |
| Multi-camera grid view with camera tag binding in Scene Overlay | Planned |
| Visual inspection overlay pipeline with camera snapshot on alarm events | Planned |

#### V0.5.2.0: Device Control

**Goal**: Enable Runtime action write-back to devices with alarm management and visual action editing.

| Capability | Status |
|-----------|--------|
| Runtime action executor writing back through protocol gateway | Required |
| Enhanced action types (beyond basic EventFlow) | Required |
| Alarm rule configuration, alarm list display, and alarm acknowledgment | Required |
| Alarm Overlay (alarm-linked overlay layer) | Required |
| Action visual editor (Action UI Editor) with event-condition configuration | Required |
| Action parameter orchestration and execution sequence preview | Required |
| Industry objects, points, pages, actions, alarms, acceptance checklist | Required |

#### V0.5.3.0: Historical Data and Diagnostics

**Goal**: Provide trend curves, historical data persistence, and runtime diagnostics services.

| Capability | Status |
|-----------|--------|
| Trend curves with historical query, time range selection, multi-tag comparison | Required |
| Historical data service (Python) for Alarm/Trend persistence | Required |
| TDengine integration (AGPL-isolated behind Python service) | Required |
| Inter-service RPC via MQTT 5.0 Request/Response on `_sys/` topics | Required |
| Runtime diagnostics and log export | Required |
| Engineering health check | Required |

### V0.6.x Series: Security and Users

#### V0.6.0.0: User Service and RBAC

**Goal**: Provide authentication, authorization, and role-based access control for the platform.

| Capability | Status |
|-----------|--------|
| User service (Go) with authentication | Required |
| Authorization framework | Required |
| Role-based access control (RBAC) | Required |

#### V0.6.1.0: i18n and Audit

**Goal**: Support multi-language/multi-standard internationalization and operational audit logging.

| Capability | Status |
|-----------|--------|
| i18n framework (multi-language and multi-standard) | Required |
| Operational audit logging | Required |

### V0.7.x Series: AI and Ecosystem

#### V0.7.0.0: AI Service

**Goal**: Establish the AI service as a platform foundation for engineering assistance and diagnostics.

| Capability | Status |
|-----------|--------|
| AI service (Python) as platform foundation | Required |
| AI Provider / Context / Tool / Validator basics | Required |
| AI point list assistant, Tag draft, Binding draft, Action draft | Required |
| AI output must pass diff preview + schema validation + manual confirmation | Required |
| Configurable AI API access | Required |

#### V0.7.1.0: Model Marketplace

**Goal**: Basic model publish/download infrastructure for ecosystem growth.

| Capability | Status |
|-----------|--------|
| Basic model publish infrastructure | Required |
| Basic model download/subscribe infrastructure | Required |

#### V0.7.2.0: External System Integration

**Goal**: Integrate with third-party systems via REST API, MES, and digital twin interfaces.

| Capability | Status |
|-----------|--------|
| REST API gateway for third-party system integration | Required |
| MES integration mode | Required |
| Digital twin platform data interface | Required |

### V0.8.x Series: Platform Readiness

#### V0.8.0.0: Observability

**Goal**: Provide centralized monitoring, alerting, and resilience for the production platform.

| Capability | Status |
|-----------|--------|
| Centralized log collection | Required |
| Metric monitoring | Required |
| Alert notifications | Required |
| Service health endpoints and dependency chain detection | Required |
| Rate limiting, circuit breaking, and degradation fundamentals | Required |

#### V0.8.1.0: Full Testing and Documentation

**Goal**: Complete E2E testing, performance validation, and comprehensive documentation.

| Capability | Status |
|-----------|--------|
| E2E automated testing covering major flows | Required |
| Load and stability performance testing | Required |
| Completed developer documentation (API docs, architecture, development guides) | Required |
| User manual (installation, configuration, operations) | Required |

#### V0.8.2.0: Release Preparation

**Goal**: Freeze APIs, validate stability, and prepare the platform for production release.

| Capability | Status |
|-----------|--------|
| Stable SDK for third-party integration | Required |
| Service API freeze with compatibility commitment | Required |
| Complete release validation process and gates | Required |

### V1.0.x Series: Production Release

#### V1.0.0.0: K8S Deployment and Production Readiness

**Goal**: Deploy on K8S with production monitoring, high availability, and ARM64 edge support.

| Capability | Status |
|-----------|--------|
| Docker Compose to K8S progressive migration with Helm Charts | Required |
| K8S cluster deployment guide | Required |
| Prometheus + Grafana production monitoring | Required |
| Multi-replica high availability (broker cluster, database master-slave) | Required |
| Deployment validation scripts and documentation | Required |
| ARM64/Linux Runtime support (RK3588 edge deployment) | Required |
| Designer / Runtime experience integrated | Required |
| Runnable industry template | Required |
| Delivery document generation | Required |
| Runtime diagnostics and acceptance report | Required |
| Engineering audit and rollback | Required |
| Demo acceptance command and delivery package | Required |

#### V1.0.1.0: Security Audit and SDK

**Goal**: Complete security hardening, SDK delivery, and license compliance audit.

| Capability | Status |
|-----------|--------|
| Full TLS/secure transport | Required |
| Key management and penetration testing | Required |
| C++ SDK (ProjectDocument API, Runtime API) | Required |
| REST API documentation and integration examples | Required |
| Apache 2.0 license compliance and third-party dependency audit | Required |

#### V1.0.2.0: Integration Acceptance

**Goal**: Validate end-to-end scenarios, benchmark performance, and pass Owner Gate release decision.

| Capability | Status |
|-----------|--------|
| End-to-end scenario validation (coal mining/water/pharmaceutical) | Required |
| Performance benchmarking (data throughput, page load, concurrent users) | Required |
| Owner Gate release decision artifact | Required |
| Pre-release release gate validation | Required |

---

## Chapter 6: AI Engineering Boundary

### Purpose
Define the role, boundaries, and architecture of AI within Huayan. AI is a tool, not a control authority.

### Rules

1. Huayan does not deploy large models or bear inference compute. AI connects to external model APIs.
2. AI assists engineering model creation, configuration suggestions, and diagnostic analysis.
3. AI must not participate in runtime control (no tag writes, no action execution, no page switching).
4. AI Provider connects through a controlled gateway and must not interact directly with ProtocolAdapter.
5. AI output (modelDraft) must pass validation flow: diff preview, schema validation, manual confirmation.
6. AI may expose analysis results as sensor-like data input (AI Sensor Result), not as control authority.

### Architecture

```
External Model API -> AI Provider Gateway -> AI ContextBuilder -> AI ToolRegistry
  -> AI ResultValidator -> AI AuditLogger -> AI Engineering Assistant
```

### Permitted AI Use Cases

- Point list organization and tag naming normalization
- Page skeleton generation
- Binding / Action / Alarm / Trend draft generation
- Industry template instantiation
- Runtime data analysis and diagnostic suggestions
- Domain knowledge accumulation (AI Sensor Result)

---

## Chapter 7: Designer and Runtime Relationship

### Purpose
Define the boundary and interaction between Designer and Runtime. This is a critical architecture constraint that affects all implementation work.

### Rules

1. Designer is an **industrial application engineering IDE**, not a Runtime frontend.
2. Designer must support two modes: **offline engineering** (local model editing, mock/static data, schema validation) and **online commissioning** (service status, live data view, backend config update, deployment operations).
3. Designer must not bypass Runtime Backend to modify field devices or runtime control.
4. Runtime Frontend is the interaction endpoint for PC, tablet, and mobile. It renders pages from the model, sends user actions to backend services, and displays diagnostics.
5. Runtime Backend Services own business execution: tag service, action executor, alarm engine, trend/history, diagnostics.
6. In V0.1, Runtime Frontend and Backend run in a single process. Separation and containerization are V0.2+/V2.x goals.

---

## Chapter 8: Open Core and Commercial Boundary

### Purpose
Define what belongs to the open-source core versus industry packages or engineering delivery versions. This keeps the open-core scope manageable and protects commercial value.

### Rules

1. **Open core** includes: common model, Runtime baseline, Designer baseline, validation infrastructure, documentation. It must not include customer secrets, closed industry assets, or commercial-only dependencies.
2. **Industry package** includes domain reusable assets (industry objects, templates, pages, alarms). It must not include hidden logic outside model/service contracts.
3. **Engineering delivery version** includes project files, deployment profile, validation reports, runtime package. It must not include unrecorded service configuration or secrets.
4. **Runtime deployment** includes running services and frontends. It must not include unmanaged manual changes untraceable to the profile.
