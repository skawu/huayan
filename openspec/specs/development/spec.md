---
id: development
name: Development Process
description: >
  Defines the Huayan development process. Covers git branch strategy, PR
  workflow, merge gate rules, coding standards, CMake and build system
  conventions, CTest and test requirements, CI pipeline and triggers, and
  local validation flow.
change:
  - docs/04-development/branch-and-pr-workflow.md
  - docs/04-development/pr-merge-gate.md
  - docs/04-development/naming-conventions.md
  - docs/04-development/cmake-build-and-install.md
  - docs/04-development/build-and-resource-layout.md
  - docs/04-development/local-build-test-baseline.md
  - docs/04-development/ci-workflow-guide.md
  - docs/04-development/ci-cost-and-trigger-strategy.md
  - docs/04-development/validation-evidence-policy.md
  - docs/04-development/model-execution-rules.md
  - AGENTS.md
---

# Huayan Development Process Specification

## 1. Git Branch Strategy

### 1.1 Purpose
Define branch creation, naming, lifecycle, and the relationship between branches and GitHub Issues.

### 1.2 Branch Hierarchy

| Branch | Purpose | Rules |
|--------|---------|-------|
| `main` | Stable mainline, always releasable | Only accepts changes through full validation chain. No direct commits. |
| `feature/*` | New feature development | Example: `feature/runtime-data-bridge` |
| `fix/*` | Bug fixes | Example: `fix/designer-crash-on-open` |
| `docs/*` | Documentation changes | Example: `docs/license-correction` |
| `test/*` | Test additions or enhancements | Example: `test/windows-deploy-layout` |
| `build/*` | Build system changes | Example: `build/cmake-qt6-upgrade` |

### 1.3 Branch Rules

| # | Rule | Source |
|---|------|--------|
| 1 | Day-to-day development must use branches, never develop directly on `main` | branch-and-pr-workflow.md |
| 2 | Every branch must be associated with a GitHub Issue (recommend including Issue number in name) | branch-and-pr-workflow.md |
| 3 | Branch granularity must be small enough for independent validation and merging | branch-and-pr-workflow.md |
| 4 | Parallel tasks each get their own independent branch | branch-and-pr-workflow.md |
| 5 | Task handoff must specify: execution model, branch name, associated Issue, target version (4-part format), push-to-main permission, minimum validation requirements | model-execution-rules.md |

### 1.4 Branch Lifecycle

```
Create (from main) -> Develop -> Local Validation -> Push -> PR -> Verify -> Merge -> Cleanup
```

After merge, both remote and local branches must be deleted. See `branch-and-pr-workflow.md` section 7 for the full lifecycle.

### 1.5 Push-to-main Exceptions

Direct push to `main` is allowed only for:
- Emergency fixes (build block, release block)
- Explicitly authorized small-scope doc corrections
- Project maintainer explicit request

Must document reason in the final report. See `branch-and-pr-workflow.md` section 5.

---

## 2. PR Workflow

### 2.1 Purpose
Define how Pull Requests are created, described, and validated before merge.

### 2.2 PR Description Requirements

| Requirement | Format | Source |
|-------------|--------|--------|
| Associated Issue | `Refs #xx` (in development) or `Closes #xx` (closes Issue) | branch-and-pr-workflow.md |
| Change scope | Which files, what content | batch-pipeline-self-review-protocol.md |
| Out-of-scope | What is NOT done this round | batch-pipeline-self-review-protocol.md |
| Validation results | Build/test commands and results | branch-and-pr-workflow.md |
| PR Owner | PM/Design/Implementation/Review Owner fields | pr-merge-gate.md |

### 2.3 Forbidden PR Practices

| # | Prohibited | Source |
|---|------------|--------|
| 1 | Large changes without an associated Issue | branch-and-pr-workflow.md |
| 2 | Mixing unrelated changes in one PR | branch-and-pr-workflow.md |
| 3 | Submitting unverified code | branch-and-pr-workflow.md |
| 4 | Including temp scripts, logs, build/dist, font files, unrelated screenshots | pr-merge-gate.md |
| 5 | Direct push to `main` | pr-merge-gate.md |

