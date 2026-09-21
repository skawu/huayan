# V0.1 Minimal Runtime Project

> Status: historical example / compatibility input
> Last updated: 2026-09-15
> Historical architecture reference: #410

## Purpose

This directory contains a historical V0.1-named Runtime/Designer example asset. The directory name is historical context; it does **not** declare the Product Version of a current Huayan build.

The `.hy` file may be used as a fixed compatibility input for focused loading or migration checks when the relevant test/Runtime path is actually built and executed.

## Contents

- `minimal-runtime-project.hy` — historical flat-shape project asset (`schemaVersion 1.1` in the asset)
  - 6 tags: temperature, pressure, motor_status, flow_rate, vibration, power_consumption
  - 1 overview page with IndustrialMetricCard/IndustrialStatusCard items
  - binding data used by historical RuntimeDataBridge / TagMetadataDisplay examples

The asset's internal schema/version fields are document-content facts and must not be interpreted as the current Huayan Product Version.

## Tags

| Name | Type | Default Value | Description |
|------|------|---------------|-------------|
| temperature | double | 23.5 | 温度模拟值 |
| pressure | double | 0.8 | 压力模拟值 |
| motor_status | string | "运行" | 电机状态 |
| flow_rate | double | 12.6 | 流量 |
| vibration | double | 0.15 | 振动值 |
| power_consumption | double | 45.2 | 功率消耗 |

## How to verify with the current build system

The supported public build entry is the repository-root `build.cmd`. For a Runtime-focused Windows/MSVC build:

```bat
build.cmd verify --scope runtime-minimal --platform win-msvc --config Debug
```

For a development build that also installs the Runtime artifact:

```bat
build.cmd dev --scope runtime-minimal --platform win-msvc --config Debug

build\win-msvc-debug-runtime-minimal\install\bin\HuayanRuntime.exe ^
  --project examples\v0.1\minimal-runtime-project\minimal-runtime-project.hy
```

Linux/GCC uses the same public entry and deterministic preset-derived path:

```bash
./build.cmd dev --scope runtime-minimal --platform linux-gcc --config Debug

build/linux-gcc-debug-runtime-minimal/install/bin/HuayanRuntime \
  --project examples/v0.1/minimal-runtime-project/minimal-runtime-project.hy
```

For a focused CTest investigation after a corresponding preset has been configured/built, use the preset build directory rather than the historical generic `build/` directory, for example:

```text
ctest --test-dir build/<platform>-<config-lower>-runtime-minimal --output-on-failure -R <registered-test-regex>
```

CTest names are defined by the current CMake registration. This README intentionally does not claim that historical names such as `ProjectFileReader` or `RuntimeSmoke` are registered today; confirm registration in the current build before using a regex as evidence.

## Acceptance semantics

- a file existing or parsing is not equivalent to Runtime startup PASS;
- `PASS`, `FAIL`, `SKIP`, and `NOT-RUN` are distinct outcomes;
- historical/example assets do not receive current release-credit unless a current registered test or real Runtime path exercises the claimed contract;
- private CI/Actions status is not acceptance evidence for this repository.

## References

- repository-root `build.cmd`
- `cmake/scope-targets.cmake`
- `cmake/scripts/HuayanBuild.cmake`
- `apps/runtime/CMakeLists.txt`
- `tests/README.md`
