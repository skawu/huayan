## ADDED Requirements

### Requirement: Version numbering scheme
The system SHALL follow a four-segment version numbering scheme: `MAJOR.MINOR.PATCH.BUILD` where:
- **MAJOR**: Product release boundary (V1.0+ for production, V0.x for pre-production)
- **MINOR**: Architecture milestone series (0.2=Engineering Core, 0.3=Designer Tools, 0.4=Microservices, etc.)
- **PATCH**: Within-series version increment (V0.2.0, V0.2.1, V0.2.2)
- **BUILD**: Always 0 in roadmap planning documents, incremented at release time

#### Scenario: Version series progression
- **WHEN** evaluating the roadmap
- **THEN** the version series SHALL progress as V0.1.x (Runtime) → V0.1.1.x (Dev Infra) → V0.2.x (Engineering Core) → V0.3.x (Designer) → V0.4.x (Microservices) → V0.5.x (Runtime Industrial) → V0.6.x (Security) → V0.7.x (AI+Ecosystem) → V0.8.x (Platform Readiness) → V1.0.x (Production Release)

#### Scenario: Version bound by architecture milestones
- **WHEN** defining a version boundary
- **THEN** the version SHALL be bounded by architecture milestones, not feature accumulation
- **THEN** each version in the series SHALL be an independently deliverable architecture module

---

### Requirement: V0.1.x — Runtime minimum trusted loop
The system SHALL define V0.1.0.0 as the Runtime minimum trusted loop, proving that the engineering model can be locally loaded, driven, and validated by the Runtime.

#### Scenario: V0.1 release gate
- **WHEN** evaluating V0.1.0.0 completion
- **THEN** all 10 release gate items SHALL be marked `done`: ProjectModel expression, BindingModel/ActionModel boundaries, Runtime independent loading, DataFlow tag push, TagQuality integration, EventFlow/ActionDispatcher loop, Mock/Static data source, CTest baseline, Runtime minimal demo, Product Re-baseline alignment

