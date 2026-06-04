# Release Process

## ADDED Requirements

### Requirement: Version number follows four-part scheme

Huayan releases SHALL use a four-part version scheme `V<major>.<minor>.<patch>.<build>` (e.g., `V0.1.0.0`, `V1.0.0.0`).

The git tag SHALL use the lowercase form: `v<major>.<minor>.<patch>.<build>` (e.g., `v0.1.0.0`, `v1.0.0.0`).

The release type (major, minor, patch) SHALL be determined by the scope of changes defined in the release gate and roadmap documents.

#### Scenario: V0.1.0.0 release tag
- **WHEN** a V0.1.0.0 release is approved
- **THEN** the git tag SHALL be `v0.1.0.0` and the GitHub release title SHALL be `V0.1.0.0 - Runtime First Baseline`

#### Scenario: V1.0.0.0 release tag
- **WHEN** a V1.0.0.0 release is approved
- **THEN** the git tag SHALL be `v1.0.0.0` and the release type SHALL be Minor

### Requirement: Release process follows a structured gate pipeline

The release process SHALL follow these sequential phases:

1. **Scope gate definition** — Define release gate in `docs/02-roadmap/` with minimum closure criteria
2. **Release documentation** — Create readiness checklist, manual acceptance docs, and assets list
3. **Automated validation** — Run unified validation script (diff, encoding, build, CTest)
4. **Manual acceptance** — Execute manual UI verification steps per version-specific acceptance guide
5. **Release candidate review** — Summarize validation results and outstanding items for PO/Owner review
6. **Owner gate decision** — Project Owner renders final verdict (Approve / Hold / Rework)
7. **GitHub Release creation** — Create tag, release notes, and attach build artifacts
8. **Source branch cleanup** — Delete all merged PR source branches

Each phase MUST be documented with references to GitHub Issues and PRs for traceability.

#### Scenario: Full V0.1 release pipeline
- **WHEN** executing V0.1 release
- **THEN** all 8 phases SHALL complete sequentially, with each phase referencing the corresponding Issue/PR

#### Scenario: Owner gate blocks on failed validation
- **WHEN** automated validation or manual acceptance fails
- **THEN** the Owner SHALL mark the release as "Rework" and specify required fixes before proceeding

### Requirement: Release readiness checklist documents completed capabilities and acceptance criteria

Each release SHALL have a release readiness checklist that documents:

- Completed capabilities mapped to Issues/PRs with status
- Validation entry points with commands and expected results
- Explicit out-of-scope items
- Minimum acceptance criteria with verification evidence
- Revision history

The checklist SHALL be versioned per release (e.g., `v0.1-release-readiness-checklist.md`, `v1.0-release-readiness-checklist.md`).

#### Scenario: V0.1 readiness checklist
- **WHEN** preparing V0.1 release
- **THEN** the readiness checklist SHALL include: 13 acceptance criteria covering build, CTest (11/11 pass), smoke test, schema validation, manual acceptance, diff hygiene, encoding check, and scope gate self-check

#### Scenario: All 13 criteria satisfied
- **WHEN** all minimum acceptance criteria are verified
- **THEN** the checklist status SHALL transition to `release-candidate` and proceed to Owner Gate

### Requirement: Automated validation enforces build, test, encoding, and diff hygiene

Before any release, the following automated checks MUST pass:

- **Diff hygiene**: `git diff origin/main...HEAD --check` MUST be clean
- **Text encoding**: `python tools/ai-governance/check_text_encoding.py` MUST pass (no UTF-8 mojibake)
- **Build**: `cmake --build build --parallel` MUST complete 100%
- **CTest**: `ctest --test-dir build --output-on-failure` MUST pass all tests (0 failed)
- **Smoke test**: Runtime smoke test MUST run at least one test and pass
- **Schema validation**: ProjectFileReader schema test MUST run at least one test and pass
- **Runtime load**: Runtime MUST load the minimal example project without crash

The unified validation script (e.g., `tools/validation/validate_v0_1.py`) MAY be used as a single entry point for all checks.

#### Scenario: V0.1 validation passes
- **WHEN** running `python tools/validation/validate_v0_1.py --build-dir build`
- **THEN** all checks SHALL pass: diff check, text encoding, build, and CTest

#### Scenario: V1.0 validation passes
- **WHEN** running `python tools/validation/validate_v1_0_0.py --build-dir build`
- **THEN** all checks SHALL pass: 12/12 CTest, 8 example projects validated, DEB (>=10 MB) and TGZ packages exist, offscreen smoke passes

### Requirement: Manual acceptance verifies UI and functionality through documented steps

Each release SHALL have a version-specific manual acceptance guide that covers:

- Prerequisites (display server, Qt runtime, build artifacts)
- Designer startup verification
- Runtime startup with example project
- Tag metadata display verification
- Designer Offline/Online status verification
- Example project structure verification
- Full validation suite execution
- Manual acceptance checklist with pass/fail items

Manual acceptance MUST be executed by a human reviewer or via offscreen rendering with verified output.

#### Scenario: V0.1 manual acceptance
- **WHEN** executing V0.1 manual acceptance
- **THEN** the reviewer SHALL verify: Designer launches, Runtime loads 6 tag cards with correct values, tag metadata entry is visible, Designer Offline status is visible, and unified validation passes