### 2.4 PR Verification Checklist

Before merge, the PR description or comment must include these validation results:

| # | Check | Source |
|---|-------|--------|
| 1 | Build result (build passed/failed) | branch-and-pr-workflow.md |
| 2 | Designer smoke result | branch-and-pr-workflow.md |
| 3 | Runtime smoke result | branch-and-pr-workflow.md |
| 4 | Sample projects validation result | branch-and-pr-workflow.md |
| 5 | Product pipeline result | branch-and-pr-workflow.md |
| 6 | Git status clean | branch-and-pr-workflow.md |

---

## 3. PR Merge Gate

### 3.1 Purpose
Define the hard gates and type-specific requirements that each PR must pass before merging into `main`.

### 3.2 PR Type Classification

| PR Type | Example | Minimum Pre-merge Requirement | Source |
|---------|---------|-------------------------------|--------|
| docs-only | PRD, roadmap, governance docs | docs-check success, correct content boundary | pr-merge-gate.md |
| design | Design system, high-fidelity specs, model visualization | docs-check success, conforms to Industrial Design System | pr-merge-gate.md |
| qml-only | Designer/Runtime QML UI | CI success, GUI host verification required | pr-merge-gate.md |
| shared-core | C++ core, RuntimeDataBridge, BindingEngine | Dual-platform CI success, unit/minimal validation | pr-merge-gate.md |
| runtime/release | Runtime, package, install, resources | CI success + GUI host verification | pr-merge-gate.md |

### 3.3 Hard Gates (All Merges)

All conditions must be satisfied before any merge:

| # | Gate | Source |
|---|------|--------|
| 1 | Based on latest `main` (compare main behind 0) | pr-merge-gate.md |
| 2 | Changed files match task scope | pr-merge-gate.md |
| 3 | CI completed with success conclusion | pr-merge-gate.md |
| 4 | No queued/in-progress/skipped CI claimed as success | pr-merge-gate.md |
| 5 | No temp scripts, logs, build/dist, font files, unrelated screenshots | pr-merge-gate.md |
| 6 | Not a direct push to main | pr-merge-gate.md |
| 7 | Does not overwrite newly merged mainline docs | pr-merge-gate.md |
| 8 | Does not introduce technology route conflicting with Qt 6.8.3 / QML mainline | pr-merge-gate.md |
| 9 | Does not package V1.0.0.0 as a full industrial SCADA | pr-merge-gate.md |

### 3.4 Model-driven Gates (V1.0.0.0+)

| Direction | Must Use | Must Not Degrade To | Source |
|-----------|----------|---------------------|--------|
| Binding UI | DataFlow definer | Widget property configuration table | pr-merge-gate.md |
| Action UI | EventFlow definer | Button behavior configuration | pr-merge-gate.md |
| Modbus / MQTT | ProtocolAdapter data source node | UI direct protocol connection | pr-merge-gate.md |
| Alarm | AlarmState rule-driven state machine | Static alarm list | pr-merge-gate.md |
| Trend | TrendService data flow observation node | Fake curve inside component | pr-merge-gate.md |
| Runtime | RuntimeGraph | Single page load result | pr-merge-gate.md |
| UI | Industrial Design System | Random QML style or screenshot collage | pr-merge-gate.md |

### 3.5 GUI Host Verification Gate

Required for these PR types even when CI passes:

- Designer splash screen, Inspector, component library, Binding UI, Action UI.
- Runtime startup without arguments, `--project` startup.
- install/package, resources, QML import, Qt DLL, platform plugin.
- Industrial sample visualization loading.
- Any PR affecting the user first-hour experience.

Verification format:

```
Host OS: <OS>
Qt version: <version>
Build/package path: <path>
Designer startup: PASS/FAIL/SKIP
Runtime startup: PASS/FAIL/SKIP
Runtime --project: PASS/FAIL/SKIP
Screenshot/recording evidence: yes/no
Known limitations: <notes>
```

SKIP is not PASS; must explain why. See `pr-merge-gate.md` section 4.

### 3.6 Open PR and Issue Dedup Rules

| Scenario | Action | Source |
|----------|--------|--------|
| Open PR superseded by new mainline | Close | pr-merge-gate.md |
| Open PR based on old main, mergeable=false | Rebase then re-review | pr-merge-gate.md |
| PR terminology not model-driven | Require rewrite | pr-merge-gate.md |
| PR too large to review | Split into docs/design/skeleton/feature batches | pr-merge-gate.md |
| PR unrelated to current Epic | Close or move to backlog | pr-merge-gate.md |
| Duplicate Issue | Keep one main entry, close others as duplicate | pr-merge-gate.md |

---

## 4. Coding Standards

### 4.1 Purpose
Define naming conventions and coding standards for QML and C++ source code.

### 4.2 QML Naming

| Rule | Convention | Example | Source |
|------|------------|---------|--------|
| File naming | PascalCase.qml | `DesignerShell.qml` | naming-conventions.md |
| Exported type names | Match file name exactly | `DesignerShell` | naming-conventions.md |
| Application shell | `*Shell` or `*Window` | `RuntimeShell.qml` | naming-conventions.md |
| Workspace | `*Workspace` | `BindingWorkspace.qml` | naming-conventions.md |
| Page template | `*Template` | `IndustrialProcessTemplate.qml` | naming-conventions.md |
| Industrial component | `Industrial*` | `IndustrialConveyorSegment.qml` | naming-conventions.md |
| Preset component | `*Preset` | `ValveControlPreset.qml` | naming-conventions.md |
| Active naming system | `Hy*` prefix | `HyAlarmTable`, `HyMetricCard` | repository-structure-v1-map.md |

Anti-patterns: `designer_shell.qml`, `runtime_shell.qml` (snake_case QML type files).

### 4.3 C++ Naming

| Rule | Convention | Example | Source |
|------|------------|---------|--------|
| Class names | PascalCase | `ProjectDocument` | naming-conventions.md |
| Functions | lowerCamelCase | `getTagValue()` | naming-conventions.md |
| Local variables | lowerCamelCase | `tagValue` | naming-conventions.md |
| Parameters | lowerCamelCase | `projectId` | naming-conventions.md |
| Private members | m_memberName | `m_tagService` | naming-conventions.md |
| Constants | Preferred `kName` | `kDefaultTimeout` | naming-conventions.md |

### 4.4 General Coding Rules

| # | Rule | Source |
|---|------|--------|
| 1 | Standard C++ backend / domain runtime is a first-class mainline, not QML glue code | AGENTS.md, standard-cpp-backend-architecture.md |
| 2 | QML must not directly access protocols or data sources | AGENTS.md, standard-cpp-backend-architecture.md |
| 3 | New backend logic should be testable, reusable, UI-decoupled C++ modules | huayan-implementation-profile.md |
| 4 | Do not delete logs, tests, assertions, or error handling to mask failures | AGENTS.md, huayan-implementation-profile.md |
| 5 | No GPL-only or Commercial-only risk dependencies | AGENTS.md, huayan-implementation-profile.md |

---

## 5. CMake and Build System Conventions

### 5.1 Purpose
Define the unified build system layout, target structure, and install conventions.

### 5.2 Build Directory Rule

| Rule | Detail | Source |
|------|--------|--------|
| Single build directory | Only `build/` at repository root | ci-workflow-guide.md, cmake-build-and-install.md |
| No alternate directories | Do NOT create `build-windows`, `build-linux`, `build-release`, `build-debug`, `build-vs` | ci-workflow-guide.md |
| Clean rebuild | Delete `build/` and reconfigure | cmake-build-and-install.md |

