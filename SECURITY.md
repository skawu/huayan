# Security Policy

Huayan / OpenHuayan is a model-driven industrial application platform for industrial sites and engineering delivery. Security issues must be handled through a controlled disclosure process so that users, maintainers, and AI workers do not accidentally publish exploitable details before a fix is available.

## Scope

This policy applies to the Huayan / OpenHuayan open-source repository, release artifacts, examples, Runtime and Designer code, project files, build scripts, packaging scripts, documentation that affects security behavior, and third-party dependency governance.

Security-sensitive areas include:

- Runtime project loading and resource loading.
- Designer project editing and generated project files.
- QML / C++ boundaries.
- ProtocolAdapter, DataSourceNode, RuntimeDataBridge, TagService, and external data access paths.
- Database and object storage configuration boundaries.
- Build, packaging, release, and supply-chain metadata.
- Third-party dependencies, Qt modules, and license/security review records.

## Supported Versions

Huayan is under active early development. Unless a separate release note says otherwise, only the latest `main` branch and the latest published release candidate are considered actively supported for security triage.

Older development snapshots, experimental branches, local prototypes, and archived release candidates may be used for investigation, but they are not treated as supported security maintenance lines unless the Project Owner explicitly states otherwise.

## Reporting a Vulnerability

Do not report exploitable vulnerability details in a public GitHub Issue, public PR comment, chat transcript, or public discussion.

If GitHub private vulnerability reporting or GitHub Security Advisories is enabled for this repository, use that private channel first.

If no private reporting channel is currently enabled, a public GitHub Issue is only a non-sensitive notification path. The public Issue must contain no exploit payload, no secret, no production endpoint, no customer data, and no full reproduction details. Maintainers must then open an Owner Gate and provide a Project-Owner-approved private follow-up channel before requesting or receiving sensitive details.

A safe public notification may look like this:

```text
Security report: Runtime project loading issue

A potentially security-sensitive issue exists in Runtime project loading. Details should not be discussed publicly. Maintainers should open a private security review path.
```

When a private follow-up channel is confirmed, provide only the minimum information needed for maintainers to triage safely:

- A concise description of the affected area.
- Affected branch, release, commit, or package if known.
- Impact assessment.
- Safe reproduction notes, avoiding public exploit payloads where possible.
- Whether the issue affects Runtime, Designer, project files, dependency governance, release packages, or deployment configuration.

If the issue involves credentials, secrets, tokens, real customer data, production connection strings, or deployable exploit details, do not paste those values into GitHub public issues, public documentation, public logs, or chat.

## Severity Levels

Use the following initial severity levels during triage.

### Critical

A Critical issue can enable remote code execution, arbitrary file write, credential exposure, supply-chain compromise, release package compromise, or unsafe control of industrial runtime behavior without meaningful user interaction.

Critical issues block release until fixed, mitigated, or explicitly accepted by the Project Owner through an Owner Gate.

### High

A High issue can expose sensitive configuration, bypass a security boundary, load untrusted project resources unsafely, execute unintended actions, or allow a dependency with known severe vulnerabilities to enter a release path.

High issues normally block release unless a documented mitigation and Owner Gate decision exist.

### Medium

A Medium issue can cause limited information exposure, unsafe diagnostics, insufficient validation, weak dependency review, or a security-relevant hardening gap that does not directly create an immediate exploit path.

Medium issues require a tracked remediation issue and may be accepted temporarily for non-production preview builds when documented.

### Low

A Low issue is a documentation, hardening, validation, or defense-in-depth issue with no known direct exploit path.

Low issues should be tracked and resolved according to project priority.

## Triage and Response Process

Security reports should follow this process:

1. Receive the report without asking the reporter to post exploitable details publicly.
2. If details are sensitive, confirm or create a private follow-up channel before requesting details.
3. Classify the affected area and severity.
4. Check whether the issue affects the latest `main`, a release candidate, or an older unsupported branch.
5. Create or update a GitHub Issue with a non-sensitive summary and the proper labels.
6. Use Owner Gate if the issue affects release readiness, credentials, workflow permissions, public disclosure, project direction, or a high-risk Runtime / Designer boundary.
7. Prepare a fix or mitigation on a branch.
8. Validate the fix locally and with the required checklist.
9. Create a PR that references the tracking Issue without exposing exploit details.
10. After the fix is merged, update the Issue with a safe summary, affected versions, mitigation status, and any follow-up tasks.

