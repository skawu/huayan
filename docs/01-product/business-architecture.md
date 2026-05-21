# Huayan Business Architecture

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #368

## 1. Positioning

Huayan is a model-driven industrial application platform for industrial sites and engineering delivery.

Business architecture must describe how industrial work is modeled, validated, operated, delivered, diagnosed and reused. Runtime visualization is one delivery form, not the top-level business definition.

## 2. Business Goal

Huayan turns industrial application delivery into a repeatable engineering production line:

```text
Scenario → Engineering Model → Configuration → Runtime Verification → Online Delivery → Diagnostics → Delivery Package → Reuse
```

A feature should enter the product roadmap only when it improves engineering modeling, runtime verification, field delivery, diagnostics, delivery evidence, or reusable industry assets.

## 3. Business Architecture Decision

Project Owner confirmed the following product direction:

1. Designer is an industrial application engineering IDE, not Runtime frontend.
2. Runtime separates user interaction from business execution.
3. Frontends may include PC desktop UI, tablet app and mobile app.
4. Backend services may run on the same machine, another machine or server.
5. Backend services should generally be containerized; K3S may be considered for multi-node deployment.
6. MQTT is one optional runtime communication method, not the only or mandatory method.
7. Designer must support offline engineering and online commissioning/application scenarios.
8. Designer should eventually support backend configuration and application deployment, especially when the runtime environment such as K3S has been prepared.
9. AI does not participate in runtime control. It may be used as a sensor-like data source for business judgment and may analyze runtime/historical data for diagnosis and domain knowledge accumulation.

## 4. Target Users

| User group | Primary goal | Huayan value |
|---|---|---|
| Engineering developer | Build runnable industrial applications from requirements and point lists | model-driven project creation and validation |
| Automation engineer | Configure data, actions and service behavior | DataFlow / EventFlow / backend service contracts |
| System integrator | Deliver repeatable solutions across sites | templates, deployment profiles, delivery packages |
| Field commissioning engineer | Validate online behavior and diagnose problems | Runtime diagnostics, logs, quality state, online configuration |
| Operation and maintenance user | Observe site state and historical behavior | multi-terminal frontend, diagnostics, AI-assisted analysis |
| Industry solution team | Package repeatable domain knowledge | industry objects, point templates, pages, alarms, reports |
| Platform extender | Add adapters, services, tools and AI capability | stable model and service boundaries |

## 5. Business Objects

Huayan business objects are organized around engineering delivery and runtime operation.

| Object | Meaning | Main owner |
|---|---|---|
| Project | Deliverable engineering unit | Designer / ProjectService |
| ProjectDocument | Serialized engineering fact source | ProjectModel / ProjectValidator |
| DeploymentProfile | Defines single-machine, local multi-process or multi-node deployment | Designer / deployment tooling |
| RuntimePackage | Deployable runtime artifact generated from project and profile | Designer / delivery tooling |
| Page | Interaction and display unit | Designer / frontend |
| Component | Reusable industrial UI or interaction element | component library |
| FrontendApp | PC desktop, tablet or mobile interaction endpoint | Runtime UI / client apps |
| Tag | Industrial data point or logical variable | TagService |
| DataSource | Logical source of tag values | Backend / AdapterService |
| Binding | DataFlow from data/model to frontend property | frontend + backend contract |
| Action | EventFlow from user/system event to service request | ActionService |
| Alarm | State rule and notification object | AlarmService |
| Trend / History | Time-series observation and replay object | TrendService / HistoryService |
| ServiceConfig | Backend service configuration | Designer / deployment profile |
| User / Role | Permission and audit subject | Auth / Audit service |
| Industry Template | Reusable domain package | industry package team |
| Delivery Package | files, reports, validation logs, deployment profile | delivery governance |
| AI Draft | assistant-generated proposal before validation | AI ToolRegistry / Validator |
| AI Sensor Result | AI-generated analysis result exposed as data input, not control authority | AI analysis service / TagService boundary |

## 6. Core Business Loop

