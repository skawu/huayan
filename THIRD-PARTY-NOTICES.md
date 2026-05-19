# Third-Party Notices

> Status: draft
> Target version: V0.0.0.1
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
- Version / commit: to be confirmed by submodule pin during #346.
- License: to be confirmed during #346; expected to require LGPL obligation review.
- Use: Modbus protocol integration candidate.
- Integration method: Git submodule and `add_subdirectory(third_party/libmodbus)`.
- Bundled in release package: to be determined by link and packaging mode.
- Risk: license obligations, dynamic/static linking mode, and redistributable artifacts must be documented before release.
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
