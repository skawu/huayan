# Huayan Dependency Review Gate

> Status: draft
> Target version: V0.0.0.1
> Maintainer: Project Owner
> Scope: third-party dependencies, Qt modules, external data components, release dependency governance

Huayan / OpenHuayan is an Apache-2.0, model-driven industrial application platform. The project does not plan to rely on Qt commercial licensing for the open-source core. Every dependency must therefore be reviewed before it enters source code, build scripts, release packages, examples, or long-lived documentation.

This document defines the dependency intake gate used by maintainers and AI workers.

## 1. Goals

The dependency review gate exists to prevent:

- GPL-only, Commercial-only, AGPL, or unreviewed dependencies from entering the Apache-2.0 core.
- Qt modules with incompatible licensing from being treated as automatically acceptable.
- runtime, build-time, test-only, optional, and external-service dependencies from being mixed together.
- release packages from shipping components that are not recorded in third-party notices or SBOM records.
- AI workers from adding dependencies without a reviewable license, security, and supply-chain trail.

## 2. Dependency Categories

Every dependency must be classified before it is used.

| Category | Meaning | Examples | Review requirement |
| --- | --- | --- | --- |
| Runtime dependency | Loaded or linked by Designer / Runtime in normal use | Qt Core, Qt Quick, protocol client libraries | Full review required |
| Build dependency | Required only to build the project | CMake, Ninja, compilers | Record if pinned or bundled |
| Test dependency | Required only for tests or validation | test fixtures, mock tools | Record if vendored or downloaded |
| Development tool | Used by maintainers but not shipped | formatters, scanners | Record if required by workflows |
| Optional integration | Used only when a feature is enabled | database clients, object storage clients | Review before implementation |
| External service | Runs outside Huayan process boundary | PostgreSQL server, TDengine server, RustFS server | Document service boundary and client dependency separately |
| Asset dependency | Images, icons, fonts, media, templates | industrial assets | Source and license inventory required |

## 3. License Policy

### 3.1 Allowed by default after registration

These licenses are generally compatible with the Apache-2.0 core when used normally, but the dependency still must be registered:

- Apache-2.0
- MIT
- BSD-2-Clause / BSD-3-Clause
- ISC
- Zlib
- PostgreSQL License

Registration must include name, upstream, version, license, purpose, and whether the component is shipped.

### 3.2 Conditionally allowed

These licenses may be acceptable only after the link model, distribution model, and release obligations are clear:

- LGPL-2.1-or-later
- LGPL-3.0-or-later
- MPL-2.0
- EPL-2.0
- Unicode / ICU-style licenses

Conditional dependencies must document dynamic/static linking mode, release packaging status, user replaceability, source redistribution or notice obligations, and replacement options.

### 3.3 Requires Owner Gate

The following require Project Owner or Project Owner proxy review before implementation:

- AGPL-licensed code, libraries, SDKs, or server components that may affect the Apache-2.0 core.
- GPL-compatible but copyleft libraries proposed for direct linking.
- dependencies with unclear or missing license files.
- dependencies with dual licensing where the open-source option is GPL-only or AGPL.
- dependencies that require accepting commercial terms.
- dependencies that introduce telemetry, cloud dependency, account login, or non-local-first behavior.
- dependencies used in safety-relevant Runtime or protocol execution paths.

### 3.4 Prohibited for the open-source core unless a separate compliant path is approved

These must not enter the Apache-2.0 core by default:

- GPL-only modules or libraries.
- Commercial-only libraries.
- libraries that require Qt commercial licensing for the intended use.
- AGPL code directly linked into or embedded in the Apache-2.0 core.
- dependencies without identifiable upstream source or license.
- unauthorized third-party commercial assets.
- dependencies that require committing secrets, tokens, private package credentials, or production endpoints.

## 4. Qt Module Review Rules

Qt modules are not automatically acceptable just because the project uses Qt.

Before adding a Qt module, record Qt module name, CMake component, QML import if any, exact Qt version license terms, runtime/build usage, release packaging impact, and replacement strategy when the module is GPL-only or Commercial-only.

### 4.1 Qt modules currently allowed in principle after registration

The current Huayan baseline uses Qt 6 / QML / C++ / CMake. Modules such as Qt Core, Qt Quick, Qt Quick Controls, Qt Quick Layouts, Qt Network, and Qt SQL may be reviewed as normal Qt dependencies when their license terms are compatible with the open-source core.

### 4.2 Qt modules that must be treated as high risk

Any Qt module documented as GPL-only, Commercial-only, or not available under a compatible LGPL / permissive license must be blocked from the open-source core until a compliant path is approved.

Known examples to check carefully include, but are not limited to:

- Qt Charts.
- Qt Graphs.
- Qt MQTT.
- Qt HTTP Server.
- Qt QML Compiler.
- Qt Virtual Keyboard.

This list is not exhaustive. Always verify the exact module and Qt version before use.

### 4.3 Qt Charts rule

Qt Charts must not be used as the default trend or chart solution for Huayan's Apache-2.0 open-source core without a compliant alternative path. Trend and chart needs should prefer self-developed Qt Quick / QML rendering or another dependency that passes this review gate.

## 5. AGPL and External Service Boundary

AGPL components require special handling.

Huayan may evaluate an AGPL component only as an external service if all of the following are true:

- the AGPL component is not copied into the Huayan source tree,
- the AGPL library is not linked into Designer or Runtime,
- the service runs as a separately deployed process,
- Huayan communicates through a documented network protocol or API boundary,
- the client library used by Huayan has its own acceptable license or is isolated behind a separate Owner Gate decision,
- release notes and deployment docs clearly state the external service boundary.

