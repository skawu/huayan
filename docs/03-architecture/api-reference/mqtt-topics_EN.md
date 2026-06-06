> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/03-architecture/api-reference/mqtt-topics.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan MQTT Topics Reference

Huayan uses MQTT as the backbone protocol for real-time data transport. This document describes all known topic trees, message payload formats, and QoS levels.

---

## 1. Tag Data Topics

### Topic Pattern

```
huayan/v1/tags/{area}/{device}/{tag}
```

- Purpose: Publish real-time tag data (data acquisition layer to subscribers)
- QoS: 2 (guaranteed delivery)
- Retain: No

### Payload Format

```json
{
  "value": 23.5,
  "quality": 0,
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

### Field Reference

| Field | Type | Description |
|-------|------|-------------|
| value | double | Current numeric value |
| quality | int | Quality stamp: 0=Good, 1=Bad, 2=Uncertain |
| timestamp | string (ISO 8601) | Data generation timestamp |

### Examples

```
Topic: huayan/v1/tags/gas/zone_a/methane
Payload: {"value": 12.8, "quality": 0, "timestamp": "2026-06-01T12:00:00.000Z"}

Topic: huayan/v1/tags/ventilation/main_fan/speed
Payload: {"value": 1450.0, "quality": 0, "timestamp": "2026-06-01T12:00:00.000Z"}

Topic: huayan/v1/tags/drainage/pump_a/flow
Payload: {"value": 320.5, "quality": 1, "timestamp": "2026-06-01T11:59:30.000Z"}
```

### Routing Key Conventions

| Field | Description |
|-------|-------------|
| area | Area identifier, e.g. `gas`, `ventilation`, `drainage` |
| device | Device identifier, e.g. `zone_a`, `main_fan`, `pump_a` |
| tag | Measurement point, e.g. `methane`, `speed`, `flow`, `pressure`, `temperature` |

---

## 2. Action/Command Topics

### Topic Pattern

```
huayan/v1/action/{area}/{device}/{tag}
```

- Purpose: Send control commands (from Runtime / operator to device layer)
- QoS: 2
- Retain: No

### Payload Format

```json
{
  "value": 50.0,
  "action_type": "setpoint",
  "source": "operator",
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

### Action Types

| Type | Description |
|------|-------------|
| setpoint | Write a setpoint value |
| toggle | Toggle state (0/1) |
| pulse | Send a pulse |
| ramp | Ramp control (stops when target reached) |

---

## 3. Event Topics

### Topic Pattern

```
huayan/v1/events/{type}/{source}
```

- Purpose: Publish system events, alarm events, device events
- QoS: 2 (critical events) or 1 (notification events)
- Retain: No

### Event Types

| type | Description |
|------|-------------|
| alarm | Alarm raise/acknowledge/clear events |
| device | Device connect/disconnect events |
| system | System-level events (service start/stop, etc.) |

### Example

```
Topic: huayan/v1/events/alarm/gas_monitoring
Payload: {
  "event_id": "alarm-001",
  "type": "raised",
  "tag": "gas/zone_a/methane",
  "severity": "critical",
  "value": 98.5,
  "threshold": 90.0,
  "description": "Methane concentration exceeded",
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

---

## 4. Service Discovery Topics

### Heartbeat Publication

```
_sys/discovery/{service_name}
```

- Purpose: Service heartbeat, publish metadata
- QoS: 1
- Retain: Yes (MQTT auto-expires stale messages)

### Payload Format

```json
{
  "service": "ai-service",
  "host": "192.168.1.10",
  "port": 5000,
  "status": "running",
  "version": "0.1.0",
  "uptime_seconds": 3600,
  "last_seen": "2026-06-01T12:00:00.000Z"
}
```

### Health Request/Response

Request:
```
_sys/health/{service_name}/request
```

Response:
```
_sys/health/{service_name}
```

- Purpose: On-demand health check; subscriber sends request, service sends response
- QoS: 1
- Retain: No

#### Request Payload

```json
{
  "request_id": "req-001",
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

#### Response Payload

```json
{
  "request_id": "req-001",
  "service": "project-mgmt",
  "status": "healthy",
  "checks": {
    "database": "connected",
    "memory": "ok"
  },
  "timestamp": "2026-06-01T12:00:00.000Z"
}
```

---

## 5. Topic Summary

| Topic Pattern | Direction | QoS | Purpose |
|--------------|-----------|-----|---------|
| `huayan/v1/tags/{area}/{device}/{tag}` | Device -> Runtime | 2 | Real-time tag data |
| `huayan/v1/action/{area}/{device}/{tag}` | Runtime -> Device | 2 | Control commands |
| `huayan/v1/events/{type}/{source}` | System -> Subscribers | 1-2 | Event notifications |
| `_sys/discovery/{service}` | Service -> Discovery | 1 | Heartbeat/metadata |
| `_sys/health/{service}/request` | Checker -> Service | 1 | Health check request |
| `_sys/health/{service}` | Service -> Checker | 1 | Health check response |

---

## 6. MQTT Connection Parameters

| Parameter | Default |
|-----------|---------|
| Broker address | tcp://localhost:1883 |
| Client ID | huayan-{service_name}-{randomSuffix} |
| CleanSession | false (persistent session) |
| KeepAlive | 60 seconds |
| AutoReconnect | true (exponential backoff) |
