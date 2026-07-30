---
id: testing-qa
name: Testing & QA Specification
description: >
  Specifies the testing framework, test levels, validation standards, and
  quality assurance processes for Huayan. Covers CTest infrastructure, unit
  / smoke / integration test conventions, CI integration, local validation
  priority, validation scripts, and evidence collection.
change:
  - docs/zh-CN/10-测试验收/验证与确认策略.md
  - docs/zh-CN/07-开发指南/统一构建使用指南.md
  - docs/zh-CN/05-软件设计/构建系统设计.md
  - docs/zh-CN/10-测试验收/验证与确认策略.md
  - docs/zh-CN/10-测试验收/验证与确认策略.md
  - tests/README.md
  - tests/unit/CMakeLists.txt
  - tests/smoke/CMakeLists.txt
  - tools/validation/validate_v0_1.py
  - tools/ai-governance/check_text_encoding.py
  - tools/ai-governance/check_local_ai_tooling.py
  - .github/workflows/ci.yml
  - .github/workflows/text-encoding-check.yml
  - .github/workflows/ai-governance-check.yml
  - AGENTS.md
---

# Testing & QA Specification

## 1. Testing Framework

### 1.1 Purpose
Define the test infrastructure, build integration, and execution environment.

### 1.2 Framework Selection

| Decision | Rationale |
|----------|-----------|
| Qt Test Framework (Qt6::Test) | Native Qt integration, QSignalSpy, offscreen rendering support |
| CTest (CMake test driver) | Cross-platform test runner, unified entry for CI and local validation |
| Ninja build system | Fast incremental builds, parallel compilation |

### 1.3 Test Macros

Two CMake convenience macros register tests into CTest:

#### huayan_add_unit_test (unit tests)

```cmake
# Defined in tests/unit/CMakeLists.txt
function(huayan_add_unit_test target source)
    add_executable(${target} ${source})
    target_link_libraries(${target} PRIVATE HuayanShared Qt6::Test)
    target_include_directories(${target} PRIVATE ${CMAKE_SOURCE_DIR}/shared)
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endfunction()
```

Key behavior:
- Automatically links `HuayanShared` lib and `Qt6::Test`
- Adds `shared/` include path
- Registers into CTest
- Sets `QT_QPA_PLATFORM=offscreen` for headless execution (required on Linux CI and developer machines without display)

#### huayan_add_smoke_test (smoke / integration tests)

```cmake
# Defined in tests/smoke/CMakeLists.txt
function(huayan_add_smoke_test target source)
    # Same as unit test macro, plus:
    target_compile_definitions(${target} PRIVATE HUAYAN_SOURCE_DIR="${CMAKE_SOURCE_DIR}")
endfunction()
```

Key difference:
- Adds `HUAYAN_SOURCE_DIR` compile definition so smoke tests can locate example project files at runtime

### 1.4 CTest Registration Rules

| Aspect | Rule |
|--------|------|
| Test naming | Test binary name is the CTest test name |
| Environment | All tests set `QT_QPA_PLATFORM=offscreen` |
| Test directory | Single `build/` directory at repo root |
| Build type | No build-type-specific test directories (`build-release`, `build-debug` etc.) |

### 1.5 Running Tests

```bash
# All tests
ctest --test-dir build --output-on-failure

# Filter by name pattern
ctest --test-dir build -R "^test_" --output-on-failure

# Single test binary (direct execution)
QT_QPA_PLATFORM=offscreen ./build/bin/test_bindingengine

# Single test binary (via CTest)
ctest --test-dir build -R test_bindingengine --output-on-failure
```

---

## 2. Test Levels

### 2.1 Purpose

Define the three testing levels: unit, smoke, and integration / end-to-end. Each level targets different risk and feedback properties.

### 2.2 Level Definitions

| Level | Location | What It Tests | Runtime Dependency | Headless |
|-------|----------|---------------|-------------------|----------|
| Unit | `tests/unit/` | Individual classes and functions in isolation | `HuayanShared + Qt6::Test` only | Yes |
| Smoke | `tests/smoke/` | Cross-module integration, project file loading, service wiring | `HuayanShared + real project files` | Yes |
| End-to-end | Future | Full Runtime executable loading real projects | SCADARuntime binary | Partial |

### 2.3 Unit Tests

**Purpose**: Verify individual C++ components in isolation.

