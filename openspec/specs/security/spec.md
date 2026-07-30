---
title: Huayan Security & Compliance Specification
version: 1.0.0
status: draft
domain: security
maintainer: Project Owner
sources:
  - AGENTS.md
  - .agents/skills/security-buddy/SKILL.md
  - docs/zh-CN/08-安全合规/安全开发生命周期规范.md
  - docs/zh-CN/08-安全合规/依赖与许可证基线.md
  - docs/zh-CN/05-软件设计/Runtime核心详细设计.md
  - docs/zh-CN/10-测试验收/验证与确认策略.md
---

# Huayan Security & Compliance Specification

## 1. Overview

Huayan is an Apache-2.0, model-driven industrial application platform. Security and compliance govern every stage: development, code review, dependency intake, project file handling, runtime access, release packaging, and AI agent operations.

This spec consolidates all security boundaries, review processes, license policies, secrets management rules, input validation requirements, logging constraints, SBOM specification, release gates, and external access boundaries into a single authoritative reference.

Primary domains:

| Current fact source | Responsibility |
|---|---|
| `AGENTS.md` | Commit, credential, MCP, external tool and Owner Gate boundaries |
| `.agents/skills/security-buddy/SKILL.md` | Security review workflow |
| `docs/zh-CN/08-安全合规/安全开发生命周期规范.md` | Lifecycle controls, sensitive information, review and release security |
| `docs/zh-CN/08-安全合规/依赖与许可证基线.md` | Dependency intake, license, provenance and SBOM baseline |
| `docs/zh-CN/05-软件设计/Runtime核心详细设计.md` | Runtime, QML, Adapter and external-control boundaries |
| `docs/zh-CN/10-测试验收/验证与确认策略.md` | Security verification status and evidence rules |

## 2. Security Boundaries

### 2.1 Commit Security Boundary

**Purpose**: Prevent secrets, credentials, and production data from entering the repository.

| Rule | Enforcement |
|---|---|
| Never commit API keys, tokens, certificates, passwords, production configuration, or customer data | Mandatory pre-commit check; security-buddy scans git diff |
| Environment variable templates and placeholder config files are allowed | Use `***` or `your-xxx-here` placeholders |
| `.env` files must not be tracked in git | `.env` must be in `.gitignore` |
| Examples and tests must use mock or placeholder values only | See docs/zh-CN/08-安全合规/安全开发生命周期规范.md §8 for allowed placeholders |

### 2.2 Owner Gate Security Boundary

**Purpose**: External integrations and high-risk operations require human approval.

| Gate Item | Authority | Source |
|---|---|---|
| MCP server installation or enablement | Owner Gate required | AGENTS.md §安全边界 |
| Credential or secret access outside environment variables | Owner Gate required | AGENTS.md §安全边界 |
| Webhook registration or modification | Owner Gate required | AGENTS.md §安全边界 |
| Network permission changes (new outbound/inbound) | Owner Gate required | AGENTS.md §安全边界 |
| External Skill or Plugin evaluation or use | Owner Gate required before use | AGENTS.md §安全边界 |
| Worker adding external tools to project default config | Prohibited | AGENTS.md §安全边界 |
| AGPL component evaluation for integration | Owner Gate required | docs/zh-CN/08-安全合规/依赖与许可证基线.md §5 |
| TDengine client direct linking | Owner Gate required if copyleft risk | docs/zh-CN/08-安全合规/安全开发生命周期规范.md §3 |

### 2.3 AI Agent Security Boundary

**Purpose**: AI workers must operate within security constraints without bypassing gates.

| Rule | Source |
|---|---|
| Workers must not enable MCP, hooks, webhooks, external Skill Pack, auto-fix loop, auto-merge, or auto-close by default | AGENTS.md |
| Workers must not commit API keys, tokens, credentials, private package URLs, or production connection strings | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Workers must not add dependencies without reading docs/zh-CN/08-安全合规/依赖与许可证基线.md | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Workers must not claim dependency review passed without evidence | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Workers must not bypass Owner Gate for high-risk dependencies | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Workers must not hide high-risk dependencies in examples, scripts, or generated files | docs/zh-CN/08-安全合规/依赖与许可证基线.md §9 |

## 3. OWASP Guidelines Application