## AI Worker Rules

AI workers must treat security reports as high-trust, high-risk work.

AI workers must not:

- Publish exploit payloads, secrets, tokens, customer data, or production connection strings.
- Convert private vulnerability details into public Issue bodies or PR comments.
- Claim a security issue is fixed without validation evidence.
- Bypass Owner Gate for release-blocking, credential, workflow-permission, or high-risk Runtime / Designer changes.
- Introduce GPL-only, Commercial-only, AGPL, or unreviewed dependencies into the Apache-2.0 core without dependency review.

AI workers must:

- Keep public comments limited to non-sensitive summaries.
- Record scope, severity, validation, known risk, and follow-up tasks.
- Use `blocked` instead of guessing when reproduction, severity, or mitigation cannot be verified.
- Follow the Huayan AI Project OS, Atomic Task Gate, local validation rules, and branch cleanup rules.

## Industrial Runtime and Engineering Delivery Boundaries

Huayan is intended for industrial engineering delivery. Current development and preview builds must not be represented as independently safety-certified, cybersecurity-certified, or production-ready for industrial control unless a release-specific audit says so.

Security-sensitive engineering boundaries include:

- QML must not directly connect to real devices, databases, object storage, or industrial protocols.
- External data access must go through controlled service or adapter boundaries such as ProtocolAdapter, DataSourceNode, RuntimeDataBridge, and TagService.
- Project files must not store production secrets, tokens, passwords, or machine-specific absolute paths.
- Logs must avoid exposing credentials, object storage keys, connection strings, or sensitive endpoint details.
- Release packages must not include unreviewed Qt modules, unregistered third-party dependencies, or unauthorized commercial assets.

## Dependency and Supply-Chain Security

Dependency security must be handled together with license governance.

Before adding or updating a dependency, maintainers and AI workers must check:

- Name, upstream source, version, and pinning method.
- License and compatibility with the Apache-2.0 core.
- Whether the dependency is runtime, build-time, test-only, optional, or external-service-only.
- Known vulnerability status if available.
- Whether it must be listed in third-party notices and SBOM records.
- Whether it introduces GPL-only, Commercial-only, AGPL, or other high-risk licensing obligations.

Qt modules require explicit review because different Qt modules have different license terms. A Qt module that is GPL-only or Commercial-only must not enter the open-source core unless the Project Owner explicitly approves a compliant alternative path.

## Release Security Gate

A release, customer demonstration package, or field trial package should not be marked security-ready until the release security checklist has been reviewed.

At minimum, release security review should confirm:

- `SECURITY.md` exists and is up to date.
- Dependency review records are current.
- Third-party notices and SBOM records are current.
- Qt module license risk has been checked.
- No real secrets, tokens, production connection strings, or customer data are present.
- QML / Runtime / ProtocolAdapter boundaries have not been bypassed.
- Known Critical and High security issues are fixed, mitigated, or explicitly accepted through Owner Gate.

Release conclusions should use:

```text
GO / NO-GO / GO WITH RISKS
```

Only the Project Owner or Project Owner proxy can make the final release readiness decision.

## Coordinated Disclosure Notes

Security fixes should disclose only what is necessary for users to understand impact and mitigation. Avoid publishing weaponized proof-of-concept material in release notes, issue comments, or public documentation.

When a security issue is fixed, publish a safe summary with:

- Affected area.
- Affected versions or commits if known.
- Severity.
- Mitigation or fixed version.
- Whether users need to update dependencies, rebuild, rotate credentials, or replace release artifacts.

## Contact and Process Maturity

This initial policy intentionally avoids hard-coding a private email address, security team address, or external platform until the Project Owner approves the official disclosure channel.

A future task may enable GitHub Security Advisories, a dedicated security contact, signed release artifacts, automated dependency scanning, and generated SBOM artifacts.