**Rules**:
- Each unit test covers one logical component (binding engine, tag service, action executor, etc.)
- Unit tests use Qt Test Framework's `QCOMPARE`, `QVERIFY`, `QVERIFY2`, `QSignalSpy`
- Mock or stub dependencies via constructor injection or service interfaces
- All unit tests must pass in offscreen (headless) mode
- Test data files go in a `test_<name>_data/` subdirectory when needed

**Current coverage (from tests/unit/CMakeLists.txt)**:

| Test | Coverage Target | Test Case Count |
|------|----------------|-----------------|
| test_bindingengine | Binding registration, update, cancel, signals, fallback, 5 property types | 17 |
| test_statictagservice | Static tag CRUD, type validation, duplicate detection, data quality | 13 |
| test_runtimedatabridge | Tag read/write, snapshot, signals, quality cache sync | 11 |
| test_datasourcenode | DataSourceNode serialization, error handling | 11 |
| test_tagquality | Enum mapping, serialization, signals, state transitions | 11 |
| test_actionexecutor | Write tag, set property, switch page, failure paths | 6 |
| test_projectfilereader | Document read/write, legacy format compatibility, error handling | 6 |
| test_modbusadapter | Modbus protocol adapter |  |
| test_alarmservice | Alarm service baseline |  |
| test_memorytrendservice | In-memory trend service |  |
| test_projectvalidator | Project model validation |  |
| test_datasourcemanager | Data source manager |  |

### 2.4 Smoke Tests

**Purpose**: Validate that core modules work together in a realistic scenario. Smoke tests load real project files and exercise the main data flow path.

**Current smoke test (test_runtime_smoke)**:
- **testLoadMinimalProject**: Creates a minimal ProjectDocument in-memory, writes to file, loads via ProjectFileReader, verifies tags and pages
- **testLoadV01MinimalRuntimeProject**: Loads `examples/v0.1/minimal-runtime-project/minimal-runtime-project.hy` (6 tags, 1 page, 6 items)
- **testTagMetadataReadable**: Registers tags with StaticTagService, updates values, verifies quality is Good, verifies getTagInfo returns name/value/quality/dataType
- **testRuntimeDataBridgeWithStaticTags**: Creates StaticTagService + RuntimeDataBridge, verifies hasTag/getTagValue/snapshot with quality propagation

**Rules**:
- Smoke tests must use real project files from `examples/` directory
- Smoke tests must not depend on external devices, networks, or special hardware
- All smoke tests must pass in offscreen (headless) mode

### 2.5 End-to-End Tests

**Future scope**:
- Full SCADARuntime binary execution with realistic project files
- Screen capture or DOM-diff validation
- Designer workflow automation (create project -> edit -> save -> reload)
- Runtime startup -> tag update -> UI property change verification
- Cross-platform parity tests (Linux, Windows, macOS)

---

## 3. Coverage Expectations

### 3.1 Purpose
Define coverage targets by module criticality, without specifying concrete percentage numbers.

### 3.2 Module Coverage Levels

| Module | Target Level | Current Status |
|--------|-------------|----------------|
| Shared Core (HuayanShared) | Full unit test coverage for all public APIs | Active: 12+ unit tests |
| Tag Service | All CRUD operations, type validation, quality transitions | Active |
| Binding Engine | Registration, update, cancel, all property types, fallback | Active |
| Action Executor | All action types, failure paths, ack/error states | Active |
| RuntimeDataBridge | Read, write, snapshot, signals, quality cache | Active |
| ProjectFileReader | Read, write, schema validation, error handling | Active |
| ProtocolAdapter | Modbus baseline (read coils, read registers) | Active |
| Alarm Service | Rule evaluation, state transitions | Partial |
| Trend Service | Data sampling, query, expiration | Partial |
| Project Validator | Schema validation, constraint checks | Partial |
| Runtime UI | Smoke-level only | Partial |
| Designer UI | Not yet covered | Not started |

### 3.3 Coverage Rules

| Rule | Description |
|------|-------------|
| Public API coverage | Every public method in shared/core/ must have at least one unit test |
| Error path coverage | Every public method must test at least one failure/error path |
| Signal coverage | Qt signals must be verified with QSignalSpy where applicable |
| Edge case coverage | Boundary values, empty inputs, null pointers, invalid types |
| No coverage regression | New code must not reduce existing test count or pass rate |
| No concrete percentage target | Coverage % is not enforced; module-level existence is the gate |