```text
1. Define scenario and delivery goal
2. Select or create industry template
3. Build ProjectDocument
4. Configure pages, components, tags, bindings, actions, alarms and trends
5. Configure backend services and deployment profile
6. Validate model and deployment consistency
7. Run offline simulation or online commissioning
8. Deploy Runtime UI and backend services
9. Verify DataFlow, EventFlow, diagnostics and audit evidence
10. Export delivery assets
11. Reuse the project as a template or industry package
```

The same loop must work for offline design, online commissioning, single-machine deployment and future multi-node deployment.

## 7. Offline and Online Designer Modes


### Offline Designer

- Edit project model (tags, pages, components, bindings, actions).
- Configure protocol mappings (data source nodes, register maps).
- Design page layout and component placement.
- Configure deployment description (mode, MQTT broker, container image).
- All offline operations are local — no connection to Runtime required.

### Online Designer

- Connect to a running Runtime (single-process, separated Backend or K3S).
- View service status and diagnostic logs.
- Send configuration changes to Backend via controlled channel.
- Trigger deployment orchestration (e.g. update tag mapping, reload binding).
- Online configuration changes must pass through Backend / Deployment API.
- Designer must not bypass Runtime Backend to modify field devices or runtime control.


Designer must support two different business modes.

| Mode | Purpose | Characteristics |
|---|---|---|
| Offline engineering | Build and validate a project without field connection | local model editing, mock/static data, schema validation, package generation |
| Online commissioning | Connect to runtime backend for validation and configuration | service status, live data view, backend config update, deployment operation, diagnostics |

Offline mode is the baseline for engineering creation. Online mode is required for field commissioning and later deployment management.

## 8. Product Capability Layers

| Layer | Responsibility | Examples |
|---|---|---|
| Engineering Model | Holds the project fact source | ProjectDocument, schema, ProjectValidator |
| Engineering IDE | Creates, validates and packages the model | Designer, importers, templates, AI tools |
| Runtime Frontend | Human interaction and visual delivery | PC desktop UI, tablet app, mobile app, kiosk view |
| Runtime Backend | Executes business services | Tag, action, alarm, trend, history, audit, diagnostics |
| Communication Boundary | Connects frontend/backend/services | local API, IPC, MQTT or other reviewed method |
| Data Access | Controlled external data access | ProtocolAdapter service, mock/static sources, future protocol services |
| Deployment | Runs backend and frontend in selected profile | local process, container, K3S, server deployment |
| Delivery Governance | Makes delivery reviewable | checklist, logs, reports, version records |
| Industry Assets | Packages reusable domain knowledge | point templates, pages, alarms, acceptance checklist |
| AI Engineering | Assists generation, diagnosis and knowledge accumulation | Provider Gateway, ContextBuilder, ToolRegistry, analysis service |

## 9. Designer, Runtime, Backend, Template and AI Relationship

```text
Designer
  → edits ProjectDocument
  → supports offline modeling and online commissioning
  → manages templates and project assets
  → configures backend services and deployment profile
  → may deploy applications when runtime environment is prepared

Runtime Frontend
  → PC / tablet / mobile interaction endpoint
  → renders pages and components
  → sends user actions to backend services
  → displays diagnostics, alarm, trend and status

Runtime Backend Services
  → provide tag, action, alarm, trend, history, audit, diagnostics and adapter services
  → own business execution boundaries
  → may run in containers on local machine, other machine or server

Industry Templates
  → predefine objects, tags, pages, alarms, actions and delivery checklist
  → instantiate into ProjectDocument

AI Engineering and Analysis
  → reads engineering and runtime context
  → proposes modelDraft under validation flow
  → analyzes runtime and historical data
  → may expose analysis result as sensor-like data
  → must not directly control runtime execution
```

## 10. Open Core, Industry Package and Engineering Delivery Boundary

| Package | Scope | Should include | Should not include |
|---|---|---|---|
| Open core | common model, Runtime baseline, Designer baseline, validation, docs | ProjectDocument, Runtime frontend baseline, local backend baseline, mock/static data, service contracts | customer secrets, closed industry assets, commercial-only dependencies |
| Industry package | domain reusable assets | industry objects, templates, pages, alarms, checklist, reports | hidden logic outside model/service contracts |
| Engineering delivery version | project-specific deliverable | project files, deployment profile, validation reports, runtime package | unrecorded service configuration or secrets |
| Runtime deployment | running services and frontends | container/service profile, backend, frontend, diagnostics | unmanaged manual changes that cannot be traced to profile |