**Purpose**: Apply OWASP Top 10 and project-specific security rules to all code changes.

### 3.1 Vulnerability Classes

| OWASP Category | Huayan Application | Review Method |
|---|---|---|
| A01: Broken Access Control | Runtime service adapter permissions; write path authorization | Code review + boundary check |
| A02: Cryptographic Failures | Secrets stored in project files; credentials in logs | Secret scanning (grep) |
| A03: Injection | SQL query construction; shell command composition; file path construction | Parameterized queries; input sanitization |
| A04: Insecure Design | QML direct external access; unmodeled protocol writes | Architecture review |
| A05: Security Misconfiguration | Production config in repo; debug logging in release | Configuration leak scan |
| A06: Vulnerable Components | Unreviewed dependencies; GPL-only Qt modules | Dependency review gate |
| A07: Identification & Authentication Failures | Credential source; weak credential patterns | Credential source review |
| A08: Software & Data Integrity Failures | Unverified submodule sources; vendored code without license | SBOM + supply chain review |
| A09: Security Logging & Monitoring Failures | Secrets in logs; missing redaction | Log security scan |
| A10: Server-Side Request Forgery | External adapter URL construction; protocol endpoint injection | Input validation + path normalization |

### 3.2 Security-Buddy Scan Checklist

Every PR must pass these checks (from security-buddy SKILL.md):

| Check ID | Check Name | Method | Severity |
|---|---|---|---|
| SEC-001 | Secret scan | grep for `password`, `token`, `secret`, `api_key`, `cert`, `.env` in git diff | Must-Fix |
| SEC-002 | Log security scan | Search `qDebug`, `qWarning`, `spdlog`, `std::cout` for credential output | Must-Fix |
| SEC-003 | Injection scan | Check user input handling for SQL, command injection, path traversal | Must-Fix |
| SEC-004 | Path traversal scan | Verify user-controlled file I/O paths are normalized and range-limited | Must-Fix |
| SEC-005 | License scan | Audit new `find_package`, `FetchContent` for GPL-only / Commercial-only | Must-Fix |
| SEC-006 | Config leak scan | Check for production config, connection strings, API endpoints in diff | Must-Fix |

## 4. Code Security Review Process

**Purpose**: Systematic security review workflow for every code change.

### 4.1 Security Review Flow

```
git diff (changed files)
  -> security-buddy scan (SEC-001 through SEC-006)
  -> classification: Must-Fix / Should-Fix / Info
  -> Must-Fix items block PR merge
  -> fixes verified by re-scan
  -> report written to PR Review comment
```

### 4.2 Trigger Conditions

| Trigger | Action |
|---|---|
| PR Review requiring security check | Run security-buddy |
| New dependency added | License scan + dependency registration |
| New user input handling logic | Injection scan |
| Issue or PO explicitly requests security review | Full scan |
| Pre-release final security check | Full scan + release security gate |

### 4.3 Must-Fix Criteria

Findings that block PR merge:

- Hard-coded API keys, tokens, passwords, or certificates in source code
- Production credentials, connection strings, or customer endpoints in examples, tests, docs, or logs
- GPL-only or Commercial-only dependency introduced
- SQL command injection or shell injection through unsanitized user input
- Unvalidated path traversal in file I/O
- Missing credential redaction in log output
- QML direct access to external systems (database, object storage, devices)

### 4.4 Should-Fix Criteria

Findings that should be addressed but may not block PR:

- Debug logging that may expose non-secret but sensitive system paths
- Missing input validation on less exposed code paths
- Comments or documentation that reference outdated security patterns
- Test fixtures that contain placeholder values too close to production format

## 5. Dependency License Policy

**Purpose**: Prevent incompatible or high-risk licenses from entering the Apache-2.0 open-source core.

### 5.1 License Categories

| Category | Examples | Policy |
|---|---|---|
| Allowed by default (after registration) | Apache-2.0, MIT, BSD-2/3-Clause, ISC, Zlib, PostgreSQL License | Registration required: name, upstream, version, license, purpose, shipped status |
| Conditionally allowed | LGPL-2.1+, LGPL-3.0+, MPL-2.0, EPL-2.0, Unicode/ICU | Document linking mode, packaging, replaceability, notice obligations |
| Requires Owner Gate | AGPL, GPL-compatible copyleft for direct linking, unclear license, dual-license with GPL-only option, telemetry dependencies | Project Owner approval before implementation |
| Prohibited for open-source core | GPL-only, Commercial-only, Qt commercial-only modules, AGPL directly linked, no-identifiable-source, requires committing secrets | Must not enter Apache-2.0 core |