---

## 4. CI Integration

### 4.1 Purpose
Define how tests execute in GitHub Actions, including path-aware optimization and CTest baseline.

### 4.2 CI Path Classification

| Category | Trigger | Includes CTest | Estimated Time |
|----------|---------|---------------|----------------|
| docs-assets-only | Only `docs/` or `assets/ui/` changes | No | ~30s |
| qml-only | Only `.qml` or `qml/` changes | No | ~5min |
| shared-core | Changes in `shared/core/` | Yes (Ubuntu + Windows) | ~15min |
| runtime | Changes in `runtime/` | Yes (Ubuntu + Windows) | ~15min |
| release-deploy | Changes in `release/` or `deploy/` | Yes (Ubuntu + Windows) | ~20min |
| default | Other changes | Yes (Ubuntu + Windows) | ~15min |

### 4.3 CTest in CI

- CTest runs on Ubuntu + Windows for `shared-core`, `runtime`, `release-deploy`, and `default` categories
- Tests run with `QT_QPA_PLATFORM=offscreen` for headless execution
- CMake option `HUAYAN_BUILD_TESTS=ON` controls test build (default: ON)
- Test failures block PR merge

### 4.4 CI when Actions Quota Is Exhausted

When GitHub Actions quota is insufficient, follow local validation priority (see section 5):

| Change Type | Local Requirement | CI Fallback |
|-------------|-------------------|-------------|
| Docs / governance | Text encoding + diff check | workflow_dispatch after quota restored |
| C++ code | Build + CTest | workflow_dispatch after quota restored |
| QML code | Build + smoke verification | workflow_dispatch after quota restored |
| third_party / CMake | Build + CTest + install verification | workflow_dispatch after quota restored |

---

## 5. Local Validation Standards

### 5.1 Purpose
Define the minimum local verification that must pass before a PR is created or updated. This is the primary verification method when CI is unavailable.

### 5.2 Validation Priority (P0-P5)

| Priority | Check | Command | Must Pass |
|----------|-------|---------|-----------|
| P0 | Compilation | `cmake --build build --parallel` | Yes (zero errors, zero warnings) |
| P1 | CTest | `ctest --test-dir build --output-on-failure` | Yes (100% pass) |
| P2 | Scope review | Manual diff review | Yes |
| P3 | Non-scope review | Manual confirmation | Yes |
| P4 | Text encoding | `python tools/ai-governance/check_text_encoding.py` | Yes |
| P5 | Naming/style | Manual diff review | Yes |

> Priority defines execution order. All checks P0-P1 are mandatory for every code change. P4 is mandatory for all changes affecting tracked text files.

### 5.3 Unified Validation Script

```bash
# Full V0.1 validation suite (whitespace, encoding, build, CTest)
python tools/validation/validate_v0_1.py --build-dir build

# With explicit base branch comparison
python tools/validation/validate_v0_1.py --build-dir build --base origin/main
```

The script runs in sequence:
1. **git diff BASE...HEAD --check** — PR diff whitespace check
2. **git diff --check** — working tree check (optional, `--working-tree`)
3. **Text encoding check** — `tools/ai-governance/check_text_encoding.py`
4. **CMake build** — `cmake --build build --parallel`
5. **CTest** — `ctest --test-dir build --output-on-failure`

Exit code: 0 = all passed, 1 = failure.

### 5.4 Local Build Baseline

```bash
# First build or clean rebuild
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel

# Incremental build
cmake --build build --parallel
```

Prerequisites:
- CMake 3.22+
- Qt 6.8.3 (Linux) or Qt 6.8+ (Windows)
- C/C++ compiler (gcc / Clang / MSVC)
- libmodbus v3.1.12 (git submodule)

---

## 6. Validation Scripts

### 6.1 Purpose
Catalog all validation scripts used in local, CI, and release gates.

### 6.2 Script Registry

