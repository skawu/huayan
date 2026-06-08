# Third-Party Notices

> Status: active
> Target version: V0.8.2.0
> Maintainer: Project Owner
> Scope: third-party components, Qt modules, tools, optional external services, assets, and release package notices

Huayan / OpenHuayan is released under Apache License 2.0. This file records third-party components that are visible in the repository or planned as architecture-level external services. It is not a substitute for each upstream license file. Release packages must include the required upstream license notices for every bundled component.

## 1. Notice Rules

Before a component is added to source code, build scripts, release packages, examples, or long-lived documentation, it must be reviewed and recorded.

Each record should include:

- component name,
- upstream source,
- version, tag, commit, or package source,
- license,
- use in Huayan,
- integration method,
- whether it is bundled in release packages,
- security or license risk,
- related Issue / PR.

## 2. Current Visible Components

The following entries reflect the repository state visible at the time this document was created. They must be updated when PRs are merged, dependencies are removed, or release packaging changes.

### Qt 6.8.x

- Upstream: The Qt Project / Qt Group.
- Version baseline: Qt 6.8.x; repository configuration currently references Qt 6.8.3 paths in CMake.
- License: module-specific; not all Qt modules have the same license terms.
- Use: core UI framework for Designer and Runtime.
- Integration method: system Qt installation discovered by CMake; Windows deploy list copies selected Qt runtime libraries.
- Bundled in release package: yes, selected Qt runtime libraries may be bundled for Windows packages.
- Risk: every Qt module must be reviewed individually. GPL-only or Commercial-only modules must not enter the Apache-2.0 core.
- Related Issues / PRs: #343, #354.

Currently visible top-level Qt CMake components after #354 merge:

- Core
- Quick
- QuickControls2
- QuickTemplates2
- QuickLayouts
- QuickDialogs2
- Network
- Sql

`Charts` has been removed from the build; previously listed Qt Charts is no longer a blocking dependency.

### Qt Quick Controls implementation libraries for Windows packaging

- Upstream: The Qt Project / Qt Group.
- Version baseline: Qt 6.8.x.
- License: module-specific Qt license terms.
- Use: Windows packaging support for Quick Controls styles and dialogs.
- Integration method: CMake target-file install list for Windows builds.
- Bundled in release package: yes, on Windows packages when built.
- Risk: implementation and style modules must be checked against Qt module license terms before release.
- Related Issues / PRs: #343, #345.

Currently visible Windows deploy targets include QuickDialogs2 implementation libraries and QuickControls2 style implementation libraries. This notice does not itself approve all modules; it records that packaging must review them.

### libmodbus

- Upstream: https://github.com/stephane/libmodbus
- Repository path: `third_party/libmodbus`
- Version: v3.1.10 (git submodule, as confirmed during V0.2+ integration)
- License: LGPL-2.1-or-later (confirmed by `COPYING.LESSER` in submodule)
- Use: Modbus RTU/TCP protocol adapter in `gateways/modbus/`
- Integration method: Git submodule and `add_subdirectory(third_party/libmodbus)`
- Bundled in release package: statically linked into gateway binaries; LGPL notice and copy of license included in release package.
- Risk: LGPL-2.1 is compatible with Apache-2.0 when the library is used as a separate module (gateway). Release packages must include LGPL-2.1 license text.
- Related Issues / PRs: #346.

### CMake

- Upstream: https://cmake.org/
- Version: minimum required version is 3.22.
- License: BSD-3-Clause style CMake license.
- Use: build system generator.
- Integration method: external build tool; not vendored in this repository.
- Bundled in release package: no.
- Risk: none currently identified for release artifacts.

### C++ compiler and platform toolchain

- Upstream: platform dependent.
- Version: environment dependent.
- License: platform dependent.
- Use: compile C++ sources.
- Integration method: external developer / CI toolchain.
- Bundled in release package: no, except runtime libraries if packaging requires them.
- Risk: release packaging must not accidentally include unreviewed proprietary runtime redistributables.

### Ninja

- Upstream: https://ninja-build.org/
- Version: environment dependent.
- License: Apache-2.0.
- Use: optional build tool.
- Integration method: external developer / CI tool.
- Bundled in release package: no.
- Risk: none currently identified for release artifacts.

### NSIS

- Upstream: https://nsis.sourceforge.io/
- Version: environment dependent.
- License: zlib/libpng style license.
- Use: optional Windows installer generator through CPack.
- Integration method: external packaging tool.
- Bundled in release package: generated installer only; tool itself is not vendored.
- Risk: installer scripts and bundled runtime files must be reviewed before release.

### spdlog

