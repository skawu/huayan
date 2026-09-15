<div align="center">

<img src="logo/huayan-software-horizontal.png" alt="Huayan" width="380">

**Open-source, model-driven industrial application platform**

For industrial sites and engineering delivery: model once, then validate, publish, and reuse.

[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)](#build-from-source)
[![Qt](https://img.shields.io/badge/Qt-6.8.3-41CD52.svg)](#build-from-source)
[![CMake](https://img.shields.io/badge/CMake-%E2%89%A5%203.22-064F8C.svg)](#build-from-source)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-4C8CBF.svg)](#build-matrix)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](.github/PULL_REQUEST_TEMPLATE.md)

[简体中文](README.md) | English

</div>

---

## Contents

- [What Huayan is](#what-huayan-is)
- [Capabilities](#capabilities)
- [Architecture at a glance](#architecture-at-a-glance)
- [Quick start](#quick-start)
- [Build matrix](#build-matrix)
- [Repository layout](#repository-layout)
- [Examples and industry scenarios](#examples-and-industry-scenarios)
- [Documentation](#documentation)
- [Deployment and delivery](#deployment-and-delivery)
- [Project status and sources of truth](#project-status-and-sources-of-truth)
- [Contributing](#contributing)
- [Security](#security)
- [License and third parties](#license-and-third-parties)

## What Huayan is

Huayan is a **model-driven industrial application platform**. Structured engineering models are the single core of truth, and they connect application design, runtime execution, service integration, and engineering delivery into one chain that can be validated, reproduced, and reused.

Four design directions:

| Dimension | How Huayan does it |
|---|---|
| Core of truth | Structured engineering models and machine-readable contracts (`schemas/`) as the single source across modules and processes |
| Deliverable | Validated, publishable runtime artifacts (RuntimePackage) with reproducible engineering results |
| Reuse | Compose models with industry asset baselines, keeping capability in the platform and asset layers |
| Extension | Explicit layer boundaries plus controlled protocol gateways and services, with auditable extension points |

Product semantics, boundaries, and capability statements follow the [product definition](docs/zh-CN/02-产品定义/Huayan产品定义.md), [product boundaries and non-goals](docs/zh-CN/02-产品定义/产品边界与非目标.md), and [capability map](docs/zh-CN/02-产品定义/产品能力地图.md).

## Capabilities

| Area | Content |
|---|---|
| Engineering modeling (Designer) | Industrial application IDE: project and asset modeling, screen and asset composition, data binding, actions and alarms, history and trends, validation, and publishing |
| Runtime execution | Loads and executes runtime artifacts: state subscription, action closed loop, alarm trends, diagnostics, and on-site operation |
| Platform services | Controlled services for engineering, assets, runtime, protocol adapters, publishing, and governance (`services/hy-*`) |
| Protocol integration | Modbus, OPC UA, and MQTT adapters and gateways (CAN is a candidate capability), buildable as standard C++ without Qt |
| Machine contracts | `schemas/` is the single machine-readable contract source shared across modules, processes, and project files |
| Industry baselines | Reusable delivery samples and industry asset baselines for process and discrete manufacturing |
| Engineering governance | Unified build entry, layered testing, structure-boundary gates, documentation governance, and AI collaboration rules |

## Architecture at a glance

Huayan's architecture is defined by four lines: **logical layers**, **dependency direction**, **machine contracts**, and the **release-to-runtime chain**. Model semantics come from the model system design, responsibilities and prohibitions are fixed by the logical view, cross-module communication is constrained by machine contracts, and engineering results become immutable runtime artifacts along the release chain. Authoritative references: [HY-ARCH-LOG-001 logical view](docs/zh-CN/04-系统架构/逻辑视图.md) and [HY-OD-002 overall design and system architecture](docs/zh-CN/04-系统架构/HY-OD-002/README.md).

### Logical layers

```mermaid
flowchart TD
  subgraph UI["User applications and UI — apps/"]
    designer["Designer: engineering modeling · business logic workspace · validation and simulation"]
    runtimeApp["Runtime: runtime projection · on-site operation · diagnostics"]
  end
  subgraph ASM["Process assembly — services/hy-*"]
    services["Startup · configuration · public API adapters · health and lifecycle"]
  end
  subgraph CORE["Application and runtime core — src/application · src/runtime"]
    core["Use cases · ports · project and business logic runtime instances · scheduling and coordination"]
  end
  subgraph DOM["Domain and foundation — src/domain · src/foundation"]
    domain["Model semantics projection · invariants · foundation capabilities"]
  end
  subgraph EXT["External boundary — src/gateways · protocols · storage · infrastructure · adapters"]
    ext["Modbus / OPC UA / MQTT · history and object storage · infrastructure"]
  end
  subgraph CT["Machine contracts — schemas/"]
    contracts["Persistence contracts · cross-process contracts · external contracts"]
  end
  designer -->|application ports| core
  runtimeApp -->|application ports| core
  services --> core
  core --> domain
  ext -->|dependencies point inward| core
  contracts -.->|contract constraints| core
  contracts -.-> ext
  contracts -.-> designer
```

| Logical area | Responsibility | Primary carriers | Prohibited |
|---|---|---|---|
| User applications and UI | User tasks, business logic design and runtime projection, Qt/QML composition, UI adapters | `apps/` | Domain rules, production business execution, backend implementations |
| Process assembly | Startup, configuration, public API adapters, health and lifecycle | `services/` | UI, duplicated domain rules |
| Application and runtime core | Use cases, ports, project runtime instances, business logic runtime instances, scheduling | `src/application`, `src/runtime` | Process entrypoints, Qt types, protocol sessions |
| Domain and foundation | Projection of approved model semantics, invariants, foundation capabilities | `src/domain`, `src/foundation` | Redefining the model system, external implementations, reverse dependencies |
| External boundary | Gateways, protocols, storage, infrastructure, and adapters | `src/gateways`, `protocols`, `storage`, `infrastructure`, `adapters` | Owning model semantics, business rules, or business logic definitions |
| Machine contracts | Persistence, cross-process, and external contracts | `schemas/` | Hand-written second mirrors, concrete instances, unapproved second project contracts |
| SDK and tools | Public extension surface, business nodes, build/generate/migrate/govern tooling | `sdk/`, `tools/` | Product runtime logic, production scripts that bypass verification |
| Deployment and assets | Installation, environments, business logic templates, delivery assets | `deploy/`, `assets/` | Product source code, customer site instances |

**Dependency direction points inward**: `infrastructure / adapters / gateways / protocols / storage → application / runtime → domain → foundation`. `services` may depend on `src`, while `src` must never depend on `services`; `apps` uses core capabilities through application ports or public contracts.

### Release-to-runtime chain

```mermaid
flowchart LR
  A["Verified project Effective Baseline"] --> B["Release Baseline"]
  B --> C["RuntimeSnapshot · immutable runtime semantic snapshot"]
  C --> D["RuntimePackage · version-locked immutable package"]
  D --> E["Deployment / Load"]
  E --> F["Admission / Activation"]
  F --> G["runtime.engine · business logic runtime instance"]
  G --> H["History / Audit · long-term evidence"]
```

Engineering revision state and release facts are independent: engineering results first form an Effective Baseline, and the release chain then derives the Release Baseline, RuntimeSnapshot, and RuntimePackage. The production Runtime loads only **admitted** RuntimePackages; it never loads a Designer working copy or a mutable ProjectDocument.

### Hard boundaries

- Qt exists only in `apps/` or explicitly named Qt adapters; inner layers use standard C++20, link no Qt, include no Qt headers, and expose no Qt types.
- `services/hy-*` performs process assembly only; reusable logic must live in an explicit `src` layer.
- Cross-module, cross-service, and cross-process contracts go into `schemas/`; internal types must not replace them.
- The 13 target deployment units are uniquely registered by ADR-HY-007; a candidate capability becomes a process only after an ADR covering independent deployment, data ownership, isolation, or failure domains.
- `src/common`, `src/iec61499`, and `src/storage/rustfs` are controlled migration exceptions, not templates for new code.
- The `backend-local` and `gateway-dev` scopes link no Qt library at all.

See [source boundaries](src/README.md), [services](services/README.md), the [logical view](docs/zh-CN/04-系统架构/逻辑视图.md), and [system architecture](docs/zh-CN/04-系统架构/README.md).

## Quick start

### Requirements

| Item | Requirement |
|---|---|
| Compiler | Windows: Visual Studio 2022 (MSVC x64) or the Qt-bundled MinGW; Linux: host GCC |
| Qt | **6.8.3** (required for Designer/Runtime; `backend-local` and `gateway-dev` need no Qt library) |
| CMake | ≥ 3.22 (minimum compatibility baseline: Ubuntu 22.04 LTS; the Qt SDK `Tools/CMake` is preferred when present) |
| Ninja | Qt SDK `Tools/Ninja` preferred, PATH fallback |
| Git | Provided by the host; `ccache` is optional and never blocks a build |
| Third-party dependencies | Prepared in a controlled way through submodules or offline artifacts; **no network download by default** |

The build chain requires **no Python, no PowerShell, and no third-party package manager**.

### 1. Get the source

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
```

### 2. Check the environment

```bash
# Windows
build.cmd doctor

# Linux / macOS (POSIX branch of the same build.cmd)
./build.cmd doctor
```

`doctor` inspects the Qt SDK root, Qt kit, CMake, Ninja, compiler, Git, ccache, presets, and the dependency lock, then reports the products and artifacts declared by the current scope.

### 3. Build and run unit tests

```bash
# Windows
build.cmd dev

# Linux / macOS
./build.cmd dev
```

For backend or gateway work only, a narrow scope shortens the inner loop:

```bash
./build.cmd dev --scope backend-local
./build.cmd dev --scope gateway-dev
```

### 4. Verify before submitting

```bash
# Windows
build.cmd verify

# Linux / macOS
./build.cmd verify
```

`verify` is a superset of `dev`: it additionally performs strict dependency validation (submodules must sit at the commits locked in `dependence/dependencies.lock.json`) plus contract / integration / boundary test layers.

### 5. Run

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project examples/runtime-minimal/minimal-demo.hy
```

> `HuayanRuntime --project <project-file.hy>` is the **development/compatibility entry** that exists in the current code for implementation validation and migration; it does not mean the production Runtime is approved to load a ProjectDocument directly. The target production chain is `Release Baseline → RuntimeSnapshot → RuntimePackage → Admission / Activation`, and the production Runtime loads only admitted RuntimePackages.

Full paths and troubleshooting: [developer quick start](docs/zh-CN/07-开发指南/开发者快速开始.md), [unified build guide](docs/zh-CN/07-开发指南/统一构建使用指南.md), and [troubleshooting guide](docs/zh-CN/09-部署运维/故障诊断指南.md).

## Build matrix

The single public entry point is the root `build.cmd` — one file that works both as Windows Batch and POSIX Shell, delegating to `CMake Script Mode → CMakePresets → CMake/CTest/CPack`.

```bash
build.cmd <doctor|dev|verify|release|clean|help> [options]

  --scope     backend-local | designer | runtime-minimal | desktop-core | gateway-dev | full-platform
  --config    Debug | Release
  --platform  win-msvc | win-mingw | linux-gcc
  --preset    use a CMakePresets name directly
  --qt-prefix Qt 6.8.3 kit prefix
  --jobs N    parallel build jobs
```

| Scope | Builds | Qt | Typical use |
|---|---|---|---|
| `backend-local` | Standard C++ backend service skeleton | Forbidden | Services and domain work |
| `gateway-dev` | Standard C++ protocol gateways | Forbidden | Protocol adapter work |
| `designer` | Designer engineering IDE | Required | Modeling and configuration work |
| `runtime-minimal` | Runtime product only | Required | On-site runtime and Runtime development |
| `desktop-core` | Designer + Runtime | Required | Desktop product integration |
| `full-platform` | Designer + Runtime + services + gateways | Mixed | Full-platform build and release |

`CMakePresets.json` (schema v3) configure/build/test presets are public and can be used directly for IDE integration and diagnosis; a bare `cmake -B ...` remains a controlled compatibility and low-level diagnostic path only, never a new development or release entry.

| Action | Semantics |
|---|---|
| `doctor` | Environment and toolchain check (Qt SDK / kit / compiler / CMake / Ninja / dependency lock) |
| `dev` | Configure + build + unit tests |
| `verify` | `dev` + contract/integration/boundary tests + install + install-smoke |
| `release` | `verify` + package + clean-directory smoke + manifest/SBOM/license/SHA-256 |
| `clean` | Remove build and install directories |

## Repository layout

| Path | Purpose |
|---|---|
| `apps/` | User-facing applications and UI adapters: `designer/`, `runtime/`, `common/` |
| `services/` | `hy-*` service process entrypoints, configuration, API exposure, and lifecycle assembly |
| `src/` | Reusable platform code: domain, application, runtime, gateways, storage, messaging, model, platform, uibridge, and more |
| `schemas/` | Machine-readable contracts shared across modules, services, and processes |
| `dependence/` | Controlled third-party sources and offline artifacts (libmodbus, open62541, paho.mqtt.c, rapidjson, spdlog) |
| `deploy/` | Deployment and delivery assets: `charts/`, `compose/`, `k3s/`, `k8s/`, `package/` |
| `docs/` | Controlled lifecycle documentation and multilingual entries (`zh-CN` is canonical; `en-US`, `de-DE`, `ru-RU` also exist) |
| `examples/` | Sample projects, industry suites, and a minimal runtime example |
| `tests/` | Unit, contract, integration, gateway, IEC 61499, end-to-end, benchmark, and smoke tests |
| `tools/` | Repository governance, documentation gates, CI, and engineering tooling |
| `assets/` | Shared resources and design assets |

## Examples and industry scenarios

| Example | Description |
|---|---|
| [`examples/runtime-minimal/minimal-demo.hy`](examples/runtime-minimal/minimal-demo.hy) | Minimal runnable project for `HuayanRuntime --project` |
| [`examples/v0.2/`](examples/v0.2/) | Capability demos for alarm rules, trend configuration, and MQTT data sources |
| [`examples/projects/industry/`](examples/projects/industry/) | Oil and gas, chemical, power grid, steel, cement, non-ferrous metals, coal mining, pharmaceutical, food and beverage, discrete manufacturing, water, and transportation scenarios |
| [`examples/projects/`](examples/projects/) | Reusable delivery projects and experimental samples |

## Documentation

| Entry | Content |
|---|---|
| [Documentation center](docs/README.md) | All documentation entries and source-of-truth rules |
| [Chinese canonical documentation](docs/zh-CN/README.md) | Canonical human-readable source of truth, indexed by role |
| [Product definition](docs/zh-CN/02-产品定义/README.md) | Positioning, capability map, boundaries, and non-goals |
| [Requirements](docs/zh-CN/03-需求规格/README.md) | Formal requirements |
| [System architecture](docs/zh-CN/04-系统架构/README.md) | Overall design (HY-OD-002), model system, ADRs |
| [Software design](docs/zh-CN/05-软件设计/README.md) | Layer and module design |
| [Development guide](docs/zh-CN/07-开发指南/README.md) | Quick start, unified build, boundary reference |
| [Deployment and operations](docs/zh-CN/09-部署运维/README.md) | Installation, offline deployment, configuration, upgrade/rollback, troubleshooting |
| [Testing and acceptance](docs/zh-CN/10-测试验收/README.md) | Test strategy and acceptance criteria |
| [User documentation](docs/zh-CN/12-用户文档/README.md) | Designer user guide and Runtime operation guide |
| [English documentation](docs/en-US/README.md) | English documentation entry |

## Deployment and delivery

`deploy/` provides container and cluster delivery assets (Docker Compose, Kubernetes, K3s, Helm charts) plus release packaging scripts. Releases are produced by the unified `release` action and include a manifest, SBOM, license, and SHA-256 information. See the [deploy directory](deploy/README.md) and the [deployment overview](docs/zh-CN/09-部署运维/部署运维总览.md).

## Project status and sources of truth

- The project is under **active development**: interfaces, models, and project formats may still evolve; release content follows the [CHANGELOG](CHANGELOG.md) and release notes.
- The Chinese canonical documentation tree is the sole current human-readable source of truth; only documents with `lifecycle_code: effective` and `source_role: canonical` are authoritative.
- **Field-level facts take precedence**: `schemas/`, code, CMake configuration, and tests outrank prose. Documentation must never redefine product semantics.
- Dynamic work, progress, handover, and validation evidence belong in GitHub Issues and Pull Requests, not in document bodies.

See the [product definition](docs/zh-CN/02-产品定义/Huayan产品定义.md) and [product boundaries](docs/zh-CN/02-产品定义/产品边界与非目标.md) for the full semantics.

## Contributing

1. **Start from a task**: every change maps to a GitHub Issue (atomic task) plus an independent branch and pull request.
2. **Respect the boundaries**: follow the [architecture boundaries](#architecture-at-a-glance) and [`.github/PULL_REQUEST_TEMPLATE.md`](.github/PULL_REQUEST_TEMPLATE.md); never bypass `scripts` or gates to edit a baseline directly.
3. **Self-check locally**: run at least `build.cmd verify` (or `./build.cmd verify`) before submitting; local results only prove the current host environment.
4. **Add scope-specific verification**: contract tests, integration tests, QML launch checks, install-tree smoke, and documentation gates may be required by the task, a component README, CMake, or CI.
5. **Review and merge**: changes are reviewed by the owners listed in `.github/CODEOWNERS`, and CI (build/test, documentation quality, structure boundary, text encoding, release) must pass.

### AI agents

AI tools may participate in development, but they **must enter through the root [AGENTS.md](AGENTS.md)** and follow the `.agents/` rules, architecture boundaries, verification requirements, and documentation-language requirements. `AGENTS.md` is the only AI agent root entry; there is no second entry.

## Security

Please do not disclose security vulnerabilities through public issues; follow [SECURITY.md](SECURITY.md). Runtime project/resource loading, Designer-generated project files, and protocol gateway parsing paths are security-sensitive areas.

## License and third parties

- Huayan is released under the [Apache License 2.0](LICENSE).
- Third-party components and their licenses are listed in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md); controlled dependencies live under `dependence/`.
