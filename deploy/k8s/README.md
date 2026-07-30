# Huayan Kubernetes Deployment Guide (V1.0.0.0)

> Status: GA
> Target: Helm chart deployment on any standard K8S distribution
> Compatible: K3s, MicroK8s, Kubeadm, EKS, AKS, GKE

## Overview

The repository provides a Helm chart under `deploy/charts/huayan` for deploying the Huayan microservice stack
on Kubernetes. The chart covers all 9 services defined in the microservice topology.

### Architecture

```
                         ┌──────────────┐
                         │   Ingress    │
                         │  (optional)  │
                         └──────┬───────┘
                                │
              ┌─────────────────┼─────────────────┐
              │                 │                  │
     ┌────────▼────────┐  ┌────▼─────┐  ┌─────────▼────────┐
     │ project-service │  │  history │  │   (other MQTT    │
     │   :8081 (REST)  │  │:8086(REST)│  │     services)    │
     └────────┬────────┘  └────┬─────┘  └─────────┬────────┘
              │                 │                  │
              │           ┌─────▼──────┐           │
              │           │  TDengine  │           │
              │           │ (timeseries)│          │
              │           └────────────┘           │
              │                                    │
     ┌────────▼────────┐                  ┌────────▼────────┐
     │   PostgreSQL    │                  │    Mosquitto    │
     │ (project data)  │                  │  (MQTT broker)  │
     └─────────────────┘                  └────────┬────────┘
                                                   │
                          ┌────────────────────────┼──────────────────┐
                          │                        │                  │
                 ┌────────▼──────┐       ┌─────────▼───────┐  ┌──────▼──────────┐
                 │ huayan-realtime│       │modbus-gateway   │  │ opcua-gateway   │
                 │ (C++20, MQTT)  │       │(Modbus→MQTT)    │  │(OPC UA→MQTT)    │
                 └───────────────┘       └─────────────────┘  └─────────────────┘
```

### Service Topology

| # | Service | Type | Port(s) | Storage | Dependencies |
|---|---------|------|---------|---------|--------------|
| 1 | `mosquitto` | MQTT Broker | 1883 (MQTT), 9001 (WS) | 1Gi PVC | — |
| 2 | `huayan-realtime` | C++20 Data Service | — | 256Mi PVC | Mosquitto |
| 3 | `huayan-modbus-gateway` | Modbus TCP→MQTT | — | — | Mosquitto |
| 4 | `huayan-opcua-gateway` | OPC UA→MQTT | — | — | Mosquitto |
| 5 | `huayan-project-service` | C++20 REST API | 8081 | — | Mosquitto, PostgreSQL |
| 6 | `huayan-history` | Python FastAPI | 8086 | 1Gi PVC | Mosquitto |
| 7 | `postgresql` | Database | 5432 | 10Gi PVC | — |
| 8 | `tdengine` | Time-Series DB | 6030, 6041 | 10Gi PVC | — |
| 9 | `rustfs` | File Storage | 8080 | 5Gi PVC | — |

## Prerequisites

- **Kubernetes cluster** (v1.23+)
  - K3s: `curl -sfL https://get.k3s.io | sh -`
  - MicroK8s: `sudo snap install microk8s --classic`
  - Production: EKS, AKS, GKE, or kubeadm
- **Helm** (v3.8+)
  - `curl https://raw.githubusercontent.com/helm/helm/main/scripts/get-helm-3 | bash`
- **kubectl** configured for your cluster
- **Container images** — either pre-built or build from source

## Quickstart

### 1. Build images (optional — skip if using pre-built images)

```bash
# From repository root, build all service images
docker build -t huayan-realtime:local -f deploy/compose/realtime.Dockerfile .
docker build -t huayan-modbus-gateway:local -f gateways/modbus/Dockerfile .
docker build -t huayan-opcua-gateway:local -f gateways/opcua/Dockerfile .
docker build -t huayan-project-service:local -f deploy/compose/project-mgmt.Dockerfile .
docker build -t huayan-history:local -f services/history/Dockerfile .

# For K3s, push images to nodes or use:
# k3s ctr images import <(docker save huayan-realtime:local)
```

### 2. Install the chart

```bash
# Default install (pre-built images from registry)
helm install huayan ./deploy/charts/huayan --namespace huayan --create-namespace

# With local builds (uses "Never" pull policy)
helm install huayan ./deploy/charts/huayan \
  --namespace huayan --create-namespace \
  --set realtime.image.build.enabled=true \
  --set modbus-gateway.image.build.enabled=true \
  --set opcua-gateway.image.build.enabled=true \
  --set project-service.image.build.enabled=true \
  --set history.image.build.enabled=true

# Custom registry and tag
helm install huayan ./deploy/charts/huayan \
  --namespace huayan --create-namespace \
  --set global.registry=myregistry.example.com \
  --set project-service.image.tag=v1.0.0

# With Ingress and TLS
helm install huayan ./deploy/charts/huayan \
  --namespace huayan --create-namespace \
  --set ingress.hosts[0].host=huayan.example.com \
  --set ingress.tls[0].hosts[0]=huayan.example.com \
  --set ingress.tls[0].secretName=huayan-tls
```

### 3. Verify deployment