### 5.2 Qt Module Rules

| Rule | Detail |
|---|---|
| Qt modules are not automatically acceptable | Each module requires module-level license review |
| Qt Charts | Prohibited for default trend/chart solution in open-source core; prefer self-developed QML rendering |
| High-risk Qt modules | Qt Charts, Qt Graphs, Qt MQTT, Qt HTTP Server, Qt QML Compiler, Qt Virtual Keyboard — verify terms before use |
| Module allowlist/blocklist | Maintain in dependency records; update when adding modules |

### 5.3 New Dependency PR Requirements

Every dependency-introducing PR must include:

- Dependency name and upstream source
- Exact version, tag, commit, or package constraint
- License and compatibility conclusion
- Dependency category (runtime / build / test / tool / optional / external-service / asset)
- Integration method (system / submodule / vendored / package-manager / external-service)
- Whether shipped in release packages
- Security or vulnerability notes if known
- Third-party notice / SBOM update plan
- Whether Owner Gate is required
- Rollback or replacement plan

### 5.4 Data Component Baseline

| Component | Role | Current Status |
|---|---|---|
| PostgreSQL | Relational database | External service; client library not yet approved |
| TDengine | Time-series database | External service; client requires Owner Gate if AGPL risk |
| RustFS | Object storage | External service; SDK/client not yet approved |

## 6. Secrets Management

**Purpose**: Ensure credentials, tokens, and sensitive configuration are never stored in repository assets.

### 6.1 Forbidden Storage Locations

Credentials must not appear in:

- `.hy` project files
- QML files
- Example projects
- Checked-in JSON / YAML / INI config files
- Test fixtures
- Screenshots
- Logs
- PR bodies or comments
- Published documentation
- CMake configuration presets
- Environment variable templates that contain real values

### 6.2 Allowed Credential Sources

| Source | Notes |
|---|---|
| Environment variables | Preferred for development and CI |
| Local protected runtime config outside repository | Deployment-specific configuration |
| OS credential store | For production deployments |
| Deployment-specific secret management | Kubernetes secrets, HashiCorp Vault, etc. |
| Operator-provided runtime configuration | At startup or deployment time |
| `secretRef` model fields (future) | Project file stores only reference key, never secret value |

### 6.3 Safe vs Unsafe Patterns

| Context | Safe | Unsafe |
|---|---|---|
| Connection string | `postgresql://app_user:***@postgres-primary:5432/huayan` | `postgresql://real_user:real_password@10.1.2.3:5432/customer_prod` |
| Object storage | `endpoint=object-storage-alias bucket=huayan-demo accessKey=*** secretKey=***` | `RUSTFS_ACCESS_KEY=real-access-key` |
| Project file credential | `"credentialRef": "secret://huayan/tdengine/main"` | `"password": "real-password"` |
| Log output | `postgres://user:***@db-alias:5432/huayan` | `postgres://real_user:real_password@10.1.2.3:5432/customer_prod` |

## 7. Input Validation Rules

**Purpose**: Prevent injection attacks through user-controlled input.

### 7.1 Validation Scope

| Input Type | Validation Rule | Reference |
|---|---|---|
| SQL queries | Must use parameterized queries; no string concatenation | OWASP A03, security-buddy SEC-003 |
| Shell commands | Must not construct commands from user input; use structured APIs | OWASP A03, security-buddy SEC-003 |
| File paths | Must normalize and restrict to allowed directory range | OWASP A03, security-buddy SEC-004 |
| Protocol endpoints | Must validate URL/IP format and port range | Runtime external access boundary |
| QML user input | Must pass through ActionExecutor, not execute raw commands | Runtime external access boundary §3 |
| Configuration values | Must validate against expected schema before use | Runtime external access boundary §4 |

### 7.2 Path Traversal Prevention

