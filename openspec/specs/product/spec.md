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

### V0.1.0.0: Runtime Minimal Trusted Loop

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

### V0.2.0.0: Engineering Model and Delivery Enhancement

**Goal**: Move engineering from "it runs" to "it can be built, checked, verified, and delivered."

| Capability | Status |
|-----------|--------|
| ProjectValidator | Required |
| Runtime diagnostics and log export | Required |
| Engineering health check | Required |
| ProjectDocument schema evolution boundary | Required |
| DataSourceNode persistence path | Required |
| Demo acceptance command and delivery package | Required |

### V0.3.0.0: Industry Templates and AI Engineering Assistant MVP

**Goal**: Create perceptible product differentiation through industry depth and AI assistance.

| Capability | Status |
|-----------|--------|
| Select one primary industry to deepen | Required |
| Industry objects, points, pages, actions, alarms, acceptance checklist loop | Required |
| AI Provider / Context / Tool / Validator basics | Required |
| AI point list assistant, Tag draft, Binding draft, Action draft | Required |
| AI output must pass diff preview + schema validation + manual confirmation | Required |

### V1.0.0.0: Demonstrable Engineering Delivery Loop

**Goal**: Form a complete, trial-ready product experience.

| Capability | Status |
|-----------|--------|
| Designer / Runtime experience integrated | Required |
| Runnable industry template | Required |
| Delivery document generation | Required |
| Runtime diagnostics and acceptance report | Required |
| Configurable AI API access | Required |
| Engineering audit and rollback | Required |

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