```bash
# Check pod status
kubectl get pods -n huayan -w

# Check all resources
kubectl get all -n huayan

# Watch startup order (mosquitto first, then the rest)
kubectl logs -n huayan -l app.kubernetes.io/component=mosquitto -f

# Verify MQTT service discovery
kubectl exec -n huayan deploy/huayan-mosquitto -- \
  mosquitto_sub -t "_sys/discovery/#" -v -C 5 -W 10

# Verify health checks
kubectl exec -n huayan deploy/huayan-mosquitto -- \
  mosquitto_sub -t "_sys/health/#" -v -C 5 -W 10

# Check project-service REST API
kubectl port-forward -n huayan svc/huayan-project-service 8081:8081 &
curl http://localhost:8081/api/v1/projects

# Check history service
kubectl port-forward -n huayan svc/huayan-history 8086:8086 &
curl http://localhost:8086/api/v1/health
```

## Configuration

### values.yaml reference

All configurable parameters are documented in [`deploy/charts/huayan/values.yaml`](../charts/huayan/values.yaml).
Key sections:

| Section | Description |
|---------|-------------|
| `namespace` | Target namespace (default: `huayan`) |
| `ingress` | Ingress controller settings |
| `mosquitto` | MQTT broker configuration |
| `realtime` | Real-time data service |
| `modbus-gateway` | Modbus TCP gateway |
| `opcua-gateway` | OPC UA gateway |
| `project-service` | Project management REST API |
| `history` | History data service |
| `postgresql` | PostgreSQL database |
| `tdengine` | TDengine time-series database |
| `rustfs` | File storage service |
| `postgresSecret` | PostgreSQL credentials |

### Common overrides

```bash
# Change resource limits
helm upgrade huayan ./deploy/charts/huayan \
  --set postgresql.resources.requests.memory=512Mi \
  --set postgresql.resources.limits.memory=2Gi

# Disable a service (e.g., rustfs if not needed)
helm upgrade huayan ./deploy/charts/huayan \
  --set rustfs.enabled=false

# Change Mosquitto configuration
helm upgrade huayan ./deploy/charts/huayan \
  --set mosquitto.config.extra[0]="allow_anonymous false" \
  --set mosquitto.config.extra[1]="password_file /mosquitto/config/pwfile"

# Use existing PVC for PostgreSQL
helm upgrade huayan ./deploy/charts/huayan \
  --set postgresql.persistence.existingClaim=my-existing-pvc

# Set PostgreSQL password
helm upgrade huayan ./deploy/charts/huayan \
  --set postgresSecret.password=MyS3cur3P@ss
```

### Image modes

The chart supports two image modes per service:

**Pre-built mode (default):**
```yaml
image:
  registry: ghcr.io
  repository: skawu/huayan-realtime
  tag: "1.0.0"
  pullPolicy: IfNotPresent
```

**Local build mode:**
```yaml
image:
  build:
    enabled: true
    context: ../../..
    dockerfile: deploy/compose/realtime.Dockerfile
    localTag: huayan-realtime:local
  tag: latest
  pullPolicy: Never
```

## Uninstall

```bash
# Remove all resources
helm uninstall huayan -n huayan

# Remove PVCs (data will be lost!)
kubectl delete pvc -n huayan -l app.kubernetes.io/instance=huayan

# Delete namespace
kubectl delete namespace huayan
```

## Production considerations

1. **Change default passwords** — override `postgresSecret.password` in production
2. **Use TLS for Ingress** — configure `ingress.tls` with valid certificates
3. **Enable Mosquitto authentication** — set `mosquitto.config.extra` for ACL and password files
4. **Configure resource limits** — adjust per your workload profile
5. **Use a proper StorageClass** — set `storageClass` for each PVC to match your infrastructure
6. **Monitor with Prometheus** — services expose MQTT health topics for monitoring
7. **Backup PostgreSQL** — implement regular pg_dump for project data
8. **Backup TDengine** — implement taosdump for time-series data

See also:
- [Production Checklist](production-checklist.md)
- [Resource Estimates](resource-estimates.md)

## Distribution compatibility

| Distribution | Verified | Notes |
|-------------|----------|-------|
| K3s | ✅ | Default test target. Use `traefik` Ingress controller or install nginx-ingress |
| MicroK8s | ✅ | Enable `dns`, `storage`, `ingress` addons |
| Kubeadm | ✅ | Requires CNI (Calico/Flannel) and StorageClass |
| EKS | ✅ | Use `gp2`/`gp3` StorageClass |
| AKS | ✅ | Use `managed-csi` StorageClass |
| GKE | ✅ | Use `standard-rwo` StorageClass |

## Troubleshooting

### Pods stuck in Init/Pending

```bash
kubectl describe pod -n huayan <pod-name>
# Check PVC binding
kubectl get pvc -n huayan
# Check StorageClass availability
kubectl get storageclass
```

### Services can't connect to Mosquitto

```bash
# Verify Mosquitto is running and accepting connections
kubectl logs -n huayan -l app.kubernetes.io/component=mosquitto
# Check DNS resolution from a service pod
kubectl exec -n huayan deploy/huayan-realtime -- \
  nslookup huayan-mosquitto
# Test MQTT connectivity
kubectl exec -n huayan deploy/huayan-mosquitto -- \
  mosquitto_sub -t "#" -C 1 -W 3
```

### Ingress not working

```bash
# Check Ingress status
kubectl get ingress -n huayan
# Verify Ingress controller is running
kubectl get pods -n ingress-nginx
# Check service endpoints
kubectl get endpoints -n huayan
```

### Build mode: ImagePullErr

When using `build.enabled=true`, the pull policy is `Never`. The image must exist
on the node already. For K3s:

```bash
# Load image on the node
k3s ctr images import /path/to/image.tar
```

## Reference

- [Docker Compose topology](../../deploy/compose/docker-compose.yml)
- [Deployment Architecture](../../docs/zh-CN/04-系统架构/部署视图.md)
- [Architecture Overview](../../docs/zh-CN/04-系统架构/Runtime架构.md)
