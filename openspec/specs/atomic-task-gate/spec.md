# atomic-task-gate Specification

## Purpose
TBD - created by archiving change v0-1-1-0-supplement. Update Purpose after archive.
## Requirements
### Requirement: Five-stage Issue lifecycle
The system SHALL define and enforce a five-stage Issue lifecycle: `needs-triage`, `atomic-ready`, `in-progress`, `needs-review`, and `completed`. Each stage SHALL have defined entry criteria, exit criteria, and verification evidence requirements. Stage transitions SHALL be tracked via GitHub Labels.
Rationale: Design decision §3 establishes the five-stage state model with GitHub Labels as the fact source.

#### Scenario: needs-triage stage
- **WHEN** a new Issue is created
- **THEN** it SHALL enter the `needs-triage` stage with labels: status, scope, and area unassigned
- **THEN** the Issue SHALL remain in `needs-triage` until labels, milestone, and maintainer are assigned

#### Scenario: atomic-ready stage
- **WHEN** the Issue passes triage
- **THEN** it SHALL transition to `atomic-ready` stage
- **THEN** at entry, the Issue SHALL have: complete labels, clearly defined scope, verifiable acceptance criteria, and granularity matching the Atomic Task definition

#### Scenario: in-progress stage
- **WHEN** an AI Worker begins work on an `atomic-ready` Issue
- **THEN** the Worker SHALL create an independent branch from main
- **THEN** the Issue SHALL transition to `in-progress` stage
- **THEN** local validation SHALL be running on the worker's environment

#### Scenario: needs-review stage
- **WHEN** the Worker creates a PR for the completed work
- **THEN** the Issue SHALL transition to `needs-review` stage
- **THEN** the PR description SHALL include verification evidence
- **THEN** the Issue comment SHALL include the same verification evidence for audit trail

#### Scenario: completed stage
- **WHEN** the PR is merged into main and the source branch is deleted
- **THEN** the Issue SHALL transition to `completed` stage
- **THEN** the result SHALL be written back to the Issue (summary of changes, verification results, PR reference)

### Requirement: Atomic Task granularity standard
The system SHALL define and enforce Atomic Task granularity standards: each Atomic Task MUST be independently completable, independently verifiable, and scoped to a single concern. Tasks exceeding this granularity MUST be split via the issue-splitter skill.
Rationale: Design decision §3 defines Atomic Task standards for scope control and verifiability.

#### Scenario: Atomic Task independence
- **WHEN** evaluating an Issue for Atomic Task readiness
- **THEN** the Issue SHALL be completable without dependency on other in-flight tasks
- **THEN** the Issue SHALL be verifiable via build + test + encoding check + LSP diagnostics

#### Scenario: Issue splitting requirement
- **WHEN** an Issue fails the Atomic Task granularity check
- **THEN** it SHALL be split into multiple Atomic Tasks via the issue-splitter skill
- **THEN** each resulting sub-task SHALL independently pass the granularity check

### Requirement: Verification evidence checklist
The system SHALL require a verification evidence checklist for every Atomic Task completion. The checklist SHALL include: build passes (`cmake --build build`), tests pass (`ctest --output-on-failure`), LSP diagnostics clean (no errors), text encoding check passes, QRC registration check (if QML files are involved), and source branch deleted after merge.
Rationale: Design decision §3 defines the mandatory verification evidence checklist.

#### Scenario: Build verification
- **WHEN** an Atomic Task is submitted for review
- **THEN** the worker SHALL provide evidence that `cmake --build build` passes without errors
- **WHEN** the build fails
- **THEN** the worker SHALL fix compilation errors and MUST NOT skip or suppress them

#### Scenario: Test verification
- **WHEN** an Atomic Task is submitted for review
- **THEN** the worker SHALL provide evidence that `ctest --output-on-failure` passes
- **WHEN** a test fails
- **THEN** the worker SHALL fix the test failure and MUST NOT delete or disable the failing test

#### Scenario: LSP diagnostics verification
- **WHEN** an Atomic Task is submitted for review
- **THEN** the worker SHALL provide evidence that `lsp_diagnostics` returns zero errors for all changed files

#### Scenario: Text encoding verification
- **WHEN** an Atomic Task is submitted for review
- **THEN** the worker SHALL provide evidence that `python tools/ai-governance/check_text_encoding.py` passes

#### Scenario: QRC registration check
- **WHEN** an Atomic Task adds or modifies QML files
- **THEN** the worker SHALL verify that all new QML files are registered in `resources.qrc`
- **WHEN** no QML files are changed
- **THEN** the QRC check SHALL be skipped

#### Scenario: Source branch cleanup
- **WHEN** a PR is merged into main
- **THEN** the source branch SHALL be deleted immediately
- **WHEN** the source branch cannot be deleted automatically
- **THEN** a branch-cleanup Atomic Task SHALL be created

### Requirement: Micro-change exemption path
The system SHALL define a micro-change exemption path for trivial modifications (typo fixes, single-line comments, documentation-only changes). Exempted changes SHALL require a simplified verification: build pass and encoding check only.
Rationale: Risk mitigation §3 defines the exemption path to avoid excessive gate overhead for trivial changes.

#### Scenario: Micro-change qualification
- **WHEN** a change is classified as a micro-change
- **THEN** it SHALL meet all criteria: affects fewer than 5 lines, changes no runtime behavior, involves only comments, documentation, or typo fixes
- **THEN** the simplified verification SHALL require only: build pass and encoding check

#### Scenario: Micro-change rejection
- **WHEN** a change modifies runtime logic, test code, or build configuration
- **THEN** it SHALL NOT qualify for the micro-change exemption
- **THEN** the full verification checklist SHALL apply

### Requirement: Integration with issue-triage and issue-splitter
The system SHALL define the integration between Atomic Task Gate and the issue-triage and issue-splitter skills. Issue-triage SHALL be the entry gate for new Issues. Issue-splitter SHALL be invoked between needs-triage and atomic-ready stages.
Rationale: Design decision §3 defines issue-splitter as a gating sub-process.

#### Scenario: Issue-triage integration
- **WHEN** a new Issue enters the system
- **THEN** issue-triage SHALL check: labels, milestone, maintainer, scope clarity, and acceptance criteria
- **THEN** if checks pass, the Issue SHALL transition to atomic-ready

#### Scenario: Issue-splitter integration
- **WHEN** issue-triage determines the Issue is too large for a single Atomic Task
- **THEN** issue-splitter SHALL decompose it into multiple Atomic Tasks
- **THEN** each sub-task SHALL independently enter the needs-triage stage

### Requirement: Atomic Task Gate documentation
The system SHALL produce `docs/05-ai-project-os/atomic-task-gate.md` documenting the five-stage lifecycle, granularity standard, verification checklist, micro-change exemption, and integration with issue-triage/issue-splitter.

#### Scenario: Documentation coverage
- **WHEN** the Atomic Task Gate documentation is delivered
- **THEN** it SHALL cover: five-stage lifecycle diagram with entry/exit criteria for each stage, Atomic Task granularity definition and examples, verification evidence checklist with pass/fail criteria, micro-change exemption criteria and process, and integration flow with issue-triage and issue-splitter

