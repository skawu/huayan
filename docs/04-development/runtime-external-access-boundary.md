# Runtime External Access Boundary

> Status: draft
> Target version: V0.1.0.0
> Related issue: #348
> Scope: QML, Runtime, ProtocolAdapter, DataSourceNode, RuntimeDataBridge, TagService, project files, logs, external systems

Huayan / OpenHuayan is a model-driven industrial application platform. Runtime and Designer must keep external access behind controlled service boundaries. QML must not directly connect to real devices, databases, object storage, or industrial protocols.

This document defines the minimum external access boundary checklist for Runtime and protocol integration work.

## 1. Core Rule

External data must enter Huayan Runtime through controlled Runtime services and adapters.

Allowed path:

```text
External system
  -> ProtocolAdapter / DataSourceNode / service adapter
  -> RuntimeDataBridge
  -> TagService / quality model
  -> BindingEngine
  -> QML property binding
```

Disallowed path:

```text
QML / visual component
  -> device / protocol / database / object storage / external HTTP endpoint
```

QML can render state, trigger modeled actions, and display diagnostics. QML must not own credentials, connection strings, low-level protocol calls, or direct database clients.

## 2. Boundary by Layer

| Layer | Allowed | Not allowed |
| --- | --- | --- |
| QML visual components | display bound values, emit UI events, show diagnostics | direct device / protocol / database / object storage access |
| BindingEngine | map model binding to UI properties | fetch external data directly |
| ActionExecutor | execute modeled Runtime actions | bypass EventFlow or execute unmodeled external writes |
| RuntimeDataBridge | receive normalized tag values and quality | own raw driver-specific UI logic |
| TagService | maintain tag value and quality state | store credentials or endpoint secrets |
| ProtocolAdapter / DataSourceNode | connect to external systems through controlled configuration | expose raw credentials to QML |
| ProjectDocument / `.hy` | store model structure and non-secret config references | store production passwords, tokens, access keys, or machine-specific absolute paths |

## 3. QML Rules

QML files must not:

- import or instantiate direct database clients,
- open raw sockets to industrial devices,
- contain production IP addresses, passwords, access keys, or tokens,
- hard-code Modbus register maps for production systems,
- call object storage APIs directly,
- perform protocol write operations directly,
- bypass RuntimeDataBridge or TagService for tag values.

QML files may:

- bind to Runtime-exposed properties,
- send modeled UI events to ActionExecutor,
- show adapter status, quality, diagnostics, and error messages,
- render safe mock data for examples when clearly marked as mock.

## 4. Project File Rules

Project files must not contain:

- production passwords,
- tokens,
- API keys,
- object storage access keys or secret keys,
- production connection strings,
- customer endpoints that should not be public,
- local absolute paths such as developer machine paths,
- unencrypted private certificates or keys.

Project files may contain:

- logical data source IDs,
- non-secret endpoint aliases,
- tag names,
- binding paths,
- action model IDs,
- quality and fallback behavior,
- references to externally managed secret names.

If a future implementation requires secret references, the project file should store only a reference key such as `secretRef`, never the secret value.

Future project file scanning should detect and block credentials, absolute paths, and connection strings before they reach Runtime loading. This complements the manual review checklist in §9.

## 5. Runtime Logging Rules

Runtime logs must not expose:

- passwords,
- tokens,
- database URLs with credentials,
- object storage secret keys,
- customer production endpoints when not needed for diagnostics,
- full payloads containing customer data,
- private certificates or keys.

Logs should expose:

- adapter ID,
- data source ID,
- connection state,
- safe endpoint alias,
- error category,
- quality state,
- retry / degraded state,
- non-sensitive reason codes.

Use redaction for sensitive fields:

```text
postgres://user:***@db-alias:5432/huayan
s3://bucket/path accessKey=*** secretKey=***
modbus://endpoint-alias unitId=1 status=timeout
```

Connection state and quality must appear in logs at appropriate severity levels — from info for normal transitions to error for degradation or disconnection.

