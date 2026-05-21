# Runtime Frontend / Backend / Communication Architecture

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #368

## 1. Decision Context

Huayan is positioned as a model-driven industrial application platform for industrial sites and engineering delivery.

Under this positioning, Runtime should not be treated as a single desktop process that owns all user interaction, business logic, protocol access and deployment behavior.

Project Owner confirmed the target Runtime direction:

```text
Runtime Frontend = human interaction layer
Runtime Backend Services = business execution layer
Communication Boundary = optional and deployment-profile dependent
ProtocolAdapter Services = controlled external data access layer
ProjectDocument = engineering fact source
DeploymentProfile = how the runtime application is deployed
```

MQTT is an important candidate communication method, but it is not the only or mandatory method.

This document defines target direction and staged migration path. It does not mean the current V0.1 Runtime must immediately become a microservice system.

## 2. Architecture Goals

The Runtime architecture must support:

- local demo and developer verification,
- single-machine engineering delivery,
- local multi-process deployment,
- container-based backend deployment,
- future K3S-assisted multi-node deployment,
- clear frontend/backend responsibility separation,
- PC desktop, tablet and mobile interaction clients,
- isolated protocol adapters,
- service diagnostics and auditability,
- online commissioning and backend configuration through Designer,
- AI-assisted analysis and diagnosis without runtime control authority,
- deployment profiles that fit industrial sites.

## 3. Non-goals

- Do not rewrite V0.1 into a distributed system.
- Do not put real business execution inside QML.
- Do not make MQTT the only runtime communication mechanism before evaluation.
- Do not introduce MQTT dependencies before dependency review.
- Do not select a broker implementation in this document.
- Do not claim K3S or distributed deployment is implemented.
- Do not allow AI to directly execute runtime control actions.

## 4. Logical Architecture

```text
┌──────────────────────────────────────────────┐
│ Runtime Frontend(s)                           │
│ - PC desktop UI                               │
│ - tablet / mobile app                         │
│ - kiosk / diagnostics console                 │
└───────────────┬──────────────────────────────┘
                │ UI subscriptions / action requests
                │
┌───────────────▼──────────────────────────────┐
│ Communication Boundary                        │
│ - direct call / local IPC / local API          │
│ - MQTT or other reviewed message mechanism     │
│ - schema / ack / stale-data rules              │
└───────────────┬──────────────────────────────┘
                │
┌───────────────▼──────────────────────────────┐
│ Runtime Backend Services                      │
│ - Project / Tag / Binding / Action            │
│ - Alarm / Trend / History                     │
│ - Diagnostics / Audit / Deployment            │
└───────────────┬──────────────────────────────┘
                │
┌───────────────▼──────────────────────────────┐
│ Data Access and Adapter Services              │
│ - Mock / Static                               │
│ - ProtocolAdapter services                    │
│ - future external service bridges             │
└──────────────────────────────────────────────┘
```

## 5. Responsibility Split

| Area | Runtime Frontend | Runtime Backend Services |
|---|---|---|
| Page rendering | owns | provides model snapshot and updates |
| Component interaction | owns UI events | validates and executes action requests |
| Tag value display | subscribes and renders | owns values, quality, timestamp and stale semantics |
| Protocol access | not allowed | adapter services only |
| Alarm / trend logic | displays | owns rules, state and sampling |
| History query | displays result | owns query boundary |
| Diagnostics | displays | produces health and diagnostic records |
| Audit | displays or exports | records actions and service events |
| Backend configuration | requested through Designer or controlled UI | validates and applies controlled configuration changes |
| Deployment status | displays | owns deployment/service lifecycle state |
| Secrets | not allowed | deployment profile / service config boundary |



## 6. Designer Relationship

Designer is not Runtime frontend. It is the engineering IDE.

Designer must support:

| Capability | Meaning |
|---|---|
| offline engineering | edit ProjectDocument, validate model, generate runtime package without field connection |
| online commissioning | connect to backend services, inspect live status, verify data and actions |
| backend configuration | update controlled backend configuration through validated model/profile changes |
| application deployment | deploy Runtime frontend/backend package when target environment is prepared |
| K3S assistance | help deploy application to prepared K3S environment in later stages |

Designer must not silently modify a running backend outside validation, audit and rollback boundaries.
## 7. Component Boundary (V0.1 Baseline)

### Designer 边界

- 工程模型编辑（ProjectDocument schema）。
- 页面布局（QML 页面结构、组件放置）。
- 协议配置（数据源节点、点位映射）。
- 部署编排（部署模式选择、容器配置）。
- 在线配置（运行态参数调整）。
- 环境诊断（连接测试、日志查看）。
- Designer **不做** Runtime 运行时页面渲染。

### Runtime Frontend 边界