## 11. Version Mapping

| Version | Business objective |
|---|---|
| V0.1.0.0 | Runtime minimal trusted loop: local model load, DataFlow/EventFlow, diagnostics with mock/static data |
| V0.2.0.0 | engineering model and delivery strengthening: validation, logs, schema evolution, service boundary design |
| V0.3.0.0 | industry template, AI engineering assistant MVP and optional local service prototype |
| V1.0.0.0 | demonstrable engineering delivery loop with one runnable industry sample and delivery evidence |
| V2.x | service-oriented Runtime backend, container deployment and industry package expansion |
| V3.x | distributed Runtime topology, multi-node DataFlow/EventFlow, advanced AI and IEC 61499 mapping |

## 12. Issue Pool Mapping

| Business target | Existing issue anchor | Decision |
|---|---|---|
| Business architecture baseline | #259 / #368 | Complete through architecture re-baseline |
| Technical architecture baseline | #260 / #368 | Complete with runtime split evaluation |
| Product definition | #265 / #334 | Keep as product baseline input |
| V0.1 release gate | #338 | Keep V0.1 as minimal trusted loop, not distributed runtime |
| AI Provider / Context / Tool / MVP | #321 / #322 / #323 / #324 | Keep as V0.3 planning baseline; add runtime analysis boundary later |
| Protocol strategy | #272 / #346 | Keep protocol dependencies under governance; do not overcommit V0.1 |
| Deployment delivery | #276 | Must be reinterpreted through deployment profiles and container/K3S option |


## 13. Non-goals

- Do not define Huayan as a traditional HMI drawing tool.
- Do not make Designer the runtime frontend.
- Do not place real business execution in QML.
- Do not make MQTT the only communication mechanism without technical evaluation.
- Do not make every service a distributed microservice in V0.1.
- Do not write planned distributed capability as current implementation.
- Do not allow AI to participate directly in runtime control.

## 14. Architecture Baseline (V0.1)

### 角色定义

| 组件 | 角色 |
|------|------|
| Designer | 工业应用工程 IDE，负责工程模型编辑、页面布局、协议配置、部署编排、在线配置与环境诊断 |
| Runtime Frontend | HMI 交互层（PC/Tablet/Mobile），负责数据呈现、操作交互、告警展示，不执行业务逻辑 |
| Runtime Backend Services | 业务运行层，负责 Tag 服务、数据转发、Binding Engine、Action Executor、告警引擎、历史记录；可容器化部署 |
| ProtocolAdapter | 受控外部数据接入层，运行在 Backend 侧；QML 不直接访问设备 |
| AI Provider | AI 作为传感器和分析诊断服务接入，不参与运行控制 |

### 部署模式

| 模式 | 说明 |
|------|------|
| 单机 V0.1 | Runtime Frontend + Backend 同一进程，本地验证最小闭环 |
| 分离部署 | Frontend 与 Backend 通过 MQTT/WebSocket 通信，Backend 可容器化运行 |
| 多机/K3S | Backend 服务集群部署，Frontend 可独立运行在多个终端 |

### AI 边界

- AI 可用于工程模型辅助创建、配置建议、诊断分析。
- AI 不参与 Runtime 运行控制（不写 tag、不执行动作、不切换页面）。
- AI Provider 通过受控网关接入，不直接与 ProtocolAdapter 交互。



## 15. Architecture Baseline Conclusion

Business architecture requires Huayan to evolve toward an engineering IDE plus deployable runtime system: Designer owns modeling and delivery, frontends own interaction, backend services own business execution, deployment profiles decide single-machine or multi-node operation, and AI assists engineering and diagnosis without owning control.

The immediate next step is not code refactoring. The immediate next step is to align technical architecture and roadmap with this business structure, then split implementation tasks by version and deployment profile.