- Upstream: https://github.com/gabime/spdlog
- Version: v1.15.0 (as declared in CMake FetchContent for gateways/opcua, services/realtime, services/project-mgmt)
- License: MIT
- Use: Fast structured logging library for C++ microservices (gateways, realtime, project-mgmt)
- Integration method: `FetchContent` from CMake; header-only + static library
- Bundled in release package: statically linked into respective service binaries; no separate runtime redistribution
- Risk: none — MIT license is fully permissive and compatible with Apache-2.0
- Related Issues / PRs: contributed across multiple V0.2-V0.4 waves

### open62541

- Upstream: https://github.com/open62541/open62541
- Version: v1.4.7 (as declared in `gateways/opcua/CMakeLists.txt`)
- License: MPL-2.0
- Use: OPC UA protocol adapter in `gateways/opcua/`
- Integration method: `FetchContent` from CMake; built from source, statically linked into `huayan_opcua_gateway`
- Bundled in release package: statically linked; MPL-2.0 license notice included in release package
- Risk: MPL-2.0 is file-based copyleft — compatible with Apache-2.0 when used as a separate process (gateway binary); no source redistribution obligation for unmodified use as a separate executable.
- Related Issues / PRs: V0.4.1.0 gateway wave

### Eclipse Paho MQTT C Client

- Upstream: https://github.com/eclipse/paho.mqtt.c
- Version: latest stable (fetched from tagged tarball at `/tmp/paho-c.tar.gz`)
- License: EPL-2.0
- Use: MQTT protocol support for `gateways/`, `services/realtime/`
- Integration method: `FetchContent` from CMake; built from source, statically linked via paho-mqtt-cpp externals symlink
- Bundled in release package: statically linked into gateway and realtime-service binaries; EPL-2.0 notice included in release package
- Risk: EPL-2.0 is compatible with Apache-2.0 projects when the EPL component is used as a separate compiled module (not merged into Apache-2.0 source). Release packages must include EPL-2.0 license text.
- Related Issues / PRs: V0.4.0.0–V0.4.1.0 waves

### Eclipse Paho MQTT C++ Client

- Upstream: https://github.com/eclipse/paho.mqtt.cpp
- Version: latest stable (fetched from tagged tarball at `/tmp/paho-cpp.tar.gz`)
- License: EPL-2.0
- Use: C++ MQTT client wrapper for `gateways/` (modbus, opcua) and `services/realtime/`
- Integration method: `FetchContent` from CMake with paho-mqtt-c dependency; built from source, statically linked
- Bundled in release package: statically linked; EPL-2.0 notice included in release package
- Risk: same as paho-mqtt-c — EPL-2.0 is compatible in separate compiled module scenario.
- Related Issues / PRs: V0.4.0.0–V0.4.1.0 waves

### cpp-httplib

- Upstream: https://github.com/yhirose/cpp-httplib
- Version: v0.18.0 (as declared in `services/project-mgmt/CMakeLists.txt`)
- License: MIT
- Use: HTTP server for `services/project-mgmt/` REST API
- Integration method: `FetchContent` from CMake (header-only library)
- Bundled in release package: no — header-only, compiled inline into `huayan_project_service` binary
- Risk: none — MIT license is fully permissive
- Related Issues / PRs: V0.4.2.0 wave

### Python Dependencies (Microservices)

The following Python packages are installed via `pip install -r requirements.txt` for Huayan microservices (AI, History, Marketplace, MES integration). They run in container images and are not statically linked into Huayan binaries.

| Package | Upstream | Version | License | Used by | Integration |
|---|---|---|---|---|---|
| **fastapi** | https://github.com/fastapi/fastapi | >=0.115.0 | MIT | ai, history, marketplace, mes | pip |
| **uvicorn[standard]** | https://github.com/encode/uvicorn | >=0.34.0 | BSD-3-Clause | ai, history, marketplace, mes | pip |
| **paho-mqtt** | https://github.com/eclipse/paho.mqtt.python | >=2.1.0 | EPL-2.0 / EDL-1.0 | ai, history | pip |
| **scikit-learn** | https://github.com/scikit-learn/scikit-learn | >=1.6.0 | BSD-3-Clause | ai | pip |
| **numpy** | https://github.com/numpy/numpy | >=1.26.0 | BSD-3-Clause | ai | pip |
| **pandas** | https://github.com/pandas-dev/pandas | >=2.2.0 | BSD-3-Clause | ai | pip |
| **joblib** | https://github.com/joblib/joblib | >=1.4.0 | BSD-3-Clause | ai | pip |
| **pydantic** | https://github.com/pydantic/pydantic | >=2.10.0 | MIT | ai, history, marketplace, mes | pip |
| **python-multipart** | https://github.com/andrew-d/python-multipart | >=0.0.20 | Apache-2.0 | marketplace, mes | pip |
| **httpx** | https://github.com/encode/httpx | >=0.27.0 | BSD-3-Clause | mes | pip |

