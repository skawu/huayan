# Huayan Resource Estimates

> CPU and memory estimates per service for capacity planning.
> These are baseline estimates for a small-scale deployment (< 1000 tags, < 100 msg/s).
> Adjust based on actual workload profiling.

## Quick Summary

| Service | CPU Request | CPU Limit | Memory Request | Memory Limit | Storage |
|---------|-------------|-----------|----------------|--------------|---------|
| Mosquitto | 50m | 200m | 64Mi | 128Mi | 1Gi |
| realtime | 100m | 500m | 128Mi | 256Mi | 256Mi |
| modbus-gateway | 50m | 200m | 64Mi | 128Mi | — |
| opcua-gateway | 50m | 200m | 64Mi | 128Mi | — |
| project-service | 100m | 500m | 128Mi | 256Mi | — |
| history | 100m | 500m | 256Mi | 512Mi | 1Gi |
| PostgreSQL | 200m | 1000m | 256Mi | 1Gi | 10Gi |
| TDengine | 500m | 2000m | 512Mi | 2Gi | 10Gi |
| RustFS | 50m | 200m | 64Mi | 256Mi | 5Gi |
| **Total (requests)** | **1.2 CPU** | | **1.5 GiB** | | **~26 GiB** |
| **Total (limits)** | **5.3 CPU** | | **4.6 GiB** | | |

## Per-Service Breakdown

### Mosquitto (MQTT Broker)

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 50m | 100m | 200m |
| CPU limit | 200m | 500m | 1000m |
| Memory request | 64Mi | 128Mi | 256Mi |
| Memory limit | 128Mi | 256Mi | 512Mi |
| Storage | 1Gi | 5Gi | 10Gi |
| Max connections | 100 | 1000 | 5000 |
| Message rate | 10/s | 100/s | 1000/s |

### huayan-realtime (C++20)

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 100m | 200m | 500m |
| CPU limit | 500m | 1000m | 2000m |
| Memory request | 128Mi | 256Mi | 512Mi |
| Memory limit | 256Mi | 512Mi | 1Gi |
| Storage | 256Mi | 1Gi | 5Gi |
| Tags managed | < 500 | 500-2000 | 2000-10000 |

### huayan-modbus-gateway (C)

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 50m | 100m | 200m |
| CPU limit | 200m | 500m | 1000m |
| Memory request | 64Mi | 128Mi | 256Mi |
| Memory limit | 128Mi | 256Mi | 512Mi |
| Devices polled | 1-5 | 5-20 | 20-100 |
| Scan rate | 10/s | 50/s | 200/s |

### huayan-opcua-gateway (C)

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 50m | 100m | 200m |
| CPU limit | 200m | 500m | 1000m |
| Memory request | 64Mi | 128Mi | 256Mi |
| Memory limit | 128Mi | 256Mi | 512Mi |
| Subscribed nodes | < 50 | 50-500 | 500-2000 |
| Browse depth | 3 | 5 | 10 |

### huayan-project-service (C++20 REST API)

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 100m | 200m | 500m |
| CPU limit | 500m | 1000m | 2000m |
| Memory request | 128Mi | 256Mi | 512Mi |
| Memory limit | 256Mi | 512Mi | 1Gi |
| Concurrent requests | < 10 | 10-100 | 100-500 |
| Projects managed | < 100 | 100-1000 | 1000+ |

### huayan-history (Python FastAPI)

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 100m | 200m | 500m |
| CPU limit | 500m | 1000m | 2000m |
| Memory request | 256Mi | 512Mi | 1Gi |
| Memory limit | 512Mi | 1Gi | 2Gi |
| Storage | 1Gi | 10Gi | 50Gi |
| Data points/s | < 100 | 100-1000 | 1000+ |
| Retention period | 7 days | 30 days | 90+ days |

### PostgreSQL

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 200m | 500m | 1000m |
| CPU limit | 1000m | 2000m | 4000m |
| Memory request | 256Mi | 512Mi | 1Gi |
| Memory limit | 1Gi | 2Gi | 4Gi |
| Storage | 10Gi | 50Gi | 100Gi+ |
| DB size | < 1Gi | 1-10Gi | 10Gi+ |

### TDengine

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 500m | 1000m | 2000m |
| CPU limit | 2000m | 4000m | 8000m |
| Memory request | 512Mi | 1Gi | 2Gi |
| Memory limit | 2Gi | 4Gi | 8Gi |
| Storage | 10Gi | 50Gi | 100Gi+ |
| Data points/day | < 1M | 1M-10M | 10M+ |

### RustFS (File Storage)

| Metric | Light load | Moderate load | Heavy load |
|--------|------------|---------------|------------|
| CPU request | 50m | 100m | 200m |
| CPU limit | 200m | 500m | 1000m |
| Memory request | 64Mi | 128Mi | 256Mi |
| Memory limit | 256Mi | 512Mi | 1Gi |
| Storage | 5Gi | 20Gi | 50Gi+ |
| Files stored | < 1000 | 1000-10000 | 10000+ |

## Cluster Sizing

### Minimum (Development / Edge)

```yaml
# 2-node cluster
Node specs:
  CPU: 2 cores
  Memory: 4 GiB
  Storage: 50 GiB (local SSD/NVMe)

Total available:
  CPU: 4 cores
  Memory: ~7 GiB (after OS overhead)
  Storage: ~90 GiB

Headroom: ~25% for rolling updates
```

### Recommended (Production / Moderate Load)

```yaml
# 3-node cluster
Node specs:
  CPU: 4 cores
  Memory: 8 GiB
  Storage: 100 GiB (SSD)

Total available:
  CPU: 12 cores
  Memory: ~22 GiB
  Storage: ~270 GiB

Headroom: ~30% for HA and updates
```

### Heavy Load / Enterprise

```yaml
# 5+ node cluster
Node specs:
  CPU: 8+ cores
  Memory: 16+ GiB
  Storage: 200+ GiB (NVMe)

With dedicated nodes for:
  - TDengine: 2+ nodes, 8 CPU, 16 GiB RAM, 200 GiB storage
  - PostgreSQL: 2+ nodes (Patroni HA), 4 CPU, 8 GiB RAM, 100 GiB storage
  - Mosquitto + MQTT services: 2+ nodes, 4 CPU, 8 GiB RAM
  - Ingress + monitoring: 1+ node, 2 CPU, 4 GiB RAM
```

## Storage Class Recommendations

| Storage type | Recommended class | Use case |
|-------------|-------------------|----------|
| Local SSD | `local-path` (K3s) | Development, edge |
| Network SSD | `gp3` (EKS), `managed-csi-premium` (AKS), `pd-ssd` (GKE) | Production |
| NVMe | `local-nvme` | TDengine, high-throughput |
| HDD | `gp2` / `standard` | Backup, archival data |

## Notes

1. **Memory overhead**: Add ~10-20% to each service for Kubernetes pod overhead (pause container, OS kernel)
2. **Burst handling**: CPU limits can be raised 2-3x during initial startup or data backfill
3. **TDengine**: Memory usage scales with the number of tables (vgroups). For 1000+ tables, use the heavy load profile
4. **PostgreSQL**: Memory limit should be at least 25% of the DB size for effective caching (`shared_buffers` tuning)
5. **Mosquitto**: `max_connections * 4 KiB` ≈ connection memory. 1000 connections ≈ 4 MiB overhead
6. **Rolling updates**: During rolling updates, resource usage temporarily doubles. Ensure cluster headroom accounts for this