| Rule | Implementation |
|---|---|
| Normalize user-provided paths | Resolve `..` and symlinks before access |
| Restrict access to allowed base directory | Reject paths outside project or config directory |
| Do not use user input directly as file paths | Use safe abstractions or allowlist-based resolution |
| Validate file extensions for write operations | Reject unexpected or executable extensions |

### 7.3 QML Input Boundary

QML must not:

- Construct or execute SQL queries
- Open raw sockets to industrial devices
- Contain production IP addresses, passwords, access keys, or tokens
- Hard-code Modbus register maps for production systems
- Call object storage APIs directly
- Perform protocol write operations directly
- Bypass RuntimeDataBridge or TagService for tag values

## 8. Logging Security

**Purpose**: Prevent sensitive information leakage through logs and diagnostics.

### 8.1 Allowed Log Content

| Content | Examples |
|---|---|
| Data source ID | `ds-trend-primary` |
| Service name | `TrendService`, `TagService` |
| Safe endpoint alias | `postgres-primary`, `tdengine-main` |
| Connection state | `connecting`, `connected`, `degraded`, `disconnected`, `error` |
| Error category | `timeout`, `auth-failed`, `not-found` |
| Retry count | `retry=3` |
| Quality state | `good`, `uncertain`, `bad`, `stale`, `simulated`, `unavailable` |
| Non-sensitive reason code | `ERR_CONNECTION_TIMEOUT` |

### 8.2 Forbidden Log Content

| Content | Examples |
|---|---|
| Raw passwords | Any plaintext password |
| Tokens | JWT, API tokens, session tokens |
| Access keys | Cloud or object storage access keys |
| Secret keys | Cloud or object storage secret keys |
| Full production connection strings | Complete database URLs with credentials |
| Customer data payloads | Actual industrial process data values |
| Private certificates or keys | Any PEM or DER formatted private key material |

### 8.3 Redaction Requirements

| Context | Redacted Format |
|---|---|
| Database connection | `postgresql://user:***@host:port/database` |
| Object storage | `endpoint=alias accessKey=*** secretKey=***` |
| TDengine connection | `user=*** password=*** state=connected` |
| MQTT broker | `mqtt://client:***@broker-alias:1883` |
| HTTP API | `https://user:***@api-alias/v1/` |

## 9. Runtime External Access Boundary

**Purpose**: Ensure all external data access passes through controlled service layers, not through QML or unmediated components.

### 9.1 Allowed Data Path

```
External system
  -> ProtocolAdapter / DataSourceNode / service adapter
  -> RuntimeDataBridge
  -> TagService / quality model
  -> BindingEngine
  -> QML property binding
```

### 9.2 Prohibited Data Path

```
QML / visual component
  -> device / protocol / database / object storage / external HTTP endpoint
```

### 9.3 Layer-Specific Rules

| Layer | Allowed | Not Allowed |
|---|---|---|
| QML visual components | Display bound values, emit UI events, show diagnostics | Direct device / protocol / database / object storage access |
| BindingEngine | Map model binding to UI properties | Fetch external data directly |
| ActionExecutor | Execute modeled Runtime actions | Bypass EventFlow or execute unmodeled external writes |
| RuntimeDataBridge | Receive normalized tag values and quality | Own raw driver-specific UI logic |
| TagService | Maintain tag value and quality state | Store credentials or endpoint secrets |
| ProtocolAdapter / DataSourceNode | Connect to external systems through controlled config | Expose raw credentials to QML |
| ProjectDocument / `.hy` | Store model structure and non-secret config references | Store production passwords, tokens, access keys, or machine-specific absolute paths |

### 9.4 Protocol Write Boundary

Protocol writes are higher risk than read-only data collection. Before adding a write path:

- Define action model source and target tag or device mapping
- Specify permission and confirmation boundary
- Record audit fields and failure mode
- Define retry and idempotency behavior
- Provide operator-visible diagnostics
- Specify emergency stop or safe-state assumptions

QML must not execute protocol writes directly. UI events go through EventFlow / ActionExecutor and controlled adapter APIs.

### 9.5 Adapter Minimum Requirements

Every external adapter must define:

- Adapter ID and data source ID
- Connection state (disabled / configuring / connecting / connected / degraded / disconnected / error)
- Quality state (good / uncertain / bad / stale / simulated / unavailable)
- Timeout behavior and retry strategy
- Degraded mode
- Error categories and safe diagnostic output
- Credential source boundary
- Whether writes are allowed and whether they require confirmation, permission, or audit