#### Scenario: V1.0 manual acceptance
- **WHEN** executing V1.0 manual acceptance
- **THEN** the reviewer SHALL verify: Designer export produces valid output, Runtime loads baseline project (3 pages, 12 tags, 16 bindings), F12 diagnostics panel toggles correctly, industry template loads, and ProjectValidator tests pass

### Requirement: Release gate defines quality checkpoints per version

Each major/minor release SHALL define explicit release gates in `docs/02-roadmap/` covering:

- Function baseline alignment with product definition
- Build and packaging verification
- Sample project verification (minimum count, component/binding/action thresholds)
- Visual startup check (MainWindowHandle verification)
- Delivery package verification (ZIP/DEB/TGZ content completeness)
- Screenshot and visual evidence policy compliance
- Deployment dependency verification (Qt DLL completeness)
- Explicit blocking items that prevent release

#### Scenario: V1.0 release gates
- **WHEN** validating V1.0 release readiness
- **THEN** all 9 release gate categories SHALL pass: function alignment, build/packaging, samples (6+ scenarios), visual startup, delivery assets, screenshot policy, Qt DLL deployment, encoding check, and clean git status

#### Scenario: Blocking item prevents release
- **WHEN** a blocking item is detected (e.g., sample count insufficient, missing DLL, failed build)
- **THEN** the release SHALL be blocked until the issue is resolved and re-verified

### Requirement: Release assets are documented and verified before distribution

Each release SHALL maintain a version-specific asset checklist covering:

- Executable binaries (Designer, Runtime)
- Distribution packages (ZIP, DEB, TGZ)
- Quick-start documentation (README, package-specific guides)
- Example projects (baseline, scenarios, industry templates)
- Sample project documentation
- Validation scripts
- Manual acceptance guides
- Screenshots (approved per visual evidence policy)

All assets MUST be verified before the Owner Gate decision.

#### Scenario: V1.0 asset verification
- **WHEN** verifying V1.0 release assets
- **THEN** the following MUST exist: baseline project (3+ pages, 6+ tags, 15+ bindings), 6 scenario projects (each 5+ items, 3+ bindings, 1+ action), mining template (16+ tags, 3 pages, 24+ items), sample project docs, quick-start guide, unified validation script, manual acceptance guide, and DEB/TGZ packages

#### Scenario: Asset verification fails
- **WHEN** a required asset is missing (e.g., sample project count below threshold)
- **THEN** the release SHALL not proceed until the missing asset is added and re-verified

### Requirement: Screenshots and visual evidence follow a governance policy

Screenshots MUST follow the visual evidence governance policy:

- Screenshots are NOT generated by default in automated tests
- Screenshots MUST only be generated with an explicit `-CaptureScreenshot` parameter
- Allowed use cases: release visual asset verification, product demo docs, user manual illustrations
- Screenshots MUST contain only product window content (no desktop, IDE, personal info)
- All screenshots MUST pass human review before committing to the repository
- Screenshots SHALL be stored in `docs/07-release/screenshots/<version>/`
- Temporary debug screenshots MUST NOT be committed
- Unqualified screenshots SHALL be rejected during code review

#### Scenario: Screenshot captured for release
- **WHEN** a screenshot is captured for a release visual asset task
- **THEN** it SHALL pass human review, contain only product content, and be stored in the version-specific screenshots directory

#### Scenario: Automated test generates screenshot
- **WHEN** an automated smoke test runs
- **THEN** it SHALL NOT generate a screenshot unless the `-CaptureScreenshot` parameter is explicitly passed

### Requirement: Owner Gate is the final decision point for each release

The Owner Gate release decision document SHALL be the authoritative record of the final release verdict. It SHALL contain:

- Release metadata (version, type, git tag, target branch)
- Scope gate completion status for each phase
- Validation results summary (automated and manual)
- Release asset verification status
- Known limitations
- Owner decision (Approve / Hold / Rework) with comments
- References to all related Issues, PRs, and validation evidence

The Owner decision SHALL be rendered before creating a GitHub Release.

#### Scenario: Owner approves V0.1 release
- **WHEN** the Project Owner renders "Approve"
- **THEN** a GitHub Release SHALL be created with tag `v0.1.0.0`, title `V0.1.0.0 - Runtime First Baseline`, and release notes referencing the readiness checklist

#### Scenario: Owner places release on hold
- **WHEN** the Owner chooses "Hold"
- **THEN** the release SHALL wait for specified conditions before proceeding to a re-review

### Requirement: Release evidence is collected and archived

Each release SHALL produce the following evidence artifacts:

- Release readiness checklist (merged-main in `docs/07-release/`)
- Manual acceptance results (merged-main in `docs/07-release/`)
- Owner Gate release decision (merged-main in `docs/07-release/`)
- Validation output logs (diff check, encoding, build, CTest results)
- Screenshots (in `docs/07-release/screenshots/<version>/`)
- Distribution packages (ZIP/DEB/TGZ attached to GitHub Release)

Historical release materials SHALL be archived in `docs/archive/release/` after the release is complete. The archive is read-only and is not a current fact source.

#### Scenario: V0.1 evidence collection
- **WHEN** V0.1 release is complete
- **THEN** evidence SHALL include: #490 (checklist), #491 (manual acceptance), #504 (validation), #529 (manual execution), #530 (Owner decision), and screenshots

#### Scenario: Evidence referenced in Owner decision
- **WHEN** the Owner Gate decision document is finalized
- **THEN** it SHALL reference all evidence artifacts with Issue/PR numbers and validation results
