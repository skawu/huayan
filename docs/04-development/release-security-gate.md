# Release Security Gate

> Status: draft
> Target version: V0.1.0.0
> Related issue: #350
> Scope: SECURITY.md, DEPENDENCY_REVIEW.md, THIRD-PARTY-NOTICES.md, SBOM, Qt modules, dependencies, secrets, QML/Runtime/ProtocolAdapter boundary, data components, release package

Huayan / OpenHuayan Release Security Gate provides a checklist to ensure release packages, customer demonstration packages, and field trial packages comply with governance and dependency safety requirements.

## 1. Checklist Items

1. SECURITY.md exists and supports current branch / release scope.
2. DEPENDENCY_REVIEW.md exists; new dependencies are registered.
3. THIRD-PARTY-NOTICES.md and SBOM are updated and synchronized.
4. Qt module whitelist check: no GPL-only / Commercial-only module enters core or release package.
5. Third-party dependency check: license, version, source, integration method, and whether included in release.
6. Secret check: no production passwords, tokens, API keys, object storage keys, or workflow credentials in project files, examples, docs, or logs.
7. QML / Runtime / ProtocolAdapter boundary check: QML does not directly connect to external systems.
8. Data component check: PostgreSQL, TDengine, RustFS comply with external service and license rules.
9. Release conclusion: GO / NO-GO / GO WITH RISKS.

## 2. Typical Usage

- V0.1 / V1.0 release readiness audit.
- Customer demonstration package generation.
- Open-source release validation.
- Field trial and on-site deployment pre-check.

## 3. Relationship to Other Documents

- SECURITY.md
- DEPENDENCY_REVIEW.md
- THIRD-PARTY-NOTICES.md
- SBOM_SPEC.md
- audit-system.md L6 release/audit standard

## 4. Output Format

```text
GO / NO-GO / GO WITH RISKS
```

Only Project Owner or proxy can approve GO for actual release.

## 5. Verification

- Manual review of documents listed in checklist.
- Git diff / text encoding check for release notes, examples, project files.
- Ensure no unreviewed dependencies or credentials.
- Ensure Qt modules comply with whitelist.
- Ensure external service boundaries are respected.
- Mark GO / NO-GO / GO WITH RISKS in release PR body or release notes.

## 6. Limitations

- This checklist does not implement enforcement code.
- This checklist does not modify CI workflows.
- This checklist does not perform real vulnerability scans or production credential validation.
- Release GO / NO-GO decision is final only when made by Project Owner or proxy.

## 7. Future Automation

- Pre-release SBOM validation.
- Automated dependency license verification.
- Static scan for secrets in `.hy` files, QML, logs, and examples.
- CI gating for release candidates.