If these conditions are not met, the task must be blocked and escalated through Owner Gate.

## 6. Known Data Component Baseline

The following data components are currently selected at the product architecture level. This does not mean their client libraries are automatically approved for direct linking.

| Component | Intended role | Baseline handling |
| --- | --- | --- |
| PostgreSQL | relational database | external service; client library must be reviewed before code integration |
| TDengine | time-series database | high-risk license boundary; treat as external service first; client integration requires Owner Gate if AGPL risk applies |
| RustFS | object storage | external service; SDK/client dependency must be reviewed before code integration |

Secrets, connection strings, access keys, and production endpoints must not be committed to source code, examples, project files, logs, or documentation.

## 7. Dependency Record Fields

Every approved or proposed dependency must have a record with these fields:

```markdown
## <Dependency name>

- Upstream:
- Version / tag / commit:
- License:
- Category: runtime / build / test / tool / optional / external-service / asset
- Integration method: system package / submodule / vendored source / package manager / external service / generated artifact
- Link or runtime mode: static / dynamic / process boundary / not shipped
- Used by:
- Shipped in release package: yes / no / optional
- Security notes:
- License obligations:
- Replacement option:
- Owner Gate required: yes / no
- Review status: proposed / accepted / blocked / replaced
```

## 8. New Dependency PR Checklist

A PR that adds, updates, or changes a dependency must include:

- [ ] dependency name and upstream source,
- [ ] exact version, tag, commit, or package constraint,
- [ ] license and compatibility conclusion,
- [ ] dependency category,
- [ ] integration method,
- [ ] whether it is shipped in release packages,
- [ ] security or vulnerability notes if known,
- [ ] third-party notice / SBOM update plan,
- [ ] whether Owner Gate is required,
- [ ] rollback or replacement plan.

If any item is unknown, the PR must be marked blocked or needs-owner-gate. Do not guess.

## 9. Current Visible Dependency Notes

This section records dependencies visible from the current repository state and should be expanded by future tasks.

### Qt 6.8.x

- Category: runtime / build integration.
- Integration method: system Qt installation discovered by CMake.
- Review status: accepted in principle for the core Qt/QML baseline, but each module still requires module-level review.
- Risk: individual modules may be GPL-only or Commercial-only.
- Required action: keep a Qt module allowlist / blocklist in dependency records.

### Qt Charts

- Category: currently visible high-risk Qt module / runtime link path before remediation.
- Integration method observed before remediation: CMake `Charts` component and `Qt6::Charts` link references.
- Review status: blocked for the Apache-2.0 open-source core unless a compliant alternative path is approved.
- Remediation status: #344 / PR #354 removes Qt Charts from the current build chain. This dependency must remain recorded until the removal PR is merged and verified.
- Replacement option: self-developed Qt Quick / QML trend rendering or another dependency that passes this review gate.
- Owner Gate required: yes if anyone proposes reintroducing Qt Charts.

### libmodbus

- Category: existing linked protocol dependency, not optional in the current visible CMake baseline.
- Integration method: Git submodule under `third_party/libmodbus`; added by top-level CMake and linked from `HuayanShared`.
- Review status: conditionally allowed only after dedicated license, version pin, link-mode, packaging, replaceability, and notice review.
- Related task: #346.
- Risk: LGPL obligations must be documented before release packaging.
- Required action: either keep it as a registered linked dependency with LGPL compliance records, or add an explicit build option that makes it optional.

### PostgreSQL

- Category: external service / future client dependency.
- Review status: server selected as product architecture component; client library not automatically approved.
- Required action: document client dependency and credential handling before code integration.

### TDengine

- Category: external service / future time-series component.
- Review status: high-risk until license and client integration path are reviewed.
- Required action: treat as external service first; trigger Owner Gate if AGPL code or client library may enter core.

### RustFS

- Category: external service / future object storage component.
- Review status: server selected as product architecture component; SDK/client dependency not automatically approved.
- Required action: document SDK/client license, credential handling, and release boundary before code integration.

## 10. Release Review Requirements

Before release, customer demonstration package, or field trial package, reviewers must check:

- all runtime dependencies are registered,
- all bundled dependencies appear in third-party notices,
- SBOM records are generated or explicitly marked pending,
- Qt module list contains no GPL-only or Commercial-only modules,
- no unreviewed dependency was added through CMake, QML imports, scripts, submodules, package manifests, or copied source,
- examples and project files contain no real credentials,
- dependency-related Actions failures are classified according to Huayan AI Project OS rules.

Release conclusion must be one of:

```text
GO / NO-GO / GO WITH RISKS
```

Final release readiness remains an Owner Review Gate decision.

## 11. AI Worker Rules

AI workers must not add a dependency just because it solves an implementation task quickly.

AI workers must:

- read this document before adding dependencies,
- search the repository for existing dependency records,
- classify the dependency and license,
- avoid GPL-only, Commercial-only, AGPL, unknown-license, or secret-requiring dependencies,
- use `blocked` or `needs-owner-gate` when license or security status is unclear,
- avoid modifying business code in the same PR as dependency governance unless the Issue explicitly allows it.

AI workers must not:

- commit API keys, tokens, credentials, private package URLs, or production connection strings,
- vendor third-party code without recording source and license,
- add Qt modules without module-level license review,
- claim dependency review passed without evidence,
- bypass Owner Gate for high-risk dependencies.

## 12. Change Control

Changes to this document must go through GitHub Issue and PR review.

Any change that would allow GPL-only, Commercial-only, AGPL, unknown-license, or commercial-term dependencies into the Apache-2.0 core must trigger Owner Gate.
