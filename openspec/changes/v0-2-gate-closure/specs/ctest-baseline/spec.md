## ADDED Requirements

### Requirement: CTest full baseline passes

The system SHALL ensure that `ctest --test-dir build --output-on-failure` returns zero failures across all enabled tests.

#### Scenario: ctest returns zero failures

- **WHEN** running `cmake --build build && ctest --test-dir build --output-on-failure`
- **THEN** the exit code SHALL be 0 (zero failures)

### Requirement: Disabled test_runtime_integration

The `test_runtime_integration` test, which references the deleted `IEC61499RuntimeManager`, SHALL be handled without causing CTest failures. The preferred approach is to prefix the test name with `DISABLED_` in `tests/iec61499/CMakeLists.txt`.

#### Scenario: Disabled test does not cause failure

- **WHEN** running `ctest --test-dir build --output-on-failure`
- **THEN** `test_runtime_integration` SHALL NOT appear as a failure
- **THEN** the test source file SHALL remain in the repository

#### Scenario: Disabled test visible in test list

- **WHEN** running `ctest --test-dir build -N`
- **THEN** `DISABLED_test_runtime_integration` SHALL appear in the test list

### Requirement: TODO comment for future restoration

The modified `tests/iec61499/CMakeLists.txt` SHALL include a `TODO` comment explaining why the test is disabled and what needs to be done to restore it.

#### Scenario: TODO comment present

- **WHEN** reading `tests/iec61499/CMakeLists.txt`
- **THEN** the line disabling `test_runtime_integration` SHALL be preceded by a `# TODO` comment explaining the reason and restoration criteria
