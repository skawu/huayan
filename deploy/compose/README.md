# Docker Compose — Microservice Orchestration (V0.5.0.0)

> Status: active development
> Target: 5-service stack with MQTT service discovery

This directory provides a Docker Compose stack for the Huayan platform's
microservice orchestration mode (V0.5.0.0). All services communicate over
MQTT and publish heartbeat/health information via the `_sys/discovery/`
and `_sys/health/` topic tree.

## Services

| # | Service | Image / Build | Ports | Description |
|---|---------|--------------|-------|-------------|
| 1 | `mosquitto` | `eclipse-mosquitto:2.0` | 1883 (MQTT), 9001 (WS) | MQTT broker |
| 2 | `huayan-realtime` | `deploy/compose/realtime.Dockerfile` | — | C++ real-time data service |
| 3 | `huayan-modbus-gateway` | `gateways/modbus/Dockerfile` | — | Modbus TCP → Sparkplug B |
| 4 | `huayan-opcua-gateway` | `gateways/opcua/Dockerfile` | — | OPC UA → Sparkplug B |
| 5 | `huayan-project-service` | `deploy/compose/project-mgmt.Dockerfile` | 8081 | C++ project management REST API |

## Usage

```bash
# Build and start all services
docker compose -f deploy/compose/docker-compose.yml up -d

# Check logs
docker compose -f deploy/compose/docker-compose.yml logs -f

# Check specific service
docker compose -f deploy/compose/docker-compose.yml logs huayan-realtime

# Stop the stack
docker compose -f deploy/compose/docker-compose.yml down

# Stop and clean volumes
docker compose -f deploy/compose/docker-compose.yml down -v
```

## Service Discovery

Each service publishes a heartbeat JSON message on `_sys/discovery/{name}`
every 30 seconds:

```json
{
  "name": "huayan-realtime",
  "version": "0.5.0.0",
  "status": "ok",
  "timestamp": 1712345678000,
  "health_endpoint": "_sys/health/huayan-realtime"
}
```

Health check requests can be sent to `_sys/health/{name}` and the service
responds with:

```json
{
  "status": "ok",
  "uptime": 3600,
  "version": "0.5.0.0",
  "timestamp": 1712345678000
}
```

### Verify Discovery

```bash
# Listen to all discovery heartbeats
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_sub -t "_sys/discovery/#" -h mosquitto -v

# Query a specific service health
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_pub -t "_sys/health/huayan-realtime" -m "" -h mosquitto
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_sub -t "_sys/health/huayan-realtime" -C 1 -W 5 -h mosquitto
```

## Startup Order

Services start in this order (enforced via `depends_on` + `condition: service_healthy`):

1. `mosquitto` — MQTT broker (all services depend on this)
2. `huayan-realtime`, `huayan-modbus-gateway`, `huayan-opcua-gateway`,
   `huayan-project-service` — start in parallel once Mosquitto is healthy

## Network

All services are on the `huayan-net` bridge network.

## Prerequisites

### PostgreSQL

The project management service requires a PostgreSQL database. Use the
existing `huayan-pg` container:

```bash
docker run -d \
  --name huayan-pg \
  --network huayan-net \
  -e POSTGRES_USER=huayan \
  -e POSTGRES_PASSWORD=huayan123 \
  -e POSTGRES_DB=huayan_projects \
  -p 5432:5432 \
  postgres:16-alpine
```

### Protocol Simulators

The Modbus and OPC UA gateways expect protocol simulators. These are
defined in `gateways/docker-compose.yml` and can be started alongside:

```bash
cd gateways && docker compose up -d modbus-simulator opcua-simulator
```

## Reference

- [Deployment Architecture](../../docs/03-architecture/deployment-architecture.md)
- [Runtime Frontend/Backend/MQTT Architecture](../../docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md)