| Script | Purpose | When to Run | Fail Condition |
|--------|---------|-------------|----------------|
| `tools/ai-governance/check_text_encoding.py` | Detect garbled text, mojibake, high-density question marks in UTF-8 files | Every PR, every release | Unicode replacement char, mojibake fragments, 4+ consecutive `?` in docs |
| `tools/ai-governance/check_local_ai_tooling.py` | Check local AI CLI environment, project governance files, CodeGraph index | Developer onboarding, environment setup | Missing required commands or governance files |
| `tools/ai-governance/check_local_ai_tooling.py --strict-ai-cli` | Fail if no AI CLI available | Strict onboarding gate | No AI CLI candidate found |
| `tools/ai-governance/check_local_ai_tooling.py --strict-codegraph` | Fail if CodeGraph CLI or index missing | CodeGraph-dependent workflows | CodeGraph CLI or `.codegraph/` index missing |
| `tools/validation/validate_v0_1.py` | Unified V0.1 pre-PR validation (diff check, encoding, build, CTest) | Before every PR | Any sub-check fails |

### 6.3 Text Encoding Check Details

The encoding checker is intentionally conservative:

**Checked extensions**: `.md`, `.txt`, `.yml`, `.yaml`, `.json`, `.py`, `.ps1`, `.cmake`

**Checked roots**: `README.md`, `docs/`, `tools/`, `.github/workflows/`, `schemas/`

**Fail triggers**:
- Unicode replacement character (`\ufffd`)
- High-density question marks (4+ consecutive `?`)
- Known mojibake byte sequences (`Ã`, `Â`, `â€`, `ä¸`, `æ`, `å`, `ç`)

### 6.4 Local AI Tooling Check Details

This script is intentionally read-only: no installation, no network access, no config mutation, no project file writes.

**Base commands checked**: git, python, cmake, node (optional), npm (optional), ninja (optional)

**AI CLI candidates**: opencode, codex, openspec, omo, bun (all optional)

**Required project files**: AGENTS.md, .agents/README.md, docs/05-ai-project-os/README.md + 7 more governance docs

---

## 7. Smoke Tests

### 7.1 Purpose
Define the smoke test baseline, which validates that core modules work together end-to-end without external dependencies.

### 7.2 Current Smoke Test Baseline

The smoke test `test_runtime_smoke` covers:

| Scenario | What It Proves |
|----------|---------------|
| Load in-memory minimal project | ProjectFileReader correctly reads a minimal .hy file created programmatically |
| Load V0.1 fixed validation project | Runtime can load the canonical example project from disk (6 tags, 1 page, 6 items) |
| Tag metadata query via StaticTagService | Tag registration, value update, quality transition, getTagInfo metadata shape |
| RuntimeDataBridge integration | Bridge wraps StaticTagService, exposes hasTag/getTagValue/snapshot, quality is propagated |

### 7.3 Smoke Test Rules

- Must not depend on external devices, networks, or special hardware
- Must use real project files from `examples/` directory
- Must pass in headless mode (`QT_QPA_PLATFORM=offscreen`)
- Must be registered via `huayan_add_smoke_test` in `tests/smoke/CMakeLists.txt`
- New smoke tests should be added when introducing a new cross-module integration path

### 7.4 Smoke Baseline Script

`tests/smoke/Invoke-MinimalBaseline.ps1` orchestrates:
1. Designer smoke
2. Runtime smoke
3. Runtime loading V1 example project

---

## 8. Test Directory Structure and Naming

### 8.1 Purpose
Define consistent conventions for test file locations and naming.

### 8.2 Conventions

| Aspect | Convention | Example |
|--------|-----------|---------|
| Unit test directory | `tests/unit/` | `tests/unit/test_bindingengine.cpp` |
| Smoke test directory | `tests/smoke/` | `tests/smoke/test_runtime_smoke.cpp` |
| Unit test file naming | `test_<component>.cpp` | `test_statictagservice.cpp` |
| Smoke test file naming | `test_<scope>_smoke.cpp` | `test_runtime_smoke.cpp` |
| Test binary naming | `test_<name>` | `test_bindingengine` |
| Test data directory | `test_<name>_data/` alongside source | `test_projectfilereader_data/` |
| CMake registration | `huayan_add_unit_test(test_<name> test_<name>.cpp)` | `tests/unit/CMakeLists.txt` |
| CMake registration (smoke) | `huayan_add_smoke_test(test_<name> test_<name>.cpp)` | `tests/smoke/CMakeLists.txt` |

### 8.3 New Test Checklist

When adding a new test:
1. Create `tests/unit/test_<name>.cpp` or `tests/smoke/test_<scope>_smoke.cpp`
2. Register in corresponding `tests/<level>/CMakeLists.txt` using the appropriate macro
3. If test requires data files, create `tests/unit/test_<name>_data/` directory
4. Set `QT_QPA_PLATFORM=offscreen` (automatic via macro)
5. Verify full CTest suite still passes

