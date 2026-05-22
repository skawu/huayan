# V0.1 Minimal Runtime Project

> Status: canonical
> Last updated: 2026-05-22
> Architecture baseline: #410

## Purpose

Minimal example project for V0.1 Runtime/Designer verification.
Can be used as a fixed input for smoke tests and manual Runtime loading.

## Contents

- `minimal-runtime-project.hy` — Project file in flat schema format (schemaVersion 1.1)
  - 6 tags: temperature, pressure, motor_status, flow_rate, vibration, power_consumption
  - 1 overview page with 6 IndustrialMetricCard/IndustrialStatusCard items
  - Tags include bindingModels compatible with RuntimeDataBridge / TagMetadataDisplay

## Tags

| Name | Type | Default Value | Description |
|------|------|---------------|-------------|
| temperature | double | 23.5 | 温度模拟值 |
| pressure | double | 0.8 | 压力模拟值 |
| motor_status | string | "运行" | 电机状态 |
| flow_rate | double | 12.6 | 流量 |
| vibration | double | 0.15 | 振动值 |
| power_consumption | double | 45.2 | 功率消耗 |

## How to verify

```bash
# Schema validation (requires ProjectFileReader test)
ctest --test-dir build --tests-regex "ProjectFileReader"

# Manual Runtime loading
./build/runtime/SCADARuntime --project examples/v0.1/minimal-runtime-project/minimal-runtime-project.hy

# Smoke test (after #473)
ctest --test-dir build --tests-regex "RuntimeSmoke"
```

## References

- #426 — Runtime smoke baseline
- #432 — Schema validation
- #448 — Tag metadata UI
- #461 — Runtime tag metadata entry