- 数据呈现（绑定的 tag 值显示）。
- 操作交互（按钮动作触发、页面切换）。
- 告警展示（告警列表、告警确认）。
- HMI 仅通过 Backend 获取数据，不直接访问设备。
- Frontend **不做**业务逻辑计算、不对设备直接读写。

### Runtime Backend Services 边界

- TagService：tag 值管理、刷新、持久化。
- BindingEngine：tag 值到 UI Property 的映射。
- ActionExecutor：接收 UI 动作并转换到后端操作。
- ProtocolAdapter：设备协议适配（Modbus 等）。
- 告警引擎：条件判断与告警生成。
- 历史记录：数据归档与趋势查询。
- Backend **可容器化**，支持单机/多机/K3S 部署。
- Backend **不直接渲染 UI**。

### Communication 边界

- 单机模式：Frontend 与 Backend 通过进程内调用通信。
- 分离模式：通过 MQTT/WebSocket 通信，MQTT 消息定义需包含 topic 和 payload schema。
- 集群模式：Backend 内部服务间通过 MQTT/NATS 通信，Frontend 连接 MQTT Broker。
- MQTT 是首选的通信机制，但不是唯一默认总线。技术选型按部署模式和性能需求决定。


## 8. Communication Boundary Options

Communication between frontends and backend services, and between backend services themselves, is mandatory. The exact mechanism is profile-dependent.

| Option | Suitable profile | Notes |
|---|---|---|
| direct call / in-process event | embedded-single-process | simplest V0.1 path |
| local IPC | local-multiprocess | useful for same-machine high-frequency local communication |
| local API | local/container deployment | useful for request/response configuration and management |
| MQTT | local-multiprocess / distributed | useful for pub/sub data, status and multi-node expansion |
| hybrid | practical deployment | likely combination of API + message bus |

MQTT should be evaluated seriously, but not assumed as the only answer.

## 9. MQTT Candidate Boundary

MQTT is suitable for:

- value updates,
- quality updates,
- alarm state updates,
- command/action requests where ack is defined,
- command/action acknowledgement,
- service health,
- diagnostics events,
- runtime node status,
- AI analysis result publication when treated as data input.

MQTT should not be the main channel for:

- large project package transfer,
- binary assets,
- large history query pages,
- secret exchange,
- hard real-time control,
- arbitrary untyped RPC.

## 10. Topic Convention Draft

If MQTT is selected for a deployment profile, topic rules must be versioned and deployment-profile aware.

Draft convention:

```text
huayan/{projectId}/{runtimeId}/tags/{tagName}/value
huayan/{projectId}/{runtimeId}/tags/{tagName}/quality
huayan/{projectId}/{runtimeId}/actions/{actionId}/request
huayan/{projectId}/{runtimeId}/actions/{actionId}/ack
huayan/{projectId}/{runtimeId}/alarms/{alarmId}/state
huayan/{projectId}/{runtimeId}/services/{serviceName}/health
huayan/{projectId}/{runtimeId}/diagnostics/events
huayan/{projectId}/{runtimeId}/nodes/{nodeId}/status
huayan/{projectId}/{runtimeId}/ai/{analysisId}/result
```

Rules:

- `projectId` comes from ProjectDocument or deployment package.
- `runtimeId` identifies a runtime instance.
- `nodeId` identifies a node in distributed profiles.
- tag topics are data updates, not command channels.
- command requests must have acknowledgement topics.
- service health topics must be observable by diagnostics.
- AI analysis topics are data input topics, not control topics.

## 11. Message Schema Draft

All runtime messages should include common fields:

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "demo-project",
  "runtimeId": "runtime-local",
  "source": "TagService",
  "timestamp": "2026-05-20T00:00:00Z",
  "payload": {}
}
```

### Tag Value Message

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "demo-project",
  "runtimeId": "runtime-local",
  "source": "TagService",
  "timestamp": "2026-05-20T00:00:00Z",
  "payload": {
    "tag": "pressure_out",
    "value": 1.25,
    "dataType": "double",
    "quality": "Good",
    "stale": false
  }
}
```

### Action Request Message

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "demo-project",
  "runtimeId": "runtime-local",
  "source": "RuntimeFrontend",
  "timestamp": "2026-05-20T00:00:00Z",
  "payload": {
    "requestId": "req-001",
    "actionId": "start-pump",
    "type": "writeTag",
    "target": "pump_start_cmd",
    "value": true
  }
}
```

### Action Ack Message

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "demo-project",
  "runtimeId": "runtime-local",
  "source": "ActionService",
  "timestamp": "2026-05-20T00:00:01Z",
  "payload": {
    "requestId": "req-001",
    "actionId": "start-pump",
    "status": "accepted",
    "message": "Action accepted by runtime backend"
  }
}
```

