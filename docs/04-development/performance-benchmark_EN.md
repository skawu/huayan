# Microservice Performance Benchmark Baseline

> Status: canonical-draft
> Language: EN
> Last updated: 2026-06-06
> Pair: docs/04-development/performance-benchmark.md

## 1. Overview

This document defines the performance benchmark baseline for all Huayan microservices. Performance baselines are part of the V0.8.1.0 acceptance criteria. Every microservice must have measurable performance indicators, reproducible measurement methods, and clearly defined expected targets.

Why performance baselines matter:

- **Quality gate**: Provides regression detection for each release.
- **Capacity planning**: Helps the team understand throughput limits and resource consumption for each service.
- **Anomaly detection**: Deviations from baseline trigger investigation before users notice.
- **Optimization target**: Provides a quantitative baseline for performance tuning.

This document does not contain actual benchmark results. It defines the metrics, methodology, and target value ranges. Real benchmark data should be collected during each release cycle and recorded in the corresponding release validation report.

## 2. Methodology

### 2.1 Hardware Specifications

All benchmarks should run in a standardized test environment. Recommended configuration:

| Component | Specification |
|-----------|---------------|
| CPU | 4 cores x86_64, 2.5 GHz+ (Intel Xeon or equivalent AMD EPYC) |
| Memory | 16 GB DDR4 |
| Storage | NVMe SSD, sequential read/write 2000 MB/s+ |
| Network | 1 Gbps Ethernet, latency < 1 ms (same subnet) |
| OS | Ubuntu 22.04 LTS (Linux 6.2+) |
| Docker | Docker Compose V2 (when running containerized) |

When testing in heterogeneous environments, note the actual hardware configuration in the report so comparisons account for differences.

### 2.2 Measurement Method

Each metric follows this general approach:

| Dimension | Method |
|-----------|--------|
| **Warm-up** | Wait 10 seconds after service start. Send 1000 warm-up requests before recording data. |
| **Sampling period** | Each measurement lasts 60 seconds. Repeat each metric at least 3 times, take the median. |
| **Data collection** | Use standardized tools (see 2.3). Export raw data to JSON files for archiving. |
| **Outlier handling** | Discard samples disrupted by external causes (e.g., system OOM, network outage). Note the cause in the report. |
| **Statistics** | Record P50 (median), P95, P99, and Max. |

### 2.3 Testing Tools

| Scenario | Recommended Tool | Purpose |
|----------|-----------------|---------|
| HTTP service load test | `locust` or `wrk` or `hey` | FastAPI REST endpoint stress testing |
| MQTT throughput test | `mqtt-benchmark` or custom publish script | Realtime service message throughput |
| Concurrent connection test | `wrk` connection mode or `locust` distributed mode | HTTP service concurrent connection limits |
| Resource monitoring | `psutil` (Python), `dstat`, `perf` | CPU / memory / disk / network utilization |
| End-to-end latency | Application log timestamps + `tshark` packet capture | MQTT message latency from publish to consume |

### 2.4 Test Scenarios

Run each benchmark under three scenarios:

- **Idle**: Service running with no external requests. Measures baseline resource consumption.
- **Normal load**: 50-80% of expected production load. Measures steady-state indicators.
- **Peak load**: 120-150% of expected production load. Measures bottlenecks and degradation behavior.

## 3. Service Benchmark Metrics

### 3.1 Realtime Data Service

- **Stack**: C++20, epoll + timerfd, paho-mqtt-cpp
- **Port**: No HTTP port (pure MQTT)
- **Directory**: `services/realtime/`

| Metric | Baseline | P95 Ceiling | Measurement Method |
|--------|----------|-------------|--------------------|
| Tag query throughput | > 100,000 ops/s | > 50,000 ops/s | Concurrent multi-threaded clients calling TagManager::getTag(), 10,000 queries per tag, take average |
| Data cache write latency | < 5 us | < 20 us | Single thread sequentially writes 10,000 entries to DataCache RingBuffer, measure per-write time |
| Data cache read latency | < 3 us | < 15 us | Single thread reads from a filled RingBuffer, measure average time |
| MQTT inbound throughput | > 10,000 msg/s | > 5,000 msg/s | Batch publish JSON messages to `huayan/v1/tags/#` via mosquitto_pub, measure server-side receive rate |
| Tag registration time (1,000 tags) | < 100 ms | < 500 ms | Batch register 1,000 tags, record total TagManager::registerTag time |
| Memory usage (10,000 tags) | < 50 MB | < 100 MB | Read process RSS after registering 10,000 tags |
| Concurrent reader threads | Lock-free | <= 1% lock contention | Run 8 concurrent reader threads, measure shared_mutex contention rate |

> Reference: V0.4.0.0 learnings recorded 10,000 tag query total time < 4 ms.

### 3.2 History Service

- **Stack**: Python 3.10, FastAPI, paho-mqtt, tstorage (TDengine / JSON fallback)
- **Port**: 8086
- **Directory**: `services/history/`