### 5.3 Build Commands

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release
```

Source: `cmake-build-and-install.md`, `ci-workflow-guide.md`, `local-build-test-baseline.md`.

### 5.4 Build Targets

| Target | Type | Source Directory | Role |
|--------|------|-----------------|------|
| `HuayanShared` | Static library | `shared/core/` | Core library linked by Runtime and Designer |
| `SCADARuntime` | Executable | `runtime/` | Runtime single-process entry point |
| `SCADADesigner` | Executable | `designer/` | Designer IDE entry point |
| `test_*` | Executable | `tests/unit/`, `tests/smoke/` | CTest test programs |

Source: `build-and-resource-layout.md`, `AGENTS.md`.

### 5.5 Install Layout

| Component | Install Path | Source |
|-----------|-------------|--------|
| Default prefix | `build/install` | cmake-build-and-install.md |
| Designer executable | `build/install/bin/SCADADesigner` | cmake-build-and-install.md |
| Runtime executable | `build/install/bin/SCADARuntime` | cmake-build-and-install.md |
| Qt runtime libraries | Deployed by Qt CMake deployment API | cmake-build-and-install.md |
| Qt plugins | Including `platforms/qwindows.dll` on Windows | cmake-build-and-install.md |
| Sample projects | `examples/projects/v1` | cmake-build-and-install.md |
| README | `README_CN.md` | cmake-build-and-install.md |

### 5.6 Include Policy

Application code includes shared headers through `HuayanShared` exported include directories. Do not use relative includes such as `../../shared/...` or `../shared/...`. Source: `build-and-resource-layout.md`.

### 5.7 Resource Strategy

- Active Designer and Runtime use one shared `resources.qrc` file.
- Active entry points: `qrc:/src/DesignerShell.qml`, `qrc:/runtime/RuntimeShell.qml`.
- When adding new QML files, verify they are registered in `resources.qrc`. Source: `AGENTS.md`, `build-and-resource-layout.md`.

---

## 6. CTest and Test Requirements

### 6.1 Purpose
Define the minimum test framework, current test baseline, and process for adding new tests.

### 6.2 Test Framework

| Item | Rule | Source |
|------|------|--------|
| Framework | CTest with CMake registration | local-build-test-baseline.md |
| Build control | `HUAYAN_BUILD_TESTS` CMake option, ON by default | ci-workflow-guide.md |
| Headless mode | Uses `QT_QPA_PLATFORM=offscreen` for Ubuntu headless CI | local-build-test-baseline.md |
| Test registration macro | `huayan_add_unit_test(test_<name> test_<name>.cpp)` | local-build-test-baseline.md |

### 6.3 Current Test Baseline

7 CTest programs, 64 test cases, 100% pass rate.

| Test Name | Cases | Coverage | Source |
|-----------|-------|----------|--------|
| test_bindingengine | 17 | Binding register/update/cancel/signal/fallback/5 property types | local-build-test-baseline.md |
| test_statictagservice | 13 | Tag CRUD/type validation/duplicate detection/data quality | local-build-test-baseline.md |
| test_runtimedatabridge | 11 | Tag read/write/snapshot/signal/quality cache sync | local-build-test-baseline.md |
| test_datasourcenode | 11 | DataSourceNode serialization/error handling | local-build-test-baseline.md |
| test_tagquality | 11 | Enum mapping/serialization/signal/state transition | local-build-test-baseline.md |
| test_actionexecutor | 6 | Write tag/set property/switch page/failure paths | local-build-test-baseline.md |
| test_projectfilereader | 6 | Document read/write/format compatibility/error handling | local-build-test-baseline.md |

### 6.4 Adding New Tests

```
1. Create test_<name>.cpp in tests/unit/
2. Add to tests/unit/CMakeLists.txt:
   huayan_add_unit_test(test_<name> test_<name>.cpp)
