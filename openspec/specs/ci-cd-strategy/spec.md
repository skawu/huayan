# ci-cd-strategy Specification

## Purpose
TBD - created by archiving change v0-1-1-0-supplement. Update Purpose after archive.
## Requirements
### Requirement: Three-stage CI/CD pipeline
The system SHALL define a three-stage CI/CD pipeline: Build Stage, Test Stage, and Gate/Release Stage. Each stage SHALL have defined responsibilities, gate conditions, and branch-specific trigger rules.
Rationale: Design decision §2 establishes the build-test-release phased architecture with hard gates between stages.

#### Scenario: Build Stage execution
- **WHEN** a PR is opened or updated on a feature branch
- **THEN** the Build Stage SHALL execute: cmake configure, cmake build, and text encoding check (`python tools/ai-governance/check_text_encoding.py`)
- **THEN** the Build Stage SHALL use ccache for accelerated rebuilds, reusing the main branch cache

#### Scenario: Test Stage execution
- **WHEN** the Build Stage passes on a feature branch
- **THEN** the Test Stage SHALL execute: `ctest --output-on-failure`
- **THEN** unit tests and integration tests SHALL execute sequentially in the same stage (not separated)

#### Scenario: Gate/Release Stage on main branch
- **WHEN** a PR targets the main branch and all preceding stages pass
- **THEN** the Gate SHALL verify: all required status checks are green, and review approval is granted
- **THEN** on merge, the source branch SHALL be automatically deleted

#### Scenario: Gate/Release Stage on release branch
- **WHEN** a tag is pushed to a release branch
- **THEN** the full pipeline SHALL execute: Build → Test → Gate/Release
- **THEN** upon passing all gates, the release SHALL be published

### Requirement: Hard gate conditions
All CI/CD checks SHALL use hard gates: every required check MUST pass for PR merge. No warning-only bypass is allowed.
Rationale: Design decision §2 selects hard gates over soft gates, consistent with AGENTS.md "不得删除日志、测试、断言或错误处理来掩盖构建或测试失败".

#### Scenario: Hard gate enforcement
- **WHEN** any required check fails
- **THEN** the PR SHALL be blocked from merging
- **THEN** the failing check SHALL be reported in the PR status checks with failure details

#### Scenario: Required checks list
- **WHEN** evaluating PR merge readiness
- **THEN** the following checks SHALL be required: build passes, test passes, encoding check passes, LSP diagnostics clean, and review approval granted

### Requirement: Trigger strategy
The system SHALL use PR-triggered execution as the primary CI trigger, with main branch push as a supplementary trigger. This minimizes CI quota consumption while maintaining coverage on critical branches.
Rationale: Design decision §2 prioritizes PR trigger over push trigger for quota efficiency.

#### Scenario: PR-triggered execution
- **WHEN** a PR is opened, synchronized, or reopened on a feature branch
- **THEN** the Build Stage and Test Stage SHALL execute on the PR head commit

#### Scenario: Main branch push execution
- **WHEN** code is pushed directly to the main branch
- **THEN** the full Build + Test combined pipeline SHALL execute

### Requirement: Workflow naming convention
The system SHALL follow the naming convention `<scope>-<action>.yml` for all GitHub workflow files under `.github/workflows/`.
Rationale: Design decision §2 defines the naming convention for consistency across 9 existing workflow files.

#### Scenario: Workflow naming compliance
- **WHEN** a new workflow file is created
- **THEN** its name SHALL follow the pattern `<scope>-<action>.yml` (e.g., `build-check.yml`, `test-unit.yml`, `release-publish.yml`)

#### Scenario: Existing workflow alignment
- **WHEN** the CI/CD strategy is adopted
- **THEN** existing workflow files SHALL be reviewed and renamed where they deviate from the convention

### Requirement: Workflow ownership matrix
The system SHALL maintain a workflow ownership matrix documenting each workflow file's stage, trigger condition, and maintainer.
Rationale: Design decision §2 defines the matrix for accountability and maintenance handoff.

#### Scenario: Ownership documentation
- **WHEN** the CI/CD strategy documentation is delivered
- **THEN** it SHALL include a workflow ownership matrix covering at minimum: build, test, ci (combined), release, codeql, and lint workflows
- **THEN** each entry SHALL specify the workflow file name, pipeline stage, trigger condition, and responsible role

### Requirement: CI/CD strategy documentation
The system SHALL produce `docs/05-ai-project-os/ci-cd-strategy.md` documenting the full CI/CD pipeline strategy, including pipeline architecture diagram, stage definitions, gate conditions, trigger strategy, workflow ownership matrix, naming convention, branch strategy, and rollback procedure.

#### Scenario: Documentation coverage
- **WHEN** the CI/CD strategy documentation is delivered
- **THEN** it SHALL cover: pipeline architecture diagram for feature/main/release branches, each stage's responsibilities and gate conditions, trigger strategy and quota considerations, workflow ownership matrix with all 9 existing workflows, naming convention with examples, and rollback procedure for failed releases

