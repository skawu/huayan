<div align="center">

<img src="assets/branding/huayan-software-horizontal.png" alt="Huayan" width="380">

**Open-source, model-driven industrial application platform**

Structured engineering models as the single core of truth across design, runtime, service integration, and delivery.

[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)](#quick-start)
[![Qt source](https://img.shields.io/badge/Qt%20source-6.8.3-41CD52.svg)](#quick-start)
[![CMake](https://img.shields.io/badge/CMake-%E2%89%A5%203.22-064F8C.svg)](#quick-start)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-4C8CBF.svg)](#quick-start)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](.github/PULL_REQUEST_TEMPLATE.md)

[简体中文](README.md) | English

</div>

---

## Versions and availability

**Huayan is in product development. No verified formal product installation package is currently available.** The following status was checked on 2026-12-23; consult [GitHub Releases](https://github.com/skawu/huayan/releases) and the corresponding version notes for live status.

| Version/channel | Actual status and access |
|---|---|
| [V0.1.0.0](https://github.com/skawu/huayan/releases/tag/v0.1.0.0) | Historical source release of the minimum credible Runtime loop, mock data only. Source archives are available, but no software installer assets were uploaded; not for production deployment. |
| [v0.3.0.0](https://github.com/skawu/huayan/tree/v0.3.0.0) | Historical Git tag without a corresponding GitHub Release; not a formal installer release. |
| [Representative historical D1 DEV pre-release record (1460622e)](https://github.com/skawu/huayan/releases/tag/d1-candidate-1460622e) | Windows x64 Debug / Qt 6.8.3 historical trial snapshot, retained as historical evidence only; neither the latest nor a complete list of candidates, nor the current source candidate, a production-signed release or field-accepted product. Downloading or deploying historical candidate assets is not recommended. On 2026-12-23, five historical evaluation signing-kit attachments were removed; the pre-release records and other attachments remain. Removal does not establish that previously obtained copies or trust-anchor risks are eliminated. Historical evaluation kits and candidate binaries that still trust old evaluation anchors must not be used on-site or in production. |
| Current source development | V0.8.2.1 is a development build identifier, not a released product version. The main/develop source configuration uses Qt 6.8.3. Qt 6.12.1 is the migration target with an independent development candidate, not yet qualified for formal release. Use the source-build instructions below. |

- [All tags](https://github.com/skawu/huayan/tags) · [Release status and delivery criteria (Chinese canonical index)](docs/zh-CN/11-版本发布/README.md) · [Historical development changes](CHANGELOG.md).
- Formal installation, upgrade, rollback, compatibility and support coverage must be provided and verified for the particular release. The capability descriptions below express product design and source-development scope, not a list of features shipped in the historical versions.

## What Huayan is

Huayan is a **model-driven industrial application platform**. Modeling, runtime execution, service integration, and engineering delivery revolve around engineering models, forming a chain that can be validated, reproduced, and reused.

| Dimension | How Huayan does it |
|---|---|
| Core of truth | Structured engineering models and machine-readable contracts (`schemas/`) |
| Deliverable | Validated, publishable runtime artifacts (RuntimePackage) |
| Reuse | Compose models with industry asset baselines |
| Extension | Explicit layer boundaries plus controlled protocol gateways and services |

Product semantics and capability statements follow the [product definition](docs/zh-CN/02-产品定义/Huayan产品定义.md), [product boundaries and non-goals](docs/zh-CN/02-产品定义/产品边界与非目标.md), and [capability map](docs/zh-CN/02-产品定义/产品能力地图.md).

## Capabilities

| Area | Content |
|---|---|
| Engineering modeling (Designer) | Project and asset modeling, screen and asset composition, binding, actions and alarms, history and trends, validation, publishing |
| Runtime execution | Runtime artifact loading and execution, state subscription, action closed loop, alarm trends, diagnostics |
| Platform services | Controlled services for engineering, assets, runtime, protocol adapters, publishing, governance (`services/hy-*`) |
| Protocol integration | Modbus, OPC UA, and MQTT adapters and gateways (CAN is a candidate capability) |
| Machine contracts | `schemas/` as the single contract source across modules, processes, and project files |
| Engineering governance | Unified build entry, layered testing, structure-boundary gates, documentation governance, AI collaboration rules |

## Architecture at a glance

```mermaid
flowchart LR
  S["schemas/<br/>machine contracts"] --> C["src/<br/>domain · application · runtime · gateways · storage"]
  C --> V["services/hy-*<br/>process assembly"]
  V --> A["apps/<br/>Designer · Runtime"]
  S -.->|contract constraints| A
```

Dependencies point inward, and Qt appears only in `apps/` or explicitly named adapters. The full definition of responsibilities, prohibitions, and the release-to-runtime chain lives in the [logical view](docs/zh-CN/04-系统架构/逻辑视图.md) and [HY-OD-002 overall design](docs/zh-CN/04-系统架构/HY-OD-002/README.md).

## Quick start

| Item | Requirement |
|---|---|
| Compiler | Windows: Visual Studio 2022 or the Qt-bundled MinGW; Linux: host GCC |
| Qt | **6.8.3** in the main/develop source configuration (required for Designer/Runtime; backend and gateways need no Qt). Build the independent Qt 6.12.1 migration candidate against its exact source and toolchain requirements; it is not a formal support claim. |
| CMake | ≥ 3.22; Ninja is taken from the Qt SDK when present |
| Dependencies | Prepared through submodules and offline artifacts; **no network download by default** |

The build chain needs no Python, PowerShell, or third-party package manager.

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan

# Windows
build.cmd doctor
build.cmd dev --scope designer
build.cmd dev --scope runtime-minimal

# Linux
./build.cmd doctor
./build.cmd dev --scope designer
./build.cmd dev --scope runtime-minimal
```

The actual Designer/Runtime artifact path depends on the selected platform, configuration, and build preset; **do not assume a fixed `build/bin` directory**. Follow the paths printed by the current `build.cmd` invocation and the supported artifact/run guidance in the [unified build guide](docs/zh-CN/07-开发指南/统一构建使用指南.md).

> `HuayanRuntime --project` is the current development/compatibility entry; the production chain is fixed as `Release Baseline → RuntimeSnapshot → RuntimePackage → Admission / Activation`, and the production Runtime loads only admitted RuntimePackages.

For backend or gateway work a narrow scope shortens the loop: `./build.cmd dev --scope backend-local` (options: `backend-local`, `gateway-dev`, `designer`, `runtime-minimal`, `desktop-core`, `full-platform`). See the [unified build guide](docs/zh-CN/07-开发指南/统一构建使用指南.md) for all commands, options, and troubleshooting.

## Repository layout

| Path | Purpose |
|---|---|
| `apps/` | User applications and UI adapters: `designer/`, `runtime/`, `common/` |
| `services/` | `hy-*` service entrypoints and lifecycle assembly |
| `src/` | Reusable platform code: domain, application, runtime, gateways, storage, and more |
| `schemas/` | Machine-readable contracts shared across modules and processes |
| `depends/` | Controlled third-party sources and offline artifacts |
| `deploy/` | Deployment and delivery assets (compose, k8s, k3s, charts, package) |
| `docs/` | Controlled documentation (`zh-CN` is canonical; en-US, de-DE, ru-RU entries exist) |
| `examples/` | Minimal sample, capability demos, and industry scenarios |
| `tests/` | Unit, contract, integration, gateway, end-to-end, benchmark, and smoke tests |
| `tools/` | Documentation gates, repository governance, and engineering tooling |
| `assets/` | Shared resources and design assets |

## Documentation

| Entry | Content |
|---|---|
| [Documentation center](docs/README.md) | All documentation entries and source-of-truth rules |
| [Chinese canonical documentation](docs/zh-CN/README.md) | Canonical human-readable source of truth, indexed by role |
| [Product definition](docs/zh-CN/02-产品定义/README.md) · [Requirements](docs/zh-CN/03-需求规格/README.md) | Positioning, capabilities, boundaries, formal requirements |
| [System architecture](docs/zh-CN/04-系统架构/README.md) · [Software design](docs/zh-CN/05-软件设计/README.md) | Architecture views, model system, layered design |
| [Development guide](docs/zh-CN/07-开发指南/README.md) | Quick start, unified build, boundary reference |
| [Deployment and operations](docs/zh-CN/09-部署运维/README.md) | Installation, offline deployment, configuration, upgrade/rollback, troubleshooting |
| [Testing and acceptance](docs/zh-CN/10-测试验收/README.md) · [User documentation](docs/zh-CN/12-用户文档/README.md) | Test and acceptance criteria, Designer/Runtime guides |
| [English documentation](docs/en-US/README.md) | English documentation entry |

## Project status and sources of truth

- The project is under active development. Actual release status is established by [GitHub Releases](https://github.com/skawu/huayan/releases), the corresponding tag and artifact evidence. The [CHANGELOG](CHANGELOG.md) preserves historical development records; it does not establish release status on its own.
- Only documents with `lifecycle_code: effective` and `source_role: canonical` are authoritative.
- Field-level engineering facts come from `schemas/`, code, CMake, and tests. ZenTao is authoritative for product plans, requirements, development tasks, progress and product acceptance; GitHub retains engineering technical collaboration and verification evidence, not a parallel task-management entry point.

## Contributing

1. Open an Issue (atomic task) first, then an independent branch and pull request.
2. Respect the architecture boundaries and [`.github/PULL_REQUEST_TEMPLATE.md`](.github/PULL_REQUEST_TEMPLATE.md); never bypass gates.
3. Choose the supported validation route/profile/Scope that matches the changed surface and run the **narrowest sufficient** checks. Documentation, governance, and other narrow changes do not use bare `build.cmd verify` as a universal minimum; when product/build surfaces are affected, run `build.cmd verify` with the applicable Scope.
4. Add scope-specific verification (contract, integration, QML launch, install-tree smoke) as required; local results only prove the current host environment.
5. Changes are reviewed by the owners in `.github/CODEOWNERS`, and CI must pass.

AI tools may participate in development, but must enter through the root [AGENTS.md](AGENTS.md) and follow the `.agents/` rules (it is the only AI agent root entry).

## Security

Please do not disclose security vulnerabilities through public issues; follow [SECURITY.md](SECURITY.md).

## License and third parties

- Huayan is released under the [Apache License 2.0](LICENSE).
- Third-party components and licenses are listed in [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