---

## 9. Evidence Collection

### 9.1 Purpose
Define how test and validation results are recorded and associated with PRs, releases, and audits.

### 9.2 PR Validation Evidence

Each PR must include validation evidence in the PR body:

```markdown
## Validation
- Build: cmake --build build --parallel (passed)
- CTest: ctest --test-dir build --output-on-failure (X/Y passed)
- Encoding: python tools/ai-governance/check_text_encoding.py (passed)
- Validate: python tools/validation/validate_v0_1.py --build-dir build (passed)
```

### 9.3 Release Validation Evidence

Release validation is governed by the Release Process spec. Key evidence types:

| Evidence Type | How Collected | Stored In |
|---------------|---------------|-----------|
| Build artifacts | Release gate pipeline | GitHub Release artifacts |
| CTest results | Release gate CTest run | GitHub Actions artifact and owning Issue/PR or Release record |
| Validation script results | validate_v0_1.py run | PR body or release note |
| Manual acceptance | Version-bound UAT and Owner evidence | Owning Issue / PR / GitHub Release record |

### 9.4 Validation Evidence Policy

The canonical policy is `docs/zh-CN/10-测试验收/验证与确认策略.md`:

- Release-blocking conclusions must trace from L6 evidence to applicable requirements or an explicit governance, regulatory, or release constraint.
- Evidence must identify the version, commit or artifact digest, supported environment, result status, deviations, known risks, and owning Issue/PR or release record.
- Missing, blocked, infrastructure-failed, unexecuted, or untraceable evidence must not be reported as passed.
- Reruns retain the original failure and the associated fix or environment explanation.
- Storage paths, retention periods, and archive moves are version-bound controls; this OpenSpec does not invent a fixed `docs/validation/archive/` lifecycle.

---

## 10. Audit System

### 10.1 Purpose
Define audit levels, release-adjacent engineering gates, and evidence requirements that interact with the testing infrastructure.

### 10.2 Audit Levels

| Level | Description | Test Requirement |
|-------|-------------|-----------------|
| L1 | CI check | All CTest pass, text encoding pass |
| L2 | PR review | L1 + scope review + manual diff hygiene |
| L3 | Release gate | L2 + smoke tests + manual acceptance + screenshot evidence |
| L4 | Full audit | L3 + cross-platform CTest + install verification |

---

## 11. Non-Goals

The following are explicitly out of scope for the current testing specification:

- Concrete coverage percentage targets (module-level coverage existence is the gate)
- UI test automation framework (QML GUI tests via Qt Quick Test)
- Performance / benchmark tests
- Fuzz testing
- Formal static analysis integration
- Third-party test dependency beyond Qt6::Test
- Web-based test reporting or dashboard
- Automatic flaky test detection / quarantine
- Test environment provisioning scripts (Docker, VM images)

---

## 12. References

| Document | Why |
|----------|-----|
| `docs/zh-CN/10-测试验收/验证与确认策略.md` | Build commands, CTest execution, test addition flow |
| `docs/zh-CN/07-开发指南/统一构建使用指南.md` | CI path classification, CTest in CI, build caching |
| `docs/zh-CN/05-软件设计/构建系统设计.md` | CI quota strategy, validation priority, failure classification |
| `docs/zh-CN/10-测试验收/验证与确认策略.md` | Active/archive evidence lifecycle, per-round rules |
| `docs/zh-CN/10-测试验收/验证与确认策略.md` | Audit levels and release-adjacent gates |
| `tests/README.md` | Test directory structure, CTest list, adding new tests |
| `tests/unit/CMakeLists.txt` | Unit test registration macros and current test list |
| `tests/smoke/CMakeLists.txt` | Smoke test registration macro |
| `tests/smoke/test_runtime_smoke.cpp` | Current smoke test implementation |
| `tools/validation/validate_v0_1.py` | Unified V0.1 pre-PR validation script |
| `tools/ai-governance/check_text_encoding.py` | Text encoding check implementation |
| `tools/ai-governance/check_local_ai_tooling.py` | Local AI tooling environment check |
| `.github/workflows/ci.yml` | CI workflow definition |
| `AGENTS.md` | Build/test commands, completion definition, compact rules |