## 10. SBOM Specification

**Purpose**: Maintain a Software Bill of Materials for release packages, customer demonstration packages, and field trial packages.

### 10.1 SBOM Format

| Requirement | Detail |
|---|---|
| Preferred formats | SPDX JSON, CycloneDX JSON |
| Manual fallback | Markdown or JSON with minimum fields (see below) |
| Storage path | `sbom/huayan.spdx.json` or `sbom/release/<version>/huayan.spdx.json` |

### 10.2 Minimum Component Fields

Each SBOM component record must include:

| Field | Description |
|---|---|
| name | Component name |
| version | Exact version, tag, or commit |
| upstream | Upstream source URL |
| license | SPDX license identifier |
| category | runtime / build / test / tool / optional / external-service / asset |
| integration_method | system / submodule / vendored / package-manager / external-service / generated / manual |
| link_or_runtime_mode | static / dynamic / process-boundary / not-shipped / unknown |
| used_by | Which modules use this component |
| bundled_in_release | yes / no / optional / unknown |
| source_path | Path in repository |
| notice_required | yes / no / unknown |
| owner_gate_required | yes / no |
| risk | none / license / security / supply-chain / unknown |
| review_status | proposed / accepted / blocked / replaced / external-only |
| related_issue_or_pr | Issue or PR number |
| notes | Additional context |

### 10.3 SBOM Generation Timing

SBOM must be reviewed or generated at:

1. New dependency added
2. New Qt module added
3. Submodule or vendored source directory added
4. Packaging behavior changed
5. Before release candidate creation
6. Before customer demonstration package or field trial package creation
7. When dependency vulnerability or license risk is reported

### 10.4 SBOM Scope

| Scope | Include |
|---|---|
| Source repository dependencies | Yes |
| Runtime package (shipped components) | Yes |
| Build tools (if pinned or required) | Yes |
| Test tools (if vendored or required by release validation) | Yes |
| External services | Record boundary (external-service, not bundled) |
| Assets (images, fonts, templates) | Yes, if bundled |
| Generated files (if shipped from third-party input) | Yes, document source relationship |

## 11. Release Security Gate

**Purpose**: Pre-release checklist to ensure release packages comply with security and compliance requirements.

### 11.1 Checklist Items

| ID | Check | Pass/Fail |
|---|---|---|
| RSG-001 | SECURITY.md exists and supports current branch / release scope | Required |
| RSG-002 | docs/zh-CN/08-安全合规/依赖与许可证基线.md exists; new dependencies registered | Required |
| RSG-003 | THIRD-PARTY-NOTICES.md and SBOM updated and synchronized | Required |
| RSG-004 | Qt module whitelist: no GPL-only / Commercial-only module enters core or release package | Required |
| RSG-005 | Third-party dependency check: license, version, source, integration method, release inclusion | Required |
| RSG-006 | Secret check: no production passwords, tokens, API keys, object storage keys, or workflow credentials in project files, examples, docs, or logs | Required |
| RSG-007 | QML / Runtime / ProtocolAdapter boundary: QML does not directly connect to external systems | Required |
| RSG-008 | Data component check: PostgreSQL, TDengine, RustFS comply with external service and license rules | Required |
| RSG-009 | Release conclusion: GO / NO-GO / GO WITH RISKS | Required |

### 11.2 Release Conclusion

```
GO / NO-GO / GO WITH RISKS
```

Only Project Owner or proxy can approve GO for actual release.

### 11.3 Verification Method

- Manual review of documents listed in checklist
- Git diff / text encoding check for release notes, examples, project files
- Ensure no unreviewed dependencies or credentials
- Ensure Qt modules comply with whitelist
- Ensure external service boundaries are respected
- Mark GO / NO-GO / GO WITH RISKS in release PR body or release notes

### 11.4 Current Status

This document establishes the boundary and checklist. It does not implement enforcement code. Future automation may add:

- Pre-release SBOM validation
- Automated dependency license verification
- Static scan for secrets in `.hy` files, QML, logs, and examples
- CI gating for release candidates

## 12. PR Review Security Checklist