| Metric | Baseline | P95 Ceiling | Measurement Method |
|--------|----------|-------------|--------------------|
| Data ingestion rate | > 5,000 records/s | > 2,000 records/s | Batch POST write to `/api/v1/history`, measure average rate over 60 seconds |
| MQTT telemetry consumption rate | > 3,000 msg/s | > 1,500 msg/s | Publish high volume to `huayan/v1/tags/#`, measure MQTT consumer processing speed |
| Single tag history query latency (1h) | < 200 ms | < 500 ms | GET `/api/v1/history?tag=X&from=...&to=...`, measure time-to-first-byte for 1-hour window |
| Multi-tag trend query latency (5 tags, 1h) | < 500 ms | < 1,500 ms | GET `/api/v1/trend?tags=X,Y,Z,...&from=...&to=...`, measure for 5 tags over 1 hour |
| JSON backend single file size (1h) | < 10 MB | < 50 MB | Write at 10 records/s for 1 hour, check JSON file size |
| TDengine query latency (24h, single tag) | < 2 s | < 5 s | Query single tag over 24-hour window |
| Memory usage (idle) | < 100 MB | < 200 MB | RSS after service start with no requests |
| Memory usage (normal load) | < 300 MB | < 500 MB | RSS after 1 hour of continuous ingestion |

> Note: History service is I/O bound (Python + file / TDengine writes). CPU usage is typically below 30%.

### 3.3 AI Service

- **Stack**: Python 3.10, FastAPI, scikit-learn, joblib, paho-mqtt
- **Port**: 8083
- **Directory**: `services/ai/`

| Metric | Baseline | P95 Ceiling | Measurement Method |
|--------|----------|-------------|--------------------|
| Single inference latency (iris model) | < 50 ms | < 100 ms | POST `/api/v1/predict`, send 1000 requests, measure average latency and P95 |
| Inference throughput | > 200 req/s | > 100 req/s | Concurrent requests via wrk/hey, measure average throughput over 60 seconds |
| Model load time (joblib .pkl, < 1 MB) | < 500 ms | < 1 s | POST `/api/v1/models/load`, record from request to 200 response |
| Concurrent inference (10 clients) | > 150 req/s | > 80 req/s | 10 concurrent clients sending inference requests for 30 seconds |
| MQTT-triggered inference latency | < 200 ms | < 500 ms | Publish to `_sys/huayan/ai/predict/#`, measure end-to-end from publish to result on `_sys/huayan/ai/result/#` |
| Memory usage (1 model loaded) | < 200 MB | < 400 MB | RSS after loading demo model |
| Memory usage (5 models loaded) | < 500 MB | < 1 GB | RSS after loading 5 small models |

> Note: AI service is CPU-light (scikit-learn inference), but the Python GIL limits multi-threaded concurrency. Consider using multi-process (gunicorn workers) for higher throughput.

### 3.4 Marketplace Service

- **Stack**: Python 3.10, FastAPI, python-multipart, fcntl JSON persistence
- **Port**: 8084
- **Directory**: `services/marketplace/`

| Metric | Baseline | P95 Ceiling | Measurement Method |
|--------|----------|-------------|--------------------|
| Model publish latency (< 5 MB file) | < 1 s | < 2 s | POST `/api/v1/models/publish` multipart upload for 1 MB and 5 MB model files |
| Model publish latency (> 50 MB file) | < 5 s | < 10 s | POST `/api/v1/models/publish` upload for 50 MB model file |
| Model list query latency (100 models) | < 50 ms | < 100 ms | GET `/api/v1/models` with 100 records in index.json |
| Model download speed | > 50 MB/s | > 20 MB/s | GET `/api/v1/models/{id}/download`, measure transfer rate for 50 MB file |
| Concurrent downloads (5 clients) | > 30 MB/s aggregate | > 15 MB/s aggregate | 5 clients downloading different models simultaneously |
| Model deletion latency | < 100 ms | < 300 ms | DELETE `/api/v1/models/{id}` removing entire model directory |
| Memory usage (idle) | < 80 MB | < 150 MB | RSS after service start with no requests |
| Disk growth (100 x 5 MB models) | < 600 MB | < 1 GB | Check `MODEL_STORAGE_PATH` total size after publishing 100 x 5 MB models |

> Note: Marketplace service is I/O bound. The bottleneck is file read/write speed. Python FastAPI async file handling performs well under concurrent scenarios.

### 3.5 MES Integration Service

- **Stack**: Python 3.10, FastAPI, httpx, JSON file persistence
- **Port**: 8085
- **Directory**: `services/integration/mes/`

| Metric | Baseline | P95 Ceiling | Measurement Method |
|--------|----------|-------------|--------------------|
| Production order receive throughput | > 500 req/s | > 200 req/s | POST `/api/v1/orders`, concurrent production orders (JSON ~1 KB) |
| Quality result receive throughput | > 500 req/s | > 200 req/s | POST `/api/v1/quality/results`, concurrent quality inspection results |
| Device status query latency | < 50 ms | < 150 ms | GET `/api/v1/device-status?device_id=X` (with 100 status records) |
| Tag mapping query latency | < 30 ms | < 80 ms | GET `/api/v1/mappings` (with 100 mapping records) |
| MES outbound message latency (local mock) | < 100 ms | < 300 ms | Simulate MES response via test-connection endpoint, measure httpx round-trip |
| Order query latency (filter by status) | < 80 ms | < 200 ms | GET `/api/v1/orders?status=pending` (with 100 order records) |
| Memory usage (idle) | < 100 MB | < 200 MB | RSS after service start with no requests |
| Memory usage (normal load) | < 250 MB | < 400 MB | RSS after 30 minutes of continuous request processing |

