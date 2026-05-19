# Huayan SBOM Specification

> Status: draft
> Target version: V0.0.0.1
> Maintainer: Project Owner
> Scope: SBOM format, generation timing, minimum fields, release review, AI worker rules

Huayan / OpenHuayan must maintain a Software Bill of Materials for release packages, customer demonstration packages, and field trial packages. This document defines the minimum SBOM expectations before an automated generator is selected.

## 1. Goals

The SBOM process must help reviewers answer:

- Which third-party components are present in the repository or release package?
- Which components are runtime dependencies, build dependencies, test dependencies, optional integrations, external services, or assets?
- Which licenses apply?
- Which components are bundled and which are only external services?
- Which components require Owner Gate because of GPL-only, Commercial-only, AGPL, unknown, or commercial-term risk?
- Which dependency records must be reflected in `THIRD-PARTY-NOTICES.md`?

## 2. Accepted SBOM Formats

Huayan should use at least one standard SBOM format.

Preferred formats:

- SPDX JSON.
- CycloneDX JSON.

Until automated generation is available, a manually maintained draft SBOM may be stored as Markdown or JSON if it contains the minimum fields listed in this document.

Recommended future paths:

```text
sbom/huayan.spdx.json
sbom/huayan.cyclonedx.json
sbom/release/<version>/huayan.spdx.json
sbom/release/<version>/huayan.cyclonedx.json
```

## 3. SBOM Scope

SBOM records must distinguish the following scopes.

| Scope | Include in SBOM | Notes |
| --- | --- | --- |
| Source repository | yes | dependencies visible in source, submodules, vendored code, package manifests |
| Runtime package | yes | components shipped with Designer / Runtime |
| Build tools | yes, if pinned or required | CMake, Ninja, compilers, packagers |
| Test tools | yes, if vendored or required by release validation | may be separate from runtime SBOM |
| External services | record boundary | PostgreSQL, TDengine, RustFS are external-service records unless bundled |
| Assets | yes, if bundled | include source and license / authorization status |
| Generated files | yes, if shipped and derived from third-party input | document source relationship |

## 4. Minimum Component Fields

Each SBOM component must record:

```yaml
name:
version:
upstream:
license:
category: runtime | build | test | tool | optional | external-service | asset
integration_method: system | submodule | vendored | package-manager | external-service | generated | manual
link_or_runtime_mode: static | dynamic | process-boundary | not-shipped | unknown
used_by:
bundled_in_release: yes | no | optional | unknown
source_path:
notice_required: yes | no | unknown
owner_gate_required: yes | no
risk: none | license | security | supply-chain | unknown
review_status: proposed | accepted | blocked | replaced | external-only
related_issue_or_pr:
notes:
```

If any field is unknown, the component must not be treated as fully accepted for release.

## 5. Initial Component Inventory

The following inventory should be used as the initial source for a draft SBOM. It must be reconciled with `THIRD-PARTY-NOTICES.md` before release.

### Qt 6.8.x

- Category: runtime.
- Integration method: system Qt installation; selected runtime libraries may be packaged on Windows.
- Source path: top-level `CMakeLists.txt` and Windows deploy target list.
- Review status: accepted only at framework baseline level; each module requires module-level license review.
- Risk: module-specific license risk.
- Related issues: #343, #344, #345.

### libmodbus

- Category: optional / protocol dependency.
- Integration method: Git submodule.
- Source path: `third_party/libmodbus` and `.gitmodules`.
- Review status: proposed / requires dedicated review.
- Risk: LGPL obligations and release packaging boundary.
- Related issues: #346.

### PostgreSQL

- Category: external-service.
- Integration method: external service boundary.
- Review status: selected architecture component; client dependency not yet approved.
- Risk: credential handling and future client dependency review.
- Related issues: #349.

### TDengine

- Category: external-service.
- Integration method: external service boundary.
- Review status: selected architecture component; client dependency not yet approved.
- Risk: license boundary and AGPL/copy-left handling must be reviewed before integration.
- Related issues: #343, #349.

### RustFS

- Category: external-service.
- Integration method: external service boundary.
- Review status: selected architecture component; SDK/client dependency not yet approved.
- Risk: access key / secret key handling and client dependency review.
- Related issues: #349.

### Build and packaging tools

- CMake: build tool; minimum version 3.22.
- Ninja: optional build tool; environment dependent.
- NSIS: optional Windows installer generator through CPack.
- Compilers and system runtimes: environment dependent; review required if bundled.

## 6. Generation Timing

SBOM records must be reviewed or generated at these points:

1. When adding a new dependency.
2. When adding a new Qt module.
3. When adding a submodule or vendored source directory.
4. When changing packaging behavior.
5. Before release candidate creation.
6. Before customer demonstration package or field trial package creation.
7. When a dependency vulnerability or license risk is reported.

## 7. Release Security Gate Checklist

Before release, reviewers must confirm:

- SBOM exists for the release scope or a documented manual inventory exists.
- SBOM matches `THIRD-PARTY-NOTICES.md`.
- Qt module list is current and has no unresolved GPL-only / Commercial-only risk.
- libmodbus status is resolved if it is built or shipped.
- PostgreSQL / TDengine / RustFS are correctly recorded as external services unless packaged.
- No unknown-license component is bundled.
- No production secrets, tokens, access keys, or customer data are present in examples, project files, or release metadata.
- Every high-risk component has an Owner Gate decision or is excluded from the release.

Release conclusion must be:

```text
GO / NO-GO / GO WITH RISKS
```

## 8. Relationship to Other Documents

SBOM records must stay consistent with:

- `THIRD-PARTY-NOTICES.md`
- `docs/04-development/DEPENDENCY_REVIEW.md`
- `SECURITY.md`
- release readiness audits under `docs/07-audits/`
- packaging and build documentation

If these documents conflict, release reviewers must block release until the discrepancy is resolved or explicitly accepted through Owner Gate.

## 9. AI Worker Rules

AI workers must:

- update SBOM rules or records when adding, removing, or changing dependencies,
- distinguish external service from bundled dependency,
- avoid claiming a dependency is release-ready without a license and packaging review,
- mark unknown fields as `unknown` instead of guessing,
- avoid committing generated SBOM files that contain local absolute paths, private package URLs, secrets, or machine-specific data.

AI workers must not:

- use SBOM generation as permission to add a dependency,
- hide high-risk dependencies in examples, scripts, or generated files,
- treat external services as bundled dependencies or bundled dependencies as external-only,
- mark GPL-only, Commercial-only, AGPL, or unknown-license components as accepted without Owner Gate.

## 10. Future Automation

Future automation may add:

- SPDX JSON generation.
- CycloneDX JSON generation.
- dependency diff checks in PR.
- release package SBOM verification.
- vulnerability scanning.
- license allowlist / blocklist checks.

Automation must not replace Owner Gate for high-risk dependency decisions.
