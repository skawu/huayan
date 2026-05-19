# Data Components Security Baseline

> Status: draft
> Target version: V0.1.0.0
> Related issue: #349
> Scope: PostgreSQL, TDengine, RustFS, credentials, Runtime service boundary, logs, release gate

Huayan / OpenHuayan has selected PostgreSQL as the relational database, TDengine as the time-series database, and RustFS as the object storage component at the architecture level. This document defines the minimum security baseline before any Runtime integration, client library, example project, or release package uses these components.

This document does not implement database access code and does not approve any client SDK or AGPL component for the Apache-2.0 core.

## 1. Core Principles

1. Data components are external services unless a separate dependency review approves a bundled client or connector.
2. QML must not connect directly to databases or object storage.
3. Runtime service layers or adapters must own all external data access.
4. Project files must not store credentials or production connection strings.
5. Logs must redact credentials, tokens, access keys, and sensitive endpoints.
6. Every client library must pass dependency and license review before code integration.
7. Release packages must include third-party notices and SBOM records for any bundled client or connector.

## 2. PostgreSQL Baseline

PostgreSQL is the selected relational database component.

Minimum requirements before integration:

- Treat PostgreSQL as an external service by default.
- Use a dedicated least-privilege database account per deployment or service role.
- Do not store raw PostgreSQL passwords or connection strings in `.hy` project files.
- Do not commit production connection strings to examples, tests, docs, scripts, or logs.
- Support TLS or a documented trusted network boundary for deployments that need transport protection.
- Keep schema migration and initialization under controlled deployment tooling, not QML.
- Redact connection strings in diagnostics.
- Register any PostgreSQL client library in dependency review, third-party notices, and SBOM records before release.

Safe example format:

```text
postgresql://app_user:***@postgres-primary:5432/huayan
```

Unsafe example format:

```text
postgresql://real_user:real_password@10.1.2.3:5432/customer_prod
```

## 3. TDengine Baseline

TDengine is the selected time-series database component.

TDengine integration has elevated license and packaging risk. Huayan must treat TDengine as an external service first.

Minimum requirements before integration:

- Do not copy TDengine source code into the Huayan repository.
- Do not link TDengine client libraries into Designer or Runtime without dependency review and Owner Gate when copyleft risk applies.
- Do not package TDengine server components inside Huayan release artifacts unless a release-specific Owner Gate approves the distribution path.
- Document whether the Runtime communicates with TDengine through an external process, network API, or reviewed client boundary.
- Store credentials outside `.hy` files and examples.
- Redact endpoints, user names, passwords, tokens, and database names when needed.
- Ensure TrendService or history-related logic can degrade safely if TDengine is unavailable.

TDengine integration must be blocked if the implementation would introduce AGPL code, unknown-license code, or unreviewed client binaries into the Apache-2.0 core.

Owner Gate is required if:

- TDengine client code is proposed for direct linking.
- TDengine server components are proposed for bundling.
- AGPL obligations may affect Huayan core distribution.
- a commercial or dual-license decision is needed.

## 4. RustFS Baseline

RustFS is the selected object storage component.

Minimum requirements before integration:

- Treat RustFS as an external object storage service by default.
- Keep endpoint, bucket, access key, and secret key out of `.hy` project files.
- Do not commit real access keys, secret keys, or customer bucket names.
- Use least-privilege access policies for buckets and prefixes.
- Keep object paths model-driven and deterministic where possible.
- Redact object storage credentials in logs.
- Record any RustFS SDK or S3-compatible client library in dependency review, third-party notices, and SBOM records before release.

Safe example format:

```text
rustfs endpoint=object-storage-alias bucket=huayan-demo accessKey=*** secretKey=***
```

Unsafe example format:

```text
RUSTFS_ACCESS_KEY=real-access-key
RUSTFS_SECRET_KEY=real-secret-key
```

## 5. Credential Handling

Credentials must not be stored in:

- `.hy` project files,
- QML files,
- example projects,
- checked-in JSON / YAML / INI config,
- test fixtures,
- screenshots,
- logs,
- PR bodies or comments,
- docs that will be published.

Allowed credential sources, depending on platform and deployment maturity:

- environment variables,
- local protected runtime config outside the repository,
- OS credential store,
- deployment-specific secret management,
- operator-provided runtime configuration,
- future `secretRef` model fields that reference external secret names only.

The project file may store a non-secret reference:

```json
{
  "dataSourceId": "trend-db-primary",
  "endpointRef": "tdengine-main",
  "credentialRef": "secret://huayan/tdengine/main"
}
```

It must not store:

```json
{
  "password": "real-password",
  "accessKey": "real-access-key",
  "secretKey": "real-secret-key"
}
```

## 6. Runtime Boundary

All data component access must go through Runtime service or adapter boundaries.

Allowed path:

```text
Runtime service / adapter
  -> database or object storage client
  -> normalized data / status / quality
  -> RuntimeDataBridge / TagService / TrendService
  -> QML display
```

Disallowed path:

```text
QML
  -> PostgreSQL / TDengine / RustFS / object storage API
```

The adapter or service must provide:

- connection state,
- error category,
- safe diagnostic message,
- timeout and retry behavior,
- degraded mode,
- credential source boundary,
- log redaction behavior,
- release dependency record.

## 7. Logging and Diagnostics

Logs may include:

- data source ID,
- service name,
- safe endpoint alias,
- connection state,
- error category,
- retry count,
- quality state,
- non-sensitive reason code.

Logs must not include:

- raw passwords,
- tokens,
- access keys,
- secret keys,
- full production connection strings,
- customer data payloads,
- private certificates or keys.

Redaction examples:

```text
postgresql://app_user:***@postgres-primary:5432/huayan
TDengine datasource=trend-main user=*** password=*** state=degraded
RustFS endpoint=object-storage-main accessKey=*** secretKey=***
```

## 8. Example and Test Data Rules

Examples and tests must use mock or placeholder values.

Allowed placeholders:

```text
postgres-demo.local
tdengine-demo.local
object-storage-demo.local
example-bucket
user_demo
password_demo
access_key_demo
secret_key_demo
```

Production-looking values should be avoided even if they are fake. If a value may be confused with a real credential or customer endpoint, replace it with a placeholder.

## 9. Dependency and SBOM Rules

Before code integration or release, reviewers must confirm:

- PostgreSQL client dependency is reviewed and registered if used.
- TDengine client dependency is reviewed and Owner Gate is completed if copyleft risk applies.
- RustFS SDK or S3-compatible client dependency is reviewed and registered if used.
- `THIRD-PARTY-NOTICES.md` includes any bundled client or connector.
- SBOM records distinguish external service from bundled dependency.
- release package does not include unreviewed client binaries.

External services should be recorded as external-service components, not as bundled Huayan runtime components unless actually shipped.

## 10. Release Checklist

Before release, customer demonstration package, or field trial package, reviewers must check:

- [ ] No real database or object storage credentials are in repository or release artifacts.
- [ ] `.hy` examples contain no raw connection strings or secrets.
- [ ] QML does not directly connect to PostgreSQL / TDengine / RustFS.
- [ ] Runtime services or adapters own all external data access.
- [ ] Logs redact credentials and sensitive endpoints.
- [ ] TDengine license and client boundary are reviewed before any integration.
- [ ] RustFS SDK / client boundary is reviewed before any integration.
- [ ] PostgreSQL client dependency is reviewed before any integration.
- [ ] Third-party notices and SBOM records are updated for bundled components.
- [ ] Release conclusion is documented as `GO`, `NO-GO`, or `GO WITH RISKS`.

## 11. Current Review Conclusion

Current status: architecture baseline only.

```text
PostgreSQL: external service baseline accepted; client dependency not yet approved.
TDengine: external service baseline accepted with license risk; client/server bundling requires Owner Gate if copyleft risk applies.
RustFS: external service baseline accepted; SDK/client dependency not yet approved.
```

This document does not approve any concrete client library or server component for release packaging.

## 12. Future Enforcement Tasks

Future tasks may add:

- project file secret scanning,
- example credential lint,
- Runtime log redaction tests,
- adapter connection-state schema checks,
- SBOM external-service records,
- packaging checks that block unreviewed client libraries.
