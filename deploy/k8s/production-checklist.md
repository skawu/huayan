# Huayan Production Readiness Checklist

> Use this checklist when deploying Huayan V1.0.0.0+ in a production environment.
> Not all items apply to development/staging deployments.

## Security

- [ ] **Change all default passwords**
  - PostgreSQL password (`postgresSecret.password`)
  - Any other hardcoded credentials
- [ ] **Disable anonymous MQTT access**
  - Add `allow_anonymous false` to `mosquitto.config.extra`
  - Configure `password_file` and `acl_file` in Mosquitto
- [ ] **Enable TLS for MQTT**
  - Add MQTT over TLS listener (port 8883) in Mosquitto config
  - Copy certificate files via ConfigMap or Secret volumes
- [ ] **Configure Ingress TLS**
  - Set `ingress.tls` with valid certificates (not self-signed for production)
  - Use cert-manager for automatic certificate management
- [ ] **Review Secret management**
  - Use external secrets manager (HashiCorp Vault, AWS Secrets Manager) instead of plain Helm values
  - Rotate secrets regularly
- [ ] **Network policies**
  - Restrict pod-to-pod communication to only required flows
  - Default deny ingress/egress policies
- [ ] **Pod Security Standards**
  - Run containers as non-root where possible
  - Set `securityContext` (readOnlyRootFilesystem, runAsNonRoot, capabilities drop)
  - Enable seccomp profile if available

## Data Persistence

- [ ] **Verify StorageClass availability**
  - `kubectl get storageclass`
  - Ensure all PVCs can bind (test with a sample PVC)
- [ ] **Backup strategy in place**
  - PostgreSQL: schedule regular `pg_dump` to object storage
  - TDengine: schedule regular `taosdump` snapshots
  - RustFS: sync file assets to backup location
- [ ] **PVC retention policy**
  - Understand reclaim policy (`Retain` vs `Delete`)
  - Plan for node failures and PVC migration
- [ ] **Test restore procedure**
  - Document and test recovery from backup
  - Verify data consistency after restore

## High Availability

- [ ] **Scale stateless services**
  - `realtime`, `modbus-gateway`, `opcua-gateway`: can run multiple replicas
  - Consider adding `--node` argument per replica for identity
- [ ] **Scale stateful services**
  - PostgreSQL: use a proper HA setup (Patroni, Stolon, or managed Cloud SQL/RDS)
  - TDengine: configure TDengine cluster mode (multi-node)
  - Mosquitto: use MQTT clustering or bridge configuration
- [ ] **Pod anti-affinity**
  - Spread replicas across nodes for HA
  - Add `podAntiAffinity` rules for critical services
- [ ] **Pod Disruption Budgets**
  - Create PDBs for services that need minimum availability

## Resource Management

- [ ] **Resource limits set correctly**
  - Review per-service values in `values.yaml` against actual workloads
  - See [resource-estimates.md](resource-estimates.md) for baseline guidance
- [ ] **Horizontal Pod Autoscaling (optional)**
  - Configure HPA for stateless services:
    ```bash
    kubectl autoscale deployment -n huayan huayan-realtime \
      --cpu-percent=80 --min=1 --max=5
    ```
- [ ] **Vertical Pod Autoscaling (optional)**
  - Use VPA for services with variable resource needs
- [ ] **Cluster resource headroom**
  - Ensure cluster has 20-30% CPU/memory headroom for rolling updates

## Monitoring & Observability

- [ ] **Health endpoint monitoring**
  - Configure Prometheus to scrape/external check MQTT health topics
  - Set up alerts for `_sys/health/*` timeouts
- [ ] **Log aggregation**
  - Configure Fluentd/Logstash to collect container logs
  - Send logs to Elasticsearch, Loki, or cloud logging
- [ ] **Metrics**
  - Enable Prometheus metrics endpoints where available
  - Create Grafana dashboards for:
    - MQTT message rates (Mosquitto `$SYS/#` topics)
    - Service health status
    - Resource utilization per service
    - PostgreSQL query performance
- [ ] **Pod lifecycle monitoring**
  - Alert on CrashLoopBackOff, ImagePullBackOff, OOMKilled
  - Monitor rolling update progress

## Networking

- [ ] **Ingress controller installed**
  - nginx-ingress, Traefik, or cloud LB (ALB/AGIC/Gateway)
  - Verify ingress works: `curl https://huayan.example.com/api/v1/health`
- [ ] **DNS configured**
  - Create A/CNAME record pointing to Ingress external IP
  - Internal DNS for service discovery (CoreDNS is default)
- [ ] **Network performance**
  - MQTT is latency-sensitive — ensure low network latency between services
  - Consider node placement (colocate Mosquitto with MQTT clients)
- [ ] **mTLS for service mesh (if using)**
  - If using Istio/Linkerd, configure mTLS between services

## Deployment Process

- [ ] **CI/CD pipeline configured**
  - Build images in CI (GitHub Actions, GitLab CI)
  - Push to container registry with version tags
  - Deploy via Helm upgrade in CD pipeline
- [ ] **Helm values per environment**
  - Separate values files: `values-dev.yaml`, `values-staging.yaml`, `values-prod.yaml`
  - No secrets committed to git (use CI secrets or external secret store)
- [ ] **Rollback plan**
  - Test rollback: `helm rollback huayan <revision> -n huayan`
  - Database schema versioning and rollback strategy
- [ ] **Canary / Blue-green (optional)**
  - For critical services, use Flagger or Argo Rollouts for progressive delivery

## Compliance & Audit

- [ ] **Resource tagging**
  - All resources labeled with `app.kubernetes.io/managed-by: helm`
  - Additional labels: `environment`, `team`, `cost-center`
- [ ] **Audit logging**
  - Enable Kubernetes audit log for API changes
  - Log all Helm operations
- [ ] **License compliance**
  - Huayan is Apache 2.0 — verify all container dependencies comply
  - TDengine uses AGPL — understand licensing implications

## Performance Baseline

- [ ] **Load testing completed**
  - Test MQTT message throughput with expected production load
  - Verify TDengine write performance with expected data point rate
  - Test project-service API under concurrent requests
- [ ] **Connection limits configured**
  - Mosquitto: set `max_connections` appropriate to workload
  - PostgreSQL: set `max_connections` for application needs

## Document Sign-off

| Role | Name | Date | Signature |
|------|------|------|-----------|
| DevOps | | | |
| Security | | | |
| Product | | | |
| QA | | | |
