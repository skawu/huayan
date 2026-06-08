> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: EN
> Pair: docs/03-architecture/deployment/docker-compose-deployment.md

# Docker Compose Deployment Guide

This guide explains how to deploy the Huayan microservice stack with Docker Compose. This mode is suitable for production line deployment and integration testing environments.

## 1. Prerequisites

| Dependency | Version | Notes |
|------------|---------|-------|
| Docker Engine | 24.0+ | Container runtime |
| docker compose | 2.20+ | Container orchestration (V2 plugin) |
| Git | 2.30+ | Source control |

Verify installation:

```bash
docker --version
docker compose version
```

## 2. Service Topology

The Docker Compose stack includes these services:

```text
┌──────────────────────────────────────────────────────┐
│                    huayan-net                         │
│                                                      │
│  ┌──────────┐  ┌──────────────┐  ┌────────────────┐  │
│  │ mosquitto │  │ realtime     │  │ project-service│  │
│  │ :1883     │  │ (C++20)      │  │ :8081 (REST)   │  │
│  │ :9001(WS) │  │              │  │                │  │
│  └──────────┘  └──────────────┘  └────────────────┘  │
│                                                      │
│  ┌──────────────┐  ┌──────────────┐  ┌────────────┐  │
│  │ modbus-gate  │  │ opcua-gate   │  │ history    │  │
│  │ (C)          │  │ (C)          │  │ :8086      │  │
│  └──────────────┘  └──────────────┘  └────────────┘  │
│                                                      │
│  External: PostgreSQL (huayan-pg), protocol simulators│
└──────────────────────────────────────────────────────┘
```

## 3. Starting All Services

```bash
# Run from repository root
cd huayan

# Create external network (if not exists)
docker network create huayan-net

# Start MQTT broker and data services
docker compose -f deploy/compose/docker-compose.yml up -d

# Start PostgreSQL (required by project service)
docker run -d \
  --name huayan-pg \
  --network huayan-net \
  -e POSTGRES_USER=huayan \
  -e POSTGRES_PASSWORD=huayan123 \
  -e POSTGRES_DB=huayan_projects \
  -p 5432:5432 \
  postgres:16-alpine

# Start protocol simulators (required by gateways)
cd gateways && docker compose up -d modbus-simulator opcua-simulator
```

## 4. Verifying Services

### 4.1 Check Container Status

```bash
docker compose -f deploy/compose/docker-compose.yml ps -a
```

### 4.2 View Service Logs

```bash
# View all service logs
docker compose -f deploy/compose/docker-compose.yml logs -f

# View specific service
docker compose -f deploy/compose/docker-compose.yml logs huayan-realtime
```

### 4.3 Verify MQTT Service Discovery

```bash
# Listen to all service discovery heartbeats
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_sub -t "_sys/discovery/#" -h mosquitto -v

# Query specific service health
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_pub -t "_sys/health/huayan-realtime" -m "" -h mosquitto
docker run --rm --network huayan-net eclipse-mosquitto:2.0 \
  mosquitto_sub -t "_sys/health/huayan-realtime" -C 1 -W 5 -h mosquitto
```

### 4.4 Verify REST API Health Checks

```bash
curl http://localhost:8081/health        # Project management
curl http://localhost:8086/api/v1/health  # History data
```

## 5. Stopping and Cleanup

```bash
# Stop all services
docker compose -f deploy/compose/docker-compose.yml down

# Stop and clean volumes
docker compose -f deploy/compose/docker-compose.yml down -v

# Stop external dependencies
docker stop huayan-pg && docker rm huayan-pg
docker stop huayan-modbus-simulator huayan-opcua-simulator
```

## 6. Data Persistence

| Mount | Container Path | Description |
|-------|---------------|-------------|
| `mosquitto_data` | `/mosquitto/data` | MQTT persistent data |
| `mosquitto.conf` | `/mosquitto/config/mosquitto.conf` | MQTT configuration (read-only) |
| (host dir) | `/app/data` | History data (history service) |

Volumes are removed with `docker compose down -v`. Use named volumes or bind mounts in production.

## 7. MQTT Broker Configuration

Default Mosquitto config at `deploy/compose/mosquitto.conf`:

```
listener 1883
listener 9001
protocol websockets
allow_anonymous true
```

Configure authentication and TLS for production (see production deployment guide).

## 8. Environment Variables Customization

| Variable | Default | Description |
|----------|---------|-------------|
| `DISCOVERY_BROKER` | `tcp://mosquitto:1883` | MQTT broker address |
| `DISCOVERY_INTERVAL_SEC` | `30` | Discovery heartbeat interval |
| `PGHOST` | `host.docker.internal` | PostgreSQL host |
| `PGPORT` | `5432` | PostgreSQL port |
| `PGUSER` | `huayan` | Database user |
| `PGPASSWORD` | `huayan123` | Database password |
| `PGDATABASE` | `huayan_projects` | Database name |
| `HTTP_PORT` | `8081` | Project service port |
| `HISTORY_MOCK_MODE` | `true` | History data mock mode |
| `HISTORY_DATA_DIR` | `/app/data` | History data storage path |

Override via the `environment` field in `docker-compose.yml`.

## 9. Connecting Runtime to Docker Services

The Huayan Runtime can connect to the MQTT broker running in Docker:

```bash
# Ensure the Runtime host can access the Docker network
# Mosquitto is mapped to host port 1883 by default
./build/bin/SCADARuntime --project my-project.hy \
  --mqtt-broker tcp://localhost:1883
```

## 10. Troubleshooting

| Issue | Possible Cause | Solution |
|-------|---------------|----------|
| Container fails to start | Port conflict | Check `docker compose logs <service>` |
| Dependency not ready | Mosquitto not up | Verify `docker compose ps` for mosquitto |
| MQTT connection refused | Wrong broker address | Confirm `MQTT_BROKER` environment variable |
| PostgreSQL connection fails | External container down | Check `huayan-pg` container status |
| No discovery heartbeat | Network misconfigured | Ensure all services on same `huayan-net` network |