- Bundled in release package: No — container images include these at runtime; not distributed as part of Huayan binary packages
- Risk: All packages use permissive (MIT, BSD, Apache-2.0, EPL/EDL) licenses. EPL-2.0 `paho-mqtt` Python binding follows same EPL compatibility notes as the C/C++ variant.
- Related Issues / PRs: V0.5–V0.8 microservice waves

### Go Dependencies (User Service)

The Go module at `services/user-service/go.mod` declares the following direct dependencies. Indirect/transitive dependencies are managed by the Go module system and listed in `go.sum`; they are not individually reviewed here but inherit license compatibility from their respective upstream.

| Package | Version | License | Use |
|---|---|---|---|
| **github.com/gin-gonic/gin** | v1.10.0 | MIT | HTTP framework for user-service REST API |
| **github.com/golang-jwt/jwt/v5** | v5.2.1 | MIT | JWT token generation and validation |
| **github.com/jackc/pgx/v5** | v5.7.2 | MIT | PostgreSQL driver for user persistence |
| **golang.org/x/crypto** | v0.31.0 | BSD-3-Clause | Password hashing and cryptographic utilities |

- Integration method: Go modules (`go mod tidy` + `go.sum`)
- Bundled in release package: compiled into `huayan_user_service` Go binary; not separately redistributed
- Risk: All direct dependencies use permissive licenses. Indirect dependencies from `go.sum` use permissive licenses (MIT, BSD, Apache-2.0, ISC) — no GPL or AGPL dependencies detected.
- Related Issues / PRs: V0.5+ user-service wave

### Playwright (npm)

- Upstream: https://github.com/microsoft/playwright
- Version: ^1.60.0 (as declared in `package.json`)
- License: Apache-2.0
- Use: API contract testing for Python microservices (integration/E2E tests)
- Integration method: `npm install` (dev dependency)
- Bundled in release package: No — dev/test only, not included in release packages or container images
- Risk: none — Apache-2.0 is fully compatible; dev-only dependency does not affect release artifacts
- Related Issues / PRs: V0.5+ testing infrastructure

## 3. Architecture-Level External Services

The following components are selected at the product architecture level but are not automatically approved as linked or bundled dependencies.

### PostgreSQL

- Upstream: https://www.postgresql.org/
- License: PostgreSQL License.
- Intended use: relational database service.
- Integration boundary: external service first; any client library must be reviewed separately.
- Bundled in release package: no, unless a future release explicitly packages a client or connector.
- Risk: credentials and connection strings must not be committed to repository, examples, project files, or logs.
- Related Issues: #349.

### TDengine

- Upstream: https://github.com/taosdata/TDengine
- License: to be reviewed for exact component and version before integration.
- Intended use: time-series database service.
- Integration boundary: external service first.
- Bundled in release package: no, unless a future release explicitly packages a client or connector.
- Risk: AGPL or other copyleft risk must be reviewed before any client or server component enters Huayan source, binary, or release packages.
- Related Issues: #343, #349.

### RustFS

- Upstream: https://github.com/rustfs/rustfs
- License: to be reviewed for exact component and version before integration.
- Intended use: object storage service.
- Integration boundary: external service first; any SDK or client library must be reviewed separately.
- Bundled in release package: no, unless a future release explicitly packages a client or connector.
- Risk: access keys, secret keys, endpoints, and bucket policies must not be committed to repository, examples, project files, or logs.
- Related Issues: #349.

## 4. Asset Notices

Industrial images, icons, fonts, screenshots, diagrams, templates, and mine-scene assets must be tracked separately when introduced.

Asset records must include:

- source,
- owner,
- license or authorization evidence,
- whether the asset may be open sourced,
- whether it can be bundled in release packages,
- whether it is raw reference material or production-ready asset,
- related Issue / PR.

Unauthorized third-party commercial assets must not be committed to the open-source core.

## 5. Release Package Notice Checklist

Before any release, customer demonstration package, or field trial package, reviewers must check:

- all bundled runtime dependencies are listed here,
- Qt modules bundled in the package have license review records,
- libmodbus link and redistribution obligations are documented if included,
- external services are not incorrectly represented as bundled Huayan components,
- third-party license files required by upstream projects are included where needed,
- no unauthorized commercial assets are packaged,
- SBOM records match the actual release package contents,
- no secrets, tokens, production endpoints, or customer data appear in examples or package metadata.

Release conclusion must be one of:

```text
GO / NO-GO / GO WITH RISKS
```

## 6. Maintenance Rules

This file must be updated when:

- a dependency is added, removed, upgraded, or replaced,
- a Qt module is added or removed,
- a submodule or vendored source directory is added,
- a release starts bundling a previously external component,
- a new asset source is added,
- SBOM output changes,
- license review changes a component status.

Changes that approve GPL-only, Commercial-only, AGPL, unknown-license, or commercial-term components for the Apache-2.0 core must trigger Owner Gate.
