# Runtime Frontend / Backend / MQTT Architecture

> Status: canonical-draft
> Maintainer: Project Owner
> Last updated: 2026-05-20
> Issue: #368

## 1. Decision Context

Huayan is positioned as a model-driven industrial application platform for industrial sites and engineering delivery.

Under this positioning, Runtime should not be treated as a single desktop process that owns all UI, business logic, protocol access and delivery behavior.

The target Runtime architecture is:

```text
Desktop Runtime UI = frontend / human interaction layer
Runtime Backend Services = business execution layer
MQTT Broker = runtime message boundary for local or distributed profiles
ProtocolAdapter Services = controlled external data access layer
ProjectDocument = engineering fact source
```

This document defines the target direction and staged migration path. It does not mean the current V0.1 Runtime must immediately become a microservice system.

## 2. Architecture Goals

The Runtime architecture must support:

- local demo and developer verification,
- single-machine engineering delivery,
- local multi-process deployment,
- future distributed multi-node deployment,
- clear UI/backend responsibility separation,
- isolated protocol adapters,
- service diagnostics and auditability,
- AI-assisted engineering without bypassing validation,
- deployment profiles that fit industrial sites.

## 3. Non-goals

- Do not rewrite V0.1 into a distributed system.
- Do not put real business execution inside QML.
- Do not use MQTT as an untyped global string bus.
- Do not introduce MQTT dependencies before dependency review.
- Do not select a broker implementation in this document.
- Do not claim field-ready distributed deployment before validation.

## 4. Logical Architecture

```text
┌──────────────────────────────────────────────┐
│ Runtime UI Frontend                           │
│ - Qt/QML desktop shell                        │
│ - pages / components / interaction            │
│ - diagnostics view                            │
└───────────────┬──────────────────────────────┘
                │ UI commands / subscriptions
                │
┌───────────────▼──────────────────────────────┐
│ MQTT or Local Message Boundary                │
│ - topic convention                            │
│ - message schema                              │
│ - QoS / retained / ack rules                  │
└───────────────┬──────────────────────────────┘
                │
┌───────────────▼──────────────────────────────┐
│ Runtime Backend Services                      │
│ - Project / Tag / Binding / Action            │
│ - Alarm / Trend / History                     │
│ - Diagnostics / Audit                         │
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

| Area | Runtime UI Frontend | Runtime Backend Services |
|---|---|---|
| Page rendering | Owns | Provides model snapshot and updates |
| Component interaction | Owns UI events | Validates and executes action requests |
| Tag value display | Subscribes and renders | Owns values, quality, timestamp |
| Protocol access | Not allowed | Adapter services only |
| Alarm / trend logic | Displays | Owns rules, state, sampling |
| History query | Displays result | Owns query boundary |
| Diagnostics | Displays | Produces health and diagnostic records |
| Audit | Displays or exports | Records actions and service events |
| Secrets | Not allowed | Deployment profile / service config boundary |

## 6. MQTT Boundary

MQTT is the preferred target boundary for local-multiprocess and distributed runtime profiles.

It should be used for:

- value updates,
- quality updates,
- alarm state updates,
- command requests,
- command acknowledgement,
- service health,
- diagnostics events,
- runtime node status.

It should not be the main channel for:

- large project package transfer,
- binary assets,
- large history query pages,
- secret exchange,
- hard real-time control,
- arbitrary untyped RPC.

## 7. Topic Convention Draft

Topic rules must be versioned and deployment-profile aware.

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
```

Rules:

- `projectId` comes from ProjectDocument or deployment package.
- `runtimeId` identifies a runtime instance.
- `nodeId` identifies a node in distributed profiles.
- tag topics are data updates, not command channels.
- command requests must have acknowledgement topics.
- service health topics must be observable by diagnostics.

## 8. Message Schema Draft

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
    "quality": "Good"
  }
}
```

### Action Request Message

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "demo-project",
  "runtimeId": "runtime-local",
  "source": "RuntimeUI",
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

## 9. QoS and Retained Draft Rules

| Message type | Suggested QoS | Retained | Notes |
|---|---:|---|---|
| tag value | 0 or 1 | optional | retained may help UI late join, but must not hide stale values |
| tag quality | 1 | yes | quality should be visible after UI reconnect |
| action request | 1 | no | request must use requestId |
| action ack | 1 | short-lived/no | ack should not be treated as long-term state |
| alarm state | 1 | yes | latest alarm state should be visible |
| service health | 1 | yes | diagnostics needs latest health |
| diagnostics event | 0 or 1 | no | stream-style events |
| node status | 1 | yes | distributed profile needs latest status |

These are draft defaults and must be validated by implementation spikes.

## 10. Deployment Profiles

### 10.1 embedded-single-process

```text
Runtime UI + Backend Services in one process or one tightly coupled application
```

Use for V0.1 minimal trusted loop, demos and local tests.

### 10.2 local-multiprocess

```text
Runtime UI process
Runtime Backend process
Adapter process if needed
Local MQTT Broker
```

Use for engineering delivery when service isolation and restartability are needed on one machine.

### 10.3 distributed-multinode

```text
Runtime UI node(s)
Backend service node(s)
Adapter node(s)
Shared or clustered MQTT broker
```

Use for later industrial site deployment. Requires stronger security, service health, deployment profile and diagnostics.

## 11. Startup and Ownership

A deployment profile should define:

- which process starts the broker,
- which process loads ProjectDocument,
- where deployment config is stored,
- which services are mandatory,
- how service health is checked,
- how UI behaves when backend is unavailable,
- how command timeout and ack failure are displayed,
- where logs and audit records are stored.

These details are not fully decided yet and must become follow-up architecture tasks.

## 12. Open Questions for Project Owner

The following details need Project Owner confirmation before implementation tasks are opened:

1. Should the local MQTT broker be embedded with Runtime package, shipped as an external service, or left to deployment configuration?
2. Should Runtime UI be allowed to start/stop backend services, or only connect to them?
3. Should the first local-multiprocess profile target desktop PC first, embedded Linux first, or both?
4. Should command/action messages support request-response only, or also long-running operation progress?
5. Which runtime services must be mandatory in V0.2 and which can remain planned?
6. Is MQTT the only runtime message boundary, or should local IPC remain a first-class alternative for single-machine deployment?

## 13. Version Roadmap

| Version | Architecture target |
|---|---|
| V0.1.0.0 | single-process or compact local runtime loop |
| V0.2.0.0 | service boundary and message schema design |
| V0.3.0.0 | local-multiprocess prototype or limited broker-backed spike |
| V1.0.0.0 | stable local delivery profile and diagnostics |
| V2.x | distributed runtime node and service profile |

## 14. Conclusion

Runtime should move toward frontend/backend separation. The desktop application should focus on human interaction and diagnostics. Backend services should own business execution. MQTT should be the target message boundary for local-multiprocess and distributed profiles.

The correct path is staged architecture migration, not immediate microservice rewriting.