### AI Analysis Result Message

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "demo-project",
  "runtimeId": "runtime-local",
  "source": "AIAnalysisService",
  "timestamp": "2026-05-20T00:00:02Z",
  "payload": {
    "analysisId": "belt-anomaly-001",
    "result": "possible_abnormal_load",
    "confidence": 0.82,
    "inputWindow": "last_5_minutes"
  }
}
```

AI analysis result is a data input. It does not execute runtime control.

## 12. Stale Data and Consistency
### Data Timeliness Principles

1. Tag value must carry timestamp, quality, source and sequence metadata.
2. Frontend must distinguish fresh / stale / bad / offline values in display.
3. Command, event and state must not share the same MQTT topic semantics.
4. Backend owns data freshness and quality decisions; Frontend displays what Backend provides.
5. When Backend connection is lost, Frontend should retain last known values and mark them as stale.
6. Stale values must not be used as action input or written back to devices.


Industrial runtime data must explicitly handle stale data.

Required concepts:

- value timestamp,
- source timestamp if available,
- receive timestamp,
- quality,
- stale flag,
- timeout policy,
- retained-value policy,
- reconnect behavior,
- UI display rule for stale values,
- action rule when required inputs are stale.

This is one of the core reasons communication boundary must be designed before implementation.

## 13. QoS and Retained Draft Rules for MQTT Profiles

| Message type | Suggested QoS | Retained | Notes |
|---|---:|---|---|
| tag value | 0 or 1 | optional | retained may help frontend late join, but must not hide stale values |
| tag quality | 1 | yes | quality should be visible after reconnect |
| action request | 1 | no | request must use requestId |
| action ack | 1 | no or short-lived | ack should not be treated as long-term state |
| alarm state | 1 | yes | latest alarm state should be visible |
| service health | 1 | yes | diagnostics needs latest health |
| diagnostics event | 0 or 1 | no | stream-style events |
| node status | 1 | yes | distributed profile needs latest status |
| AI analysis result | 1 | optional | must be marked with timestamp and confidence |

These are draft defaults and must be validated by implementation spikes.

## 14. Deployment Profiles

### 13.1 embedded-single-process

```text
Runtime frontend + backend services in one process or tightly coupled local modules
```

Use for V0.1 minimal trusted loop, demos and local tests.

### 13.2 local-multiprocess

```text
Runtime frontend process
Runtime backend process
Adapter process if needed
Optional local communication service or broker
```

Use for engineering delivery when service isolation and restartability are needed on one machine.

### 13.3 container-local

```text
Frontend application
Backend service containers
Adapter service containers
Local service network
```

Use when backend lifecycle and dependencies need clearer isolation.

### 13.4 k3s-multinode

```text
Frontend node(s)
Backend service pods
Adapter service pods
Prepared K3S runtime environment
Deployment profile managed by Designer or delivery tooling
```

Use for later multi-node industrial site deployment. This requires environment preparation, security model, diagnostics and deployment tooling.

## 15. Startup and Ownership

A deployment profile should define:

- how the backend environment is prepared,
- whether services are local processes or containers,
- whether a broker is used,
- which component loads ProjectDocument,
- where deployment config is stored,
- which services are mandatory,
- how service health is checked,
- how frontend behaves when backend is unavailable,
- how action timeout and ack failure are displayed,
- where logs and audit records are stored,
- how Designer deploys or updates the application.

These details require follow-up architecture tasks.

## 16. Version Roadmap

| Version | Architecture target |
|---|---|
| V0.1.0.0 | compact local runtime loop |
| V0.2.0.0 | service boundary and deployment profile design |
| V0.3.0.0 | local multiprocess or container-local prototype |
| V1.0.0.0 | stable local delivery profile and diagnostics |
| V2.x | K3S-assisted and distributed runtime profile |

## 17. Open Questions

Remaining questions for later confirmation:

1. Which communication method should be used first for local multiprocess prototype: local API, local IPC, MQTT or hybrid?
2. Which backend services must be mandatory in V0.2?
3. Should Designer directly deploy to K3S, or generate deployment package consumed by a separate deployer?
4. Which industrial data stale handling rule should be the default?
5. How should mobile/tablet frontends authenticate and receive runtime data?
6. Should AI analysis results be represented as normal tags, derived tags, or a separate analysis data model?

## 18. Conclusion

Runtime should move toward frontend/backend separation. Frontends should focus on human interaction. Backend services should own business execution. Communication boundary must be selected by deployment profile and evaluated technically.

MQTT is an important candidate, especially for service pub/sub and distributed profiles, but it is not the only option. The correct path is staged architecture migration, not immediate microservice rewriting.