3. The macro handles: linking, include paths, CTest registration, QT_QPA_PLATFORM=offscreen
```

Source: `local-build-test-baseline.md`, `tests/README.md`.

### 6.5 Test Commands

```bash
# Run all tests
ctest --test-dir build --output-on-failure

# Run single test
QT_QPA_PLATFORM=offscreen ./build/bin/test_<name>
```

Source: `local-build-test-baseline.md`.

---

## 7. CI Pipeline and Triggers

### 7.1 Purpose
Define the CI/CD pipeline structure, path-based classification strategy, trigger discipline, and build caching strategy.

### 7.2 Path Classification

| Category | Trigger Condition | Verification Content | Estimated Time | Source |
|----------|------------------|---------------------|----------------|--------|
| `docs-assets-only` | Only `docs/` or `assets/ui/` changes | Markdown check + SVG/XML basic validation | ~30s | ci-workflow-guide.md |
| `qml-only` | Only `.qml` or `qml/` changes | Ubuntu lightweight build + install (Qt Charts only) | ~5min | ci-workflow-guide.md |
| `shared-core` | `shared/core/` changes | Ubuntu + Windows dual build + CTest + install | ~15min | ci-workflow-guide.md |
| `runtime` | `runtime/` changes | Ubuntu + Windows dual build + CTest + install | ~15min | ci-workflow-guide.md |
| `release-deploy` | `release/` or `deploy/` changes | Full pipeline (dual build/CTest/install) | ~20min | ci-workflow-guide.md |
| `default` | Other changes | Ubuntu + Windows standard build + CTest + install | ~15min | ci-workflow-guide.md |

### 7.3 Path Priority

```
release-deploy > runtime > shared-core > qml-only > docs-assets-only
```

A change to higher-priority paths upgrades the entire PR category. Source: `ci-workflow-guide.md`.

### 7.4 CI Cost Strategy

| Change Type | Gate Requirement | Full Build | Source |
|-------------|-----------------|------------|--------|
| Docs (.md) | Text encoding + diff check | No | ci-cost-and-trigger-strategy.md |
| Governance (.yml/.py) | Dry-run + syntax check | No | ci-cost-and-trigger-strategy.md |
| C++ code | Text encoding + local build | Yes when Actions available | ci-cost-and-trigger-strategy.md |
| QML code | Text encoding | Yes when Actions available | ci-cost-and-trigger-strategy.md |
| third_party/CMake | Text encoding + local build | Required (full validation) | ci-cost-and-trigger-strategy.md |

### 7.5 CI Failure Classification

| Classification | Basis | Action | Source |
|----------------|-------|--------|--------|
| Code failure | Locally reproducible | Rework, do not merge | ci-cost-and-trigger-strategy.md |
| Environment failure | Builds locally | Retry CI or manual review | ci-cost-and-trigger-strategy.md |
| Quota failure | GitHub returns quota exhausted | Stop rerun, local validate + manual review | ci-cost-and-trigger-strategy.md |
| Script failure | Script logic error | Fix and retry | ci-cost-and-trigger-strategy.md |
| Path classification failure | Gate misclassifies change type | Adjust trigger path classification | ci-cost-and-trigger-strategy.md |

### 7.6 Actions Unavailable Manual Review Gates

| Change Type | Requirement | Source |
|-------------|-------------|--------|
| Docs/governance | Local validation + manual review only | ci-cost-and-trigger-strategy.md |
| C++/QML code | Must complete build + CTest locally, write back results in PR | ci-cost-and-trigger-strategy.md |
| third_party/CMake | Must complete build + CTest + install verification locally | ci-cost-and-trigger-strategy.md |
| Post-merge recovery | Manual trigger workflow_dispatch when quota restored | ci-cost-and-trigger-strategy.md |

---

## 8. Local Validation Flow

### 8.1 Purpose
Define the minimum local verification required before creating or updating a PR, especially when CI is unavailable.

### 8.2 Prerequisites

| Dependency | Version/Detail | Source |
|------------|----------------|--------|
| CMake | 3.22+ (Linux), 3.25+ (Windows) | local-build-test-baseline.md, model-execution-rules.md |
| Qt | 6.8.3 (Linux), 6.8+ (Windows) | local-build-test-baseline.md |
| Compiler | gcc / Clang / MSVC | local-build-test-baseline.md |
| Ninja | 1.11+ | model-execution-rules.md |
| libmodbus | v3.1.12 (git submodule) | local-build-test-baseline.md |

### 8.3 Validation Priority Order

When Actions are unavailable, validate in this order. All code changes must satisfy P0+P1.

| Priority | Check | Command | Source |
|----------|-------|---------|--------|
| P0 | Build passes, zero errors and warnings | `cmake --build build --parallel` | local-build-test-baseline.md |
| P1 | CTest all pass, 100% | `ctest --test-dir build --output-on-failure` | local-build-test-baseline.md |
| P2 | Scope review: PR diff within Issue scope | Manual | local-build-test-baseline.md |
| P3 | Non-scope review: no out-of-scope changes | Manual | local-build-test-baseline.md |
| P4 | Text encoding check | `python tools/ai-governance/check_text_encoding.py` | local-build-test-baseline.md |
| P5 | Naming convention check | Manual diff review | local-build-test-baseline.md |

### 8.4 Full Validation Chain (V1.0.0.0+)

For release-critical or P0 tasks, execute the full validation chain:

```
1. build.cmd dev --recipe dev (or equivalent unified build entry)
2. Designer smoke (Invoke-DesignerSmoke.ps1)
3. Runtime smoke (Invoke-RuntimeSmoke.ps1 --project <project>)
4. Sample projects validation (Invoke-V1SampleProjects.ps1)
5. Product pipeline (build.cmd release --recipe release)
6. Resource and encoding check (python tools/ai-governance/check_text_encoding.py)
7. Git status clean
```

Source: `model-execution-rules.md`, `branch-and-pr-workflow.md`.

### 8.5 Validation Evidence Policy

| Rule | Detail | Source |
|------|--------|--------|
| Active evidence | Keep in `docs/validation/active/` while useful for current product work | validation-evidence-policy.md |
| Archive evidence | Move to `docs/validation/archive/` when no longer in active comparison loop | validation-evidence-policy.md |
| Screenshot rules | Auto-gen off by default; only via explicit `-CaptureScreenshot`; no desktop/IDE/personal info | model-execution-rules.md |
| Per-round governance | Each round should identify what to archive; if no move, note "archive review completed, no move this round" | validation-evidence-policy.md |

---

## 9. References

| Document | Purpose |
|----------|---------|
| `docs/04-development/branch-and-pr-workflow.md` | Branch strategy, PR workflow, lifecycle |
| `docs/04-development/pr-merge-gate.md` | Merge gate rules, PR types, hard gates |
| `docs/04-development/naming-conventions.md` | QML and C++ naming conventions |
| `docs/04-development/cmake-build-and-install.md` | CMake build and install conventions |
| `docs/04-development/build-and-resource-layout.md` | Build targets, resource layout, include policy |
| `docs/04-development/local-build-test-baseline.md` | Local build and CTest minimum baseline |
| `docs/04-development/ci-workflow-guide.md` | CI pipeline path classification and triggers |
| `docs/04-development/ci-cost-and-trigger-strategy.md` | CI cost strategy and trigger discipline |
| `docs/04-development/validation-evidence-policy.md` | Validation evidence active/archive policy |
| `docs/04-development/model-execution-rules.md` | Model execution process rules and build chain |
| `docs/04-development/repository-structure-v1-map.md` | Repository directory structure and `Hy*` naming |
| `AGENTS.md` | Build/test commands, Qt/QML rules, completion definition |