## 6. Adapter Requirements

Every external adapter should define:

- adapter ID,
- data source ID,
- connection state,
- quality state,
- timeout behavior,
- retry strategy,
- degraded mode,
- error categories,
- safe diagnostic output,
- credential source boundary,
- whether writes are allowed,
- whether writes require confirmation, permission, or audit.

Minimum connection states:

```text
disabled / configuring / connecting / connected / degraded / disconnected / error
```

Minimum quality states:

```text
good / uncertain / bad / stale / simulated / unavailable
```

Connection state and quality must be accessible through Runtime diagnostics for operators — not only written to internal log streams. Quality degradation should trigger observable UI state changes such as stale indicators or diagnostic banners.

## 7. Protocol Write Boundary

Protocol write support is higher risk than read-only data collection.

Before adding a write path, the design must specify:

- action model source,
- target tag or device mapping,
- permission and confirmation boundary,
- audit record fields,
- failure mode,
- retry and idempotency behavior,
- operator-visible diagnostics,
- emergency stop or safe-state assumptions if applicable.

QML must not execute protocol writes directly. UI events must go through EventFlow / ActionExecutor and controlled adapter APIs.

## 8. Database and Object Storage Boundary

Database and object storage access must be treated as Runtime service integration, not UI logic.

Rules:

- PostgreSQL, TDengine, RustFS, and similar systems must be represented as external services unless a separate dependency review approves a bundled client.
- Credentials must come from environment, local protected config, OS key store, or deployment-specific secret management.
- `.hy` files must not contain raw credentials.
- QML must not own database queries or object storage operations.
- Logs must redact connection strings and keys.
- Examples must use mock credentials or placeholder aliases only.

Per-component security baselines are defined in [Data Components Security Baseline](data-components-security-baseline.md) (#349). This companion document covers PostgreSQL, TDengine, and RustFS with credential handling, dependency review, and release checklist details that supplement the general database boundary rules above.

## 9. PR Review Checklist

Reviewers should check every PR that touches QML, Runtime services, protocol adapters, database access, object storage access, project loading, or logging.

Checklist:

- [ ] No QML direct access to real devices, protocols, databases, object storage, or external HTTP APIs.
- [ ] External data enters through ProtocolAdapter / DataSourceNode / RuntimeDataBridge / TagService or an approved equivalent.
- [ ] Project files do not contain secrets, tokens, production connection strings, or local absolute paths.
- [ ] Logs redact credentials and sensitive endpoints.
- [ ] Adapter states and quality states are defined.
- [ ] Failure modes and degraded states are visible to Runtime diagnostics.
- [ ] Protocol writes, if any, go through modeled EventFlow / ActionExecutor and audit boundaries.
- [ ] Connection state, quality state, and degraded mode are defined for each external adapter.
- [ ] Data components (PostgreSQL, TDengine, RustFS) follow per-component security baselines (#349).
- [ ] Connection state and data quality are visible through Runtime diagnostics, not only in logs.
- [ ] New dependency or client library is covered by dependency review.
- [ ] Release package behavior is documented when a component is bundled.

If any item fails, the PR must be blocked, split, or escalated through Owner Gate depending on severity.

## 10. Release Gate Notes

Before release, reviewers must confirm:

- QML does not directly access external systems.
- Runtime adapters use documented service boundaries.
- example `.hy` files are free of real credentials and local absolute paths.
- logs and diagnostics do not leak secrets.
- database and object storage components are listed in dependency and SBOM records if used.
- protocol write paths are audited or explicitly excluded from the release.

Release conclusion must be:

```text
GO / NO-GO / GO WITH RISKS
```

Final release readiness remains an Owner Review Gate decision.

## 11. Current Status

This document establishes the boundary. It does not implement enforcement code.

Future tasks may add:

- static checks for QML imports and forbidden strings,
- project file secret scanning,
- adapter status schema checks,
- Runtime log redaction tests,
- release package boundary checks.
