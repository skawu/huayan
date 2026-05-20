# Huayan Business Architecture

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #368

## 1. Positioning

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

Business architecture must therefore describe how industrial work is modeled, validated, operated, delivered, and reused. Runtime visualization is one delivery form, not the top-level business definition.

## 2. Business Goal

Huayan turns industrial application delivery into a repeatable engineering production line:

```text
Scenario → Engineering Model → Data / Event / Action → Runtime Verification → Diagnostics → Delivery Package → Reuse
```

A feature should enter the product roadmap only when it can improve at least one of these links.

## 3. Target Users

| User group | Primary goal | Huayan value |
|---|---|---|
| Engineering developer | Build a runnable industrial application from requirements and point lists | Model-driven project creation and validation |
| Automation engineer | Connect field data, define actions, verify behavior | DataFlow / EventFlow / diagnostic loop |
| System integrator | Deliver repeatable industry solutions | Templates, delivery package, reusable assets |
| Field commissioning engineer | Verify that the delivered system runs correctly | Runtime diagnostics, logs, quality state, checklists |
| Industry solution team | Package repeatable domain knowledge | Industry model, point templates, pages, alarms, reports |
| Platform extender | Add adapters, services, tools, and AI capabilities | Stable model and service boundaries |

## 4. Business Objects

Huayan business objects are organized around engineering delivery, not screen drawing.

| Object | Meaning | Main owner |
|---|---|---|
| Project | Deliverable engineering unit | Designer / Backend Services |
| ProjectDocument | Serialized fact source of the project | ProjectModel / Validator |
| Page | Runtime interaction and display unit | Designer / Runtime UI |
| Component | Reusable industrial interaction or display element | Component library |
| Tag | Industrial data point or logical variable | TagService / Backend |
| DataSource | Logical source of tag values | Backend / Adapter Service |
| Binding | DataFlow from tag/model to UI property | Runtime UI + Backend contract |
| Action | EventFlow from user/system event to command or model update | Runtime UI + Backend command service |
| Alarm | State rule and notification object | Alarm service |
| Trend / History | Time-series observation and replay object | History service |
| User / Role | Permission and audit subject | Auth / Audit service |
| Industry Template | Reusable domain package | Industry package team |
| Delivery Package | Files, reports, validation logs, runtime profile | Delivery governance |
| AI Draft | Assistant-generated proposal before validation | AI ToolRegistry / Validator |

## 5. Core Business Loop

```text
1. Define scenario and delivery goal
2. Create or import point list and industry objects
3. Build ProjectDocument
4. Configure pages, components, bindings, actions, alarms and trends
5. Validate model consistency
6. Run Runtime profile
7. Verify DataFlow / EventFlow / diagnostics
8. Export delivery assets and acceptance evidence
9. Reuse the project as an industry template or package
```

The loop must remain valid for local single-machine delivery and future distributed deployment.

## 6. Product Capability Layers

| Layer | Responsibility | Examples |
|---|---|---|
| Engineering Model | Holds the project fact source | ProjectDocument, schema, ProjectValidator |
| Engineering Authoring | Creates and edits the model | Designer, importers, template wizard, AI draft tools |
| Runtime Interaction | Human-machine interaction and visual delivery | Desktop Runtime UI, kiosk mode, diagnostic view |
| Runtime Backend | Executes business services | Tag, binding, action, alarm, trend, audit, history |
| Data Access | Connects external systems through controlled boundaries | ProtocolAdapter Service, mock/static sources, future OPC UA / MQTT adapters |
| Delivery Governance | Makes project delivery reviewable | checklist, logs, reports, version records |
| Industry Assets | Packages reusable industry knowledge | point templates, pages, alarms, acceptance checklist |
| AI Engineering | Assists generation, checking, and documentation | Provider Gateway, ContextBuilder, ToolRegistry, ResultValidator |

## 7. Designer, Runtime, Backend, Template, AI Relationship

```text
Designer
  → edits ProjectDocument
  → manages templates and project assets
  → previews model consistency

Runtime UI
  → loads a ProjectDocument or runtime package
  → renders pages and components
  → sends user actions to backend services
  → displays diagnostics and status

Runtime Backend Services
  → provide tag, action, alarm, trend, history, audit and adapter services
  → own business execution boundaries
  → expose controlled message/API contracts

Industry Templates
  → predefine objects, tags, pages, alarms, actions and delivery checklist
  → instantiate into ProjectDocument

AI Engineering Assistant
  → reads context
  → proposes modelDraft
  → requires apply → validate → diff → human confirmation
```

## 8. Open Core, Industry Package and Engineering Delivery Boundary

| Package | Scope | Should include | Should not include |
|---|---|---|---|
| Open core | Common model, Runtime baseline, Designer baseline, validation, docs | ProjectDocument, Runtime UI, local backend baseline, mock/static data, plugin contracts | Customer secrets, closed industry assets, commercial-only dependencies |
| Industry package | Domain reusable assets | industry objects, templates, pages, alarms, checklists | core engine changes without upstreaming contracts |
| Engineering delivery version | Project-specific deliverable | project files, deployment profile, validation reports, runtime package | hidden logic outside model and service contracts |

## 9. Business Architecture Decision

Huayan should not continue as a monolithic desktop-only application. The business architecture requires a clear split between:

```text
Authoring / Interaction Frontend
Business Execution Backend
Reusable Engineering Model
Deployable Runtime Profile
```

This is necessary because the same engineering model must support:

- local demo and development,
- single-machine engineering delivery,
- embedded edge deployment,
- future multi-node industrial deployment,
- AI-assisted generation and validation.

## 10. Version Mapping

| Version | Business objective |
|---|---|
| V0.1.0.0 | Runtime minimal trusted loop: load model, verify DataFlow/EventFlow, diagnostics with mock/static data |
| V0.2.0.0 | Engineering model and delivery strengthening: validation, logs, schema evolution, delivery package |
| V0.3.0.0 | Industry template and AI engineering assistant MVP |
| V1.0.0.0 | Demonstrable engineering delivery loop with one runnable industry sample and delivery evidence |
| V2.x | Service-oriented Runtime backend and industry package expansion |
| V3.x | Distributed Runtime topology, cross-node DataFlow/EventFlow, advanced AI and IEC 61499 mapping |

## 11. Issue Pool Mapping

| Business target | Existing issue anchor | Decision |
|---|---|---|
| Business architecture baseline | #259 / #368 | Complete through this architecture re-baseline |
| Technical architecture baseline | #260 / #368 | Complete together with runtime split evaluation |
| Product definition | #265 / #334 | Keep as product baseline input |
| V0.1 release gate | #338 | Keep V0.1 as minimal trusted loop, not distributed runtime |
| AI Provider / Context / Tool / MVP | #321 / #322 / #323 / #324 | Keep as V0.3 planning baseline |
| Protocol strategy | #272 / #346 | Keep protocol dependencies under governance; do not overcommit V0.1 |
| Deployment delivery | #276 | Must be reinterpreted through runtime deployment profiles |

## 12. Non-goals

- Do not define Huayan as a traditional HMI drawing tool.
- Do not make AI a general chatbot detached from engineering models.
- Do not place real business execution in QML.
- Do not make every service a distributed microservice in V0.1.
- Do not write planned distributed capability as current implementation.

## 13. Architecture Baseline Conclusion

Business architecture requires Huayan to evolve from a desktop Runtime shell toward a model-driven engineering platform with separated interaction, backend business services, controlled data access, and deployable profiles.

The immediate next step is not code refactoring. The immediate next step is to align the technical architecture and roadmap with this business structure, then split implementation tasks by version and deployment profile.