#### Scenario: V0.1.1.0 dev infrastructure
- **WHEN** evaluating V0.1.1.0 completion
- **THEN** the system SHALL deliver: OpenSpec specification system, CodeGraph code index, and Superpowers/Agent infrastructure (AI Worker, PO Agent, Batch Pipeline)
- **THEN** the system SHALL deliver: CI/CD pipeline strategy for automated build, test, and deployment (Issue #275)
- **THEN** the system SHALL deliver: Worker Profile and Skill mechanism for AI agent specialization (Issue #466)
- **THEN** the system SHALL deliver: Atomic Task Gate for scope-verified task execution (Issue #284)

#### Scenario: V0.1.2.0 governance supplement
- **WHEN** evaluating V0.1.2.0 completion
- **THEN** the system SHALL deliver: SBOM (Software Bill of Materials) specification for dependency transparency (Issue #345)
- **THEN** the system SHALL deliver: release gate process for V0.1.0.0 (Issue #266), V0.2.0.0 (Issue #267), V0.3.0.0 (Issue #269), and V1.0.0.0 (Issue #270)

---

### Requirement: V0.2.x — Engineering Core
The system SHALL define the V0.2.x series as the Engineering Core track, building the IEC 61499 function block framework, base block library, and model validator.

#### Scenario: V0.2.0.0 IEC 61499 function block framework
- **WHEN** V0.2.0.0 is delivered
- **THEN** the system SHALL provide: IEC 61499 function block type system (Composite/Basic/Service/Subapplication), DeviceModel meta-model with hierarchical structure, and `.hy` format upgrade supporting function blocks and device models
- **THEN** V0.2.0.0 SHALL have no external dependencies (built directly on V0.1 foundation)

#### Scenario: V0.2.1.0 base block library
- **WHEN** V0.2.1.0 is delivered
- **THEN** the system SHALL provide: AI/AO/DI/DO/PID industrial standard function blocks and RustFS object storage interface
- **THEN** V0.2.1.0 SHALL depend on V0.2.0.0

#### Scenario: V0.2.2.0 model validator
- **WHEN** V0.2.2.0 is delivered
- **THEN** the system SHALL provide: function block network validity checking and type checking
- **THEN** V0.2.2.0 SHALL be developable independently without blocking V0.2.0.0/V0.2.1.0 delivery

---

### Requirement: V0.3.x — Designer Tools
The system SHALL define the V0.3.x series as the Designer Tools track, building the model editor, canvas and component library, and project management capabilities.

#### Scenario: V0.3.0.0 model editor
- **WHEN** V0.3.0.0 is delivered
- **THEN** the Designer SHALL support: device model creation and function block configuration, drag-and-drop function block orchestration with input/output connection and parameter configuration, model-to-page component mapping, and real-time model validation with error hints
- **THEN** V0.3.0.0 SHALL depend on V0.2.0.0

#### Scenario: V0.3.1.0 canvas and component library
- **WHEN** V0.3.1.0 is delivered
- **THEN** the system SHALL provide: professional canvas with drag-and-drop, undo/redo, layer management, and alignment grid
- **THEN** the system SHALL provide: component registration, categorization, search, and property panel
- **THEN** the system SHALL provide: binding visual editor with property panel, expression editing, and binding preview (852-line hi-fi design → see `docs/archive/design/binding-action-hifi-handoff.md`)
- **THEN** the system SHALL provide: dirty state indicator and unsaved change prompt

#### Scenario: V0.3.2.0 project management
- **WHEN** V0.3.2.0 is delivered
- **THEN** the Designer SHALL support: project create/open/save/export/package and version metadata, and multi-page creation, navigation, and page configuration
- **THEN** the Designer SHALL support: cross-component Undo/Redo with dirty state management (V1.1 backlog P1)

---

### Requirement: V0.4.x — Microservices and Communication
The system SHALL define the V0.4.x series as the Microservices and Communication track, building the real-time data service, MQTT bus and protocol gateways, project management service, and Designer online mode.

#### Scenario: V0.4.0.0 real-time data service
- **WHEN** V0.4.0.0 is delivered
- **THEN** the system SHALL provide: a real-time data service (pure C++20) with tag management, data caching, real-time forwarding, and protocol management layer
- **THEN** the system SHALL provide: a protocol management layer with registry center, gateway lifecycle management, and data routing

#### Scenario: V0.4.1.0 MQTT bus and protocol gateways
- **WHEN** V0.4.1.0 is delivered
- **THEN** the system SHALL provide: MQTT 5.0 communication bus with Sparkplug B standard support
- **THEN** the system SHALL support: NanoMQ (edge), EMQX (server), and Mosquitto (development) broker integration via Docker Compose
- **THEN** the system SHALL provide: Sparkplug B contract with device data topic naming and state management (BIRTH/DEATH/DATA)
- **THEN** the system SHALL provide: Modbus TCP gateway (C, via libmodbus) and OPC UA gateway (C, via open62541)
- **THEN** the system SHALL provide: OPC DA gateway (C++20, via opcda library) — legacy industrial system compatibility (Issue #30)

#### Scenario: V0.4.2.0 project management service
- **WHEN** V0.4.2.0 is delivered
- **THEN** the system SHALL provide: ProjectDocument backend management service (C++20) and PostgreSQL basic integration for configuration storage and business data persistence

#### Scenario: V0.4.3.0 Designer online mode
- **WHEN** V0.4.3.0 is delivered
- **THEN** the Designer SHALL: connect to local backend via MQTT, configure data sources (Modbus/OPC UA) and deploy, deploy projects to Runtime, and display Runtime connection and data source health status
- **THEN** the system SHALL provide: monorepo directory structure (`services/real-time/`, `gateways/modbus/`, `gateways/opcua/`, etc.) and Docker Compose deployment skeleton

---

### Requirement: V0.5.x — Runtime Industrial Capabilities
The system SHALL define the V0.5.x series as the Runtime track, building industrial deployment, display, device control, and historical data and diagnostics, targeting x86_64 Linux (ARM64 deferred to V1.0.0.0, Issue #177).

#### Scenario: V0.5.0.0 industrial deployment
- **WHEN** V0.5.0.0 is delivered
- **THEN** the Runtime SHALL: retain V0.1 single-process mode, add Docker Compose full microservice orchestration, and provide MQTT-based service registration and discovery
- **THEN** the Runtime SHALL provide: Launcher with recent project list, quick project start, and running status indicator (V1.1 backlog P1)

#### Scenario: V0.5.1.0 industrial display
- **WHEN** V0.5.1.0 is delivered
- **THEN** the Runtime SHALL display: real tag data pushed through the real-time data service driving UI components, and tag quality stamps (Good/Bad/Uncertain) with link diagnostics
- **THEN** the Runtime SHALL provide: dark-theme industrial asset pack with normal/warning/alarm/offline/disabled state layers
- **THEN** the Runtime SHALL provide: Scene Overlay architecture for layered industrial display
- **THEN** the Runtime SHALL provide: industrial camera integration including RTSP stream playback and ONVIF device discovery (Issue #433)
- **THEN** the Runtime SHALL provide: HIK SDK local-mode camera protocol adapter for alarm events, PTZ control, and video stream capture (Issue #434)
- **THEN** the Runtime SHALL provide: multi-camera grid view layout with camera tag binding in Scene Overlay (Issue #435)
- **THEN** the Runtime SHALL provide: visual inspection overlay pipeline with camera snapshot trigger on alarm events (Issue #436)

#### Scenario: V0.5.2.0 device control
- **WHEN** V0.5.2.0 is delivered
- **THEN** the system SHALL support: Runtime action executor writing back to devices through the protocol gateway, enhanced action types, and alarm rule configuration, alarm list display, and alarm acknowledgment
- **THEN** the system SHALL provide: Alarm Overlay (alarm-linked overlay layer)
- **THEN** the system SHALL provide: action visual editor (Action UI Editor) with event-condition configuration, action parameter orchestration, and execution sequence preview — depends on V0.5.x EventFlow capability (see `docs/archive/epics/v1.1-eventflow.md`)

#### Scenario: V0.5.3.0 historical data and diagnostics
- **WHEN** V0.5.3.0 is delivered
- **THEN** the system SHALL provide: trend curves with historical queries, time range selection, and multi-tag comparison
- **THEN** the system SHALL provide: a historical data service (Python) for Alarm/Trend data persistence with TDengine integration (AGPL-isolated, Python service only)
- **THEN** the system SHALL support inter-service RPC via MQTT 5.0 Request/Response on `_sys/` topics

---

### Requirement: V0.6.x — Security and Users
The system SHALL define the V0.6.x series as the Security and Users track, building user authentication, RBAC, internationalization, and audit logging.

#### Scenario: V0.6.0.0 user service and RBAC
- **WHEN** V0.6.0.0 is delivered
- **THEN** the system SHALL provide: a user service (Go) with authentication and authorization, and role-based access control (RBAC)

#### Scenario: V0.6.1.0 i18n and audit
- **WHEN** V0.6.1.0 is delivered
- **THEN** the system SHALL provide: an i18n framework supporting multi-language and multi-standard, and operational audit logging

---

### Requirement: V0.7.x — AI and Ecosystem
The system SHALL define the V0.7.x series as the AI and Ecosystem track, building the AI service, model marketplace, and external system integration.

#### Scenario: V0.7.0.0 AI service
- **WHEN** V0.7.0.0 is delivered
- **THEN** the system SHALL provide: an AI service (Python) as platform foundation, consumed by device models

#### Scenario: V0.7.1.0 model marketplace
- **WHEN** V0.7.1.0 is delivered
- **THEN** the system SHALL provide: basic model publish/download as ecosystem infrastructure

#### Scenario: V0.7.2.0 external system integration
- **WHEN** V0.7.2.0 is delivered
- **THEN** the system SHALL provide: REST API gateway for third-party system integration, MES integration mode, and digital twin platform data interface

---

### Requirement: V0.8.x — Platform Readiness
The system SHALL define the V0.8.x series as the Platform Readiness track, the final prerequisite phase before the V1.0.x production release.

#### Scenario: V0.8.0.0 observability
- **WHEN** V0.8.0.0 is delivered
- **THEN** the system SHALL provide: centralized log collection, metric monitoring, alert notifications, service health endpoints and dependency chain detection, and rate limiting, circuit breaking, and degradation fundamentals

#### Scenario: V0.8.1.0 full testing and documentation
- **WHEN** V0.8.1.0 is delivered
- **THEN** the system SHALL provide: E2E automated testing covering major flows, load and stability performance testing, completed developer documentation (API docs, architecture, development guides), and user manual (installation, configuration, operations)

#### Scenario: V0.8.2.0 release preparation
- **WHEN** V0.8.2.0 is delivered
- **THEN** the system SHALL provide: a stable SDK for third-party integration, service API freeze with compatibility commitment, and complete release validation process and gates

---

### Requirement: V1.0.x — Production Release
The system SHALL define V1.0.x as the production release phase, entered after all V0.2.x through V0.8.x tracks are complete.

#### Scenario: V1.0.0.0 K8S deployment and production readiness
- **WHEN** V1.0.0.0 is delivered
- **THEN** the system SHALL provide: Docker Compose to K8S progressive migration with Helm Charts and K8S cluster deployment guide, Prometheus + Grafana production monitoring, multi-replica high availability with broker cluster and database master-slave, and deployment validation scripts and documentation
- **THEN** the system SHALL provide: ARM64/Linux Runtime support for RK3588 edge deployment (Issue #177)

#### Scenario: V1.0.1.0 security audit and SDK
- **WHEN** V1.0.1.0 is delivered
- **THEN** the system SHALL provide: full TLS/secure transport, key management and penetration testing, C++ SDK (ProjectDocument API, Runtime API), REST API documentation and integration examples, and Apache 2.0 license compliance and third-party dependency audit

#### Scenario: V1.0.2.0 integration acceptance
- **WHEN** V1.0.2.0 is delivered
- **THEN** the system SHALL pass: end-to-end scenario validation (coal mining/water/pharmaceutical), performance benchmarking (real-time data throughput, page load time, concurrent users), Owner Gate release decision artifact, and pre-release release gate validation

---

### Requirement: Core architecture principles
The roadmap SHALL follow these core architecture principles across all versions.

#### Scenario: Communication architecture
- **WHEN** evaluating the communication architecture
- **THEN** the system SHALL use: unified MQTT 5.0 bus, Sparkplug B topics (`spBv1.0/`) for real-time data, `_sys/` prefix topics for inter-service communication, and MQTT 5.0 Request/Response for RPC
- **THEN** the broker SHALL be swappable: NanoMQ (edge), EMQX (server), Mosquitto (development)
- **THEN** the deployment mode SHALL retain single-process mode while adding Docker Compose; K8S is introduced at V1.0

#### Scenario: Database strategy
- **WHEN** evaluating the database strategy
- **THEN** PostgreSQL SHALL be used for business data (configuration/users/project metadata) starting at V0.4.0.0
- **THEN** TDengine SHALL be used for time-series data (Alarm/Trend) starting at V0.5.3.0, isolated behind the Python History Service only
- **THEN** RustFS SHALL be used for object storage (project files) starting at V0.2.0.0

#### Scenario: Multi-track parallel development
- **WHEN** planning development scheduling
- **THEN** V0.3.x and V0.4.x SHALL be parallelizable
- **THEN** V0.5.x and V0.6.x SHALL be parallelizable
- **THEN** V0.6.x and V0.7.x SHALL be parallelizable
- **THEN** V0.3.x SHALL depend on V0.2.x series
- **THEN** V0.5.x SHALL depend on V0.4.x series

#### Scenario: Existing asset integration
- **WHEN** integrating V0.2.x through V0.8.x versions
- **THEN** the V0.1 Runtime single-process mode SHALL be retained and not replaced
- **THEN** completed ProtocolAdapter interfaces from Phase 2.5 SHALL be directly reused as pre-existing assets for V0.4.1.0
- **THEN** existing demo projects (water-plant-demo.hy, mining-production-demo.hy) SHALL remain continuously compatible
- **THEN** early Issue tracking SHALL reference: Issue #30 (OPC DA gateway, resolved V0.4.1.0), Issue #177 (ARM64 edge deployment, deferred to V1.0.0.0), Issue #275 (CI/CD pipeline strategy, part of V0.1.1.0), Issue #284 (Atomic Task Gate, part of V0.1.1.0), Issue #345 (SBOM specification, part of V0.1.2.0), Issue #466 (Worker Profile and Skill mechanism, part of V0.1.1.0)

#### Scenario: Industry layer architecture
- **WHEN** evaluating the architecture for industry-specific features
- **THEN** the roadmap SHALL be organized by product capability layers (Runtime, Designer, Microservices, Platform), not by business domains
- **THEN** industry-specific customizations (coal mining, water treatment, pharmaceutical) SHALL be layered ON TOP of general platform capabilities
- **THEN** this architecture SHALL ensure the platform remains domain-agnostic while supporting industry verticals through layered extensibility

---

### Requirement: Version numbering convention
The roadmap SHALL explain the rationale behind the MAJOR.MINOR.PATCH.BUILD version format, as governed by Issues #363 and #364.

#### Scenario: Four-segment version format
- **WHEN** interpreting version numbers in this roadmap
- **THEN** the system SHALL use MAJOR.MINOR.PATCH.BUILD format per the version numbering governance decisions (Issue #363, Issue #364)
- **THEN** BUILD SHALL always be 0 in roadmap planning documents and be set at release time
- **THEN** V0.x SHALL indicate pre-production releases; V1.0+ SHALL indicate production releases

---

### Requirement: Out of scope boundaries
The roadmap SHALL explicitly define what is not a current version target.

#### Scenario: Excluded items
- **WHEN** evaluating current version scope
- **THEN** K8S deployment SHALL be excluded until V1.0+
- **THEN** TLS/secure transport SHALL be excluded until V0.6.x
- **THEN** Redis cache SHALL not be introduced before V0.5.x
- **THEN** AI vector database decisions SHALL be deferred to V0.7.x
- **THEN** third-party SDK ecosystem SHALL be excluded until V1.x+
- **THEN** MES/ERP/digital twin integration SHALL be excluded until V0.7.2.0+
- **THEN** ARM64/edge Runtime deployment SHALL be excluded until V1.0.0.0+ (Issue #177)
- **THEN** industrial mobile apps, hard real-time control, private cloud/appliance, security compliance certification, and multi-tenant SaaS SHALL be excluded until V2.x+