> Note: Outbound latency for MES integration heavily depends on the external MES system response time. Benchmark reports should clearly indicate whether external queue time is included.

## 4. Load Testing

### 4.1 Recommended Load Pattern

Run each benchmark against the following load profile:

| Phase | Duration | Load Level | Description |
|-------|----------|------------|-------------|
| Warm-up | 30 s | 20% | Gradually ramp up to 20% of target load, stabilize service state |
| Steady state | 120 s | 80% | Hold at 80% of expected production load, measure stable indicators |
| Peak | 60 s | 120% | Ramp up to 120% of expected production load, observe degradation and bottlenecks |
| Recovery | 60 s | 0% | Stop load, observe whether service recovers and resources are released |

### 4.2 Threshold Rules

| Indicator | Warning Threshold | Critical Threshold | Action |
|-----------|------------------|-------------------|--------|
| P95 latency | > 2x baseline | > 5x baseline | Critical triggers alert, blocks release |
| Error rate | > 1% | > 5% | Critical blocks release, root cause investigation required |
| CPU usage | > 70% | > 90% | Check for abnormal load or memory leak |
| Memory growth | Sustained growth for 1 hour | Sustained growth for 4 hours | Possible memory leak, needs investigation |
| Throughput drop | < 50% of baseline | < 20% of baseline | Possible code regression or environment change |

### 4.3 Test Orchestration

Recommended load test orchestration:

1. **Single service test**: Test each service in isolation, no inter-service dependency interference.
2. **Integration test**: Deploy full Docker Compose environment, test inter-service communication latency.
3. **Regression test**: Run snapshot tests of core metrics before each deployment. Ensure they match the previous baseline.

## 5. Baseline Values Summary

The following table summarizes recommended baseline values for all services. P50 is the median expected value, P95 is the 95th percentile ceiling, and Max is the absolute upper limit.

| Service | Core Metric | P50 | P95 | Max | Tool |
|---------|-------------|-----|-----|-----|------|
| Realtime Data Service | Tag query throughput | 100,000 ops/s | 50,000 ops/s | 20,000 ops/s | Multi-threaded client |
| Realtime Data Service | Cache write latency | 5 us | 20 us | 50 us | High-precision timer |
| Realtime Data Service | MQTT inbound throughput | 10,000 msg/s | 5,000 msg/s | 2,000 msg/s | mosquitto_pub batch |
| History Service | Data ingestion rate | 5,000 rec/s | 2,000 rec/s | 1,000 rec/s | locust / wrk |
| History Service | Single tag query (1h) | 200 ms | 500 ms | 1 s | curl timing |
| History Service | Multi-tag trend (5 tags, 1h) | 500 ms | 1.5 s | 3 s | curl timing |
| AI Service | Single inference latency | 50 ms | 100 ms | 200 ms | locust / wrk |
| AI Service | Inference throughput | 200 req/s | 100 req/s | 50 req/s | wrk / hey |
| AI Service | Model load latency (< 1 MB) | 500 ms | 1 s | 2 s | curl timing |
| Marketplace Service | Model publish latency (5 MB) | 1 s | 2 s | 5 s | curl timing |
| Marketplace Service | Model download speed | 50 MB/s | 20 MB/s | 10 MB/s | curl timing |
| Marketplace Service | List query latency (100 models) | 50 ms | 100 ms | 200 ms | curl timing |
| MES Integration | Order receive throughput | 500 req/s | 200 req/s | 100 req/s | locust / wrk |
| MES Integration | Quality result throughput | 500 req/s | 200 req/s | 100 req/s | locust / wrk |
| MES Integration | Device status query latency | 50 ms | 150 ms | 300 ms | curl timing |
| MES Integration | Tag mapping query latency | 30 ms | 80 ms | 150 ms | curl timing |

## 6. Baseline Maintenance

- **Initial baseline establishment**: Execute the first comprehensive benchmark during the V0.8.1.0 release. Record all metrics.
- **Baseline update triggers**: Run benchmark regression for affected services after every architecture change, dependency upgrade, or critical path refactor.
- **Baseline document update**: Review baseline values in this document regularly as the product evolves. If actual performance stays 20% above or below the current baseline for 2 consecutive release cycles, update the baseline values and note the reason.
- **Non-functional bug gate**: Changes causing a P95 regression greater than 50% on a core metric must not be merged to main.

## Related Documents

- `docs/04-development/local-build-test-baseline.md` -- Local build and test baseline
- `docs/04-development/validation-evidence-policy.md` -- Validation evidence policy
- `.omo/notepads/roadmap-v0.2-to-v1.0/learnings.md` -- Microservice implementation learnings
- `docs/02-roadmap/v0.1-runtime-release-gate.md` -- Release gate
