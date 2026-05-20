# Huayan Technical Architecture

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #368

## 1. Positioning

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

The technical architecture must support model authoring, runtime verification, backend business services, deployment profiles, diagnostics, delivery evidence, and future distributed runtime nodes.

Core decision:

```text
ProjectDocument = engineering fact source
Runtime UI = interaction frontend
Runtime Backend Services = business execution layer
Message/API contracts = boundary between frontend, backend and adapters
```

## 2. Target Architecture

```text
Designer / AI Draft Tools
        ↓
ProjectDocument / ProjectModel / ProjectValidator
        ↓
Runtime UI Frontend
        ↔ Runtime Backend Services
        ↔ Data Access / Adapter Services
        ↔ Diagnostics / Audit / Delivery Services
```

The current V0.1 Runtime may remain local and compact. The target architecture defines service boundaries early so future refactoring can be staged.

## 3. Architecture Layers

| Layer | Responsibility |
|---|---|
| Engineering Model | ProjectDocument, schema, validation and model versioning |
| Authoring | Designer, template tools, importers and AI model drafts |
| Runtime UI Frontend | Pages, components, user interaction and diagnostics view |
| Runtime Backend Core | tag, binding, action, alarm, trend, history and diagnostic services |
| Message/API Boundary | structured communication between UI and backend services |
| Data Access | protocol adapters, mock/static data and future external services |
| Deployment Profile | single-process, local-multiprocess and distributed profiles |
| Governance | validation, release gate, dependency review and delivery records |

## 4. ProjectDocument Rules

ProjectDocument remains the single engineering fact source.

- Designer edits ProjectDocument.
- AI produces modelDraft only.
- modelDraft must be applied to a project copy, validated, previewed as diff, then confirmed.
- Runtime loads ProjectDocument into runtime state.
- Runtime UI renders model-derived pages and components.
- Backend services own running data, service state and diagnostic output.
- Service configuration should be represented by the model or deployment profile.

## 5. Runtime UI Frontend

Runtime UI is responsible for:

- loading the runtime package,
- rendering pages and components,
- displaying values, quality, alarms and diagnostics,
- collecting user interaction,
- sending action requests to backend services,
- showing acknowledgement, result or error state.

Runtime UI should not own protocol access, storage access or business execution rules.

## 6. Runtime Backend Services

Target service groups:

| Service | Responsibility |
|---|---|
| ProjectService | load and expose model snapshot |
| TagService | current values, quality and timestamp |
| BindingService | model-to-UI binding updates |
| ActionService | action request, routing and acknowledgement |
| AlarmService | alarm rule evaluation and state |
| TrendService | recent trend data and sampling |
| HistoryService | historical data boundary |
| AdapterService | controlled external data access |
| DiagnosticsService | health, logs and service readiness |
| AuditService | operation and delivery evidence records |

Services may be in-process in early versions and separated later by deployment profile.

## 7. DataFlow and EventFlow

### DataFlow

```text
Mock / Static / Adapter Source
    → AdapterService or DataSourceProvider
    → TagService
    → BindingService
    → Runtime UI property update
```

### EventFlow

```text
Runtime UI Event
    → Action request
    → ActionService
    → validation / routing
    → tag write, page switch, service request or log
    → result / acknowledgement / diagnostic record
```

DataFlow and EventFlow must stay separate so telemetry, commands, diagnostics and audit records remain clear.

## 8. MQTT-first Runtime Boundary

MQTT is the preferred target runtime message bus for local-multiprocess and distributed profiles.

Architecture decision:

```text
V0.1 keeps direct or in-process path.
V0.2 defines service contracts and message schema.
V0.3 may introduce local broker-backed prototype.
V1+ may expand to multi-node deployment.
```

MQTT use must be contract-driven: topic naming, message schema, QoS rule, command acknowledgement, retained-state rule and versioning must be defined before implementation.

## 9. Deployment Profiles

| Profile | Description | Target stage |
|---|---|---|
| embedded-single-process | UI and backend in one process or tightly coupled local modules | V0.1 / V0.2 |
| local-multiprocess | UI, backend, adapter services and broker on one machine | V0.2 / V0.3 |
| distributed-multinode | UI, backend and adapter nodes across machines | V1+ |
| headless-runtime-node | backend services without UI | V2+ |
| engineering-simulation | mock/static data and replay for validation | V0.1+ |

## 10. Migration Strategy

| Stage | Goal |
|---|---|
| Stage 0 | keep V0.1 minimal trusted Runtime loop |
| Stage 1 | define service contracts and message schemas |
| Stage 2 | introduce local backend boundary |
| Stage 3 | isolate adapter services |
| Stage 4 | introduce local broker-backed profile |
| Stage 5 | support multi-node runtime profile |

## 11. Risks and Mitigation

| Risk | Mitigation |
|---|---|
| Over-splitting services too early | keep V0.1 compact and profile-based |
| Unstructured messaging | define topic/schema/ack/versioning before code |
| UI retaining business rules | move execution gradually into backend services |
| Missing diagnostics | make diagnostics a baseline service |
| Dependency risk | review MQTT client/broker before adoption |

## 12. Relationship with V0.1

This architecture does not require V0.1 to become distributed.

V0.1 remains focused on:

- ProjectDocument loading,
- DataFlow and EventFlow minimal loop,
- mock/static data validation,
- diagnostics and local tests,
- Runtime minimal demo.

## 13. Follow-up Issue Candidates

1. Runtime service boundary specification.
2. MQTT topic and message schema specification.
3. Runtime deployment profile specification.
4. Local multiprocess runtime spike.
5. Adapter service isolation design.
6. Diagnostics and heartbeat contract.
7. MQTT dependency review.

## 14. Conclusion

The preferred target technical architecture is a frontend/backend separated Runtime with service-oriented backend and MQTT-governed message boundary.

Implementation must be staged. The architecture is a direction and contract baseline, not an immediate code rewrite.