**Purpose**: Checklist for every PR that touches QML, Runtime services, protocol adapters, database access, object storage access, project loading, or logging.

| Check | Detail |
|---|---|
| No QML direct access to real devices, protocols, databases, object storage, or external HTTP APIs | Verify QML imports and runtime calls |
| External data enters through ProtocolAdapter / DataSourceNode / RuntimeDataBridge / TagService | Verify data flow path |
| Project files do not contain secrets, tokens, production connection strings, or local absolute paths | Static scan |
| Logs redact credentials and sensitive endpoints | Log output review |
| Adapter states and quality states are defined | Verify state machine |
| Failure modes and degraded states visible to Runtime diagnostics | Error handling review |
| Protocol writes go through modeled EventFlow / ActionExecutor and audit boundaries | Write path review |
| New dependency or client library covered by dependency review | License scan |
| Release package behavior documented when component is bundled | Packaging review |

If any item fails, the PR must be blocked, split, or escalated through Owner Gate depending on severity.

## 13. AI Worker Security Rules

**Purpose**: AI agent constraints for security-sensitive operations.

### 13.1 Mandatory Actions

| Rule | Source |
|---|---|
| Update SBOM rules when adding, removing, or changing dependencies | docs/zh-CN/08-安全合规/依赖与许可证基线.md §9 |
| Distinguish external service from bundled dependency | docs/zh-CN/08-安全合规/依赖与许可证基线.md §9 |
| Read docs/zh-CN/08-安全合规/依赖与许可证基线.md before adding dependencies | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Search repository for existing dependency records | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Classify dependency and license before use | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Use `blocked` or `needs-owner-gate` when license or security status is unclear | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Avoid modifying business code in same PR as dependency governance unless Issue explicitly allows | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |

### 13.2 Prohibited Actions

| Action | Source |
|---|---|
| Commit API keys, tokens, credentials, private package URLs, or production connection strings | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Vendor third-party code without recording source and license | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Add Qt modules without module-level license review | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Claim dependency review passed without evidence | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Bypass Owner Gate for high-risk dependencies | docs/zh-CN/08-安全合规/依赖与许可证基线.md §11 |
| Use SBOM generation as permission to add a dependency | docs/zh-CN/08-安全合规/依赖与许可证基线.md §9 |
| Hide high-risk dependencies in examples, scripts, or generated files | docs/zh-CN/08-安全合规/依赖与许可证基线.md §9 |
| Mark GPL-only, Commercial-only, AGPL, or unknown-license components as accepted without Owner Gate | docs/zh-CN/08-安全合规/依赖与许可证基线.md §9 |
| Commit generated SBOM files with local absolute paths, private package URLs, secrets, or machine-specific data | docs/zh-CN/08-安全合规/依赖与许可证基线.md §9 |

## 14. Reference Mapping

**Purpose**: Map each spec section to its source documents for traceability.

| Spec Section | Primary Source |
|---|---|
| §2 Security Boundaries | AGENTS.md §安全边界 |
| §3 OWASP Guidelines | security-buddy SKILL.md |
| §4 Code Security Review | security-buddy SKILL.md |
| §5 Dependency License Policy | docs/zh-CN/08-安全合规/依赖与许可证基线.md |
| §6 Secrets Management | docs/zh-CN/08-安全合规/安全开发生命周期规范.md |
| §7 Input Validation Rules | security-buddy SKILL.md, docs/zh-CN/05-软件设计/Runtime核心详细设计.md |
| §8 Logging Security | docs/zh-CN/08-安全合规/安全开发生命周期规范.md, docs/zh-CN/05-软件设计/Runtime核心详细设计.md |
| §9 Runtime External Access | docs/zh-CN/05-软件设计/Runtime核心详细设计.md |
| §10 SBOM Specification | docs/zh-CN/08-安全合规/依赖与许可证基线.md |
| §11 Release Security Gate | docs/zh-CN/08-安全合规/安全开发生命周期规范.md |
| §12 PR Review Checklist | docs/zh-CN/05-软件设计/Runtime核心详细设计.md §9, security-buddy SKILL.md |
| §13 AI Worker Rules | docs/zh-CN/08-安全合规/依赖与许可证基线.md, docs/zh-CN/08-安全合规/依赖与许可证基线.md |
