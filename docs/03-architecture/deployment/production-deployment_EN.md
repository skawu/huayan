> Status: canonical-draft
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation
> Language: EN
> Pair: docs/03-architecture/deployment/production-deployment.md

# Production Deployment Guide

This guide describes production-grade deployment best practices for the Huayan platform, covering MQTT security, high availability, hardening, and monitoring.

## 1. Deployment Architecture Overview

Huayan supports three production deployment topologies:

| Mode | Use Case | Component Separation | Horizontal Scaling |
|------|----------|----------------------|-------------------|
| Separated | Small line (single station) | Runtime + MQTT separated | Not supported |
| Docker Compose | Medium line (multi-station) | Containerized services | Semi-automatic |
| Kubernetes (k3s) | Large line (cluster) | Full microservices | Automatic |

## 2. MQTT Production Configuration

Production MQTT must enable security configuration.

### 2.1 Mosquitto Security Configuration

```ini
# /etc/mosquitto/mosquitto.conf
listener 8883
cafile /etc/mosquitto/certs/ca.crt
certfile /etc/mosquitto/certs/server.crt
keyfile /etc/mosquitto/certs/server.key
tls_version tlsv1.2

listener 1883 localhost
allow_anonymous false
password_file /etc/mosquitto/passwd
acl_file /etc/mosquitto/acl

# Session persistence
persistence true
persistence_location /var/lib/mosquitto/
autosave_interval 300
```

### 2.2 Creating Users and ACL

```bash
# Create MQTT users
mosquitto_passwd -c /etc/mosquitto/passwd huayan_runtime
mosquitto_passwd /etc/mosquitto/passwd huayan_service
mosquitto_passwd /etc/mosquitto/passwd huayan_admin
```

```ini
# /etc/mosquitto/acl
# Huayan service discovery
topic read _sys/discovery/#

# Huayan health checks
topic read _sys/health/#

# Runtime data read/write
topic readwrite huayan/v1/tags/#

# User application notifications
topic readwrite huayan/v1/notifications/#

# Admin full access
user huayan_admin
topic readwrite #

# Default deny
topic readwrite $SYS/#
```

### 2.3 Authenticated Client Connection

```cpp
// C++ Runtime MQTT client example
QMqttClient *client = new QMqttClient(this);
client->setHostname("mqtt.production.example.com");
client->setPort(8883);
client->setUsername("huayan_runtime");
client->setPassword("secure-password");
client->connectToHost();
```

## 3. PostgreSQL Production Configuration

The project service requires PostgreSQL. Use high-availability configuration in production.

```bash
# Production deployment recommendation
docker run -d \
  --name huayan-pg \
  --network huayan-prod \
  -e POSTGRES_USER=huayan \
  -e POSTGRES_PASSWORD=<strong-password> \
  -e POSTGRES_DB=huayan_projects \
  -v pgdata:/var/lib/postgresql/data \
  -p 5432:5432 \
  --restart=always \
  postgres:16-alpine
```

Database backup:

```bash
pg_dump -h localhost -U huayan -d huayan_projects > huayan_backup_$(date +%Y%m%d).sql
```

## 4. Logging and Monitoring

### 4.1 Logging Architecture

```
Service → stdout → Docker log collector → Centralized logging
```

Container log configuration (Docker Compose):

```yaml
logging:
  driver: "json-file"
  options:
    max-size: "10m"
    max-file: "3"
```

### 4.2 Health Check Endpoints

Each microservice should provide:

| Endpoint | Method | Expected Response | Description |
|----------|--------|-------------------|-------------|
| `/health` | GET | `{"status": "ok"}` | Liveness check |
| `/metrics` | GET | Prometheus format | Performance metrics |

### 4.3 MQTT Health Probe

Runtime and microservices publish heartbeats via MQTT:

```
Topic: _sys/health/{service_name}
Payload: {"status": "healthy", "uptime": 12345, "version": "0.8.1.0"}
Interval: every 30 seconds
```

## 5. Security Hardening Checklist

| Item | Required | Notes |
|------|----------|-------|
| MQTT TLS | Mandatory | TLS 1.2+ for all traffic |
| MQTT Authentication | Mandatory | Per-service credentials |
| MQTT ACL | Mandatory | Least privilege principle |
| API Authentication | Recommended | REST API token auth |
| Audit Logging | Recommended | Log critical operations |
| Network Isolation | Recommended | Dedicated Docker network / VPC |
| Read-only Containers | Recommended | Read-only filesystem (except volumes) |
| Regular Backups | Mandatory | PostgreSQL + MQTT persistent data |
| Vulnerability Scanning | Recommended | Regular container image scans |

## 6. Horizontal Scaling

### 6.1 MQTT Clustering

```bash
# Per-node configuration
listener 1883
connection bridge-node-1
address node1.example.com:1883
topic # both 2
try_private false
```

### 6.2 Service Replicas

Scale stateless services with `--scale` in Docker Compose:

```bash
docker compose up -d --scale huayan-realtime=3
```

Control via `replicas` field in Kubernetes:

```yaml
apiVersion: apps/v1
kind: Deployment
spec:
  replicas: 3
```

## 7. Fault Recovery

### 7.1 Service Restart Policy

```yaml
# Docker Compose
restart: unless-stopped

# Container exit policy
restart_policy:
  condition: on-failure
  max_attempts: 3
```

### 7.2 MQTT Message Guarantees

- Publisher uses QoS 1 (at least once)
- Subscriber uses QoS 1
- MQTT persistent session + Clean Session=false

### 7.3 Cross-Region Deployment

MQTT bridging:

```ini
# node-1
connection remote-node
address node2.example.com:1883
topic huayan/v1/tags/# both 2
try_private false
start_type automatic
```

## 8. Performance Baseline Reference

| Deployment | Max Tags | Polling Frequency | Single-process Memory |
|------------|----------|-------------------|----------------------|
| Single process | 5,000 | 1s | ~200 MB |
| Docker Compose | 20,000 | 100ms | ~1 GB |
| k3s cluster | 100,000+ | 10ms | Per replica |

(Baseline data from V0.8.1.0 internal testing. Actual performance depends on hardware and project complexity.)

## 9. Pre-deployment Checklist

- [ ] MQTT broker TLS certificates configured
- [ ] MQTT user credentials created (least privilege)
- [ ] PostgreSQL connection credentials configured
- [ ] Data persistence volumes mounted
- [ ] Log collection configured
- [ ] Health check endpoints working
- [ ] Network firewall rules set
- [ ] Container restart policy configured
- [ ] Backup strategy in place
- [ ] Deployment validation script executed
