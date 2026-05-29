---
name: debug-radar
description: Structured debugging workflow for C++20 and QML runtime issues in Huayan.
---

## Purpose

Unstructured debugging wastes time on wrong hypotheses and masks regressions by deleting error handlers. This skill enforces a systematic bug analysis pipeline — from symptom capture through root cause, fix, and regression testing — tuned for Huayan's C++20/Qt6/QML stack.

## When to use

- A runtime crash, hang, or incorrect behavior is reported in Huayan Runtime or tests.
- Build failures that survive a clean rebuild.
- Test failures in `ctest` with unclear root cause.
- QML rendering errors, binding failures, or action execution bugs.
- Before claiming a bug-fix Issue.

## Inputs

- Symptom description (what is observed vs. what was expected).
- Build output or runtime logs.
- Stack trace or debugger output if available.
- Reproducer steps or test case that triggers the bug.
- Related source file paths.

## Outputs

- Structured bug analysis document: Symptom → Phase → Evidence → Hypotheses → Root Cause → Fix → Verification → Regression.
- Concrete file paths and line numbers for root cause and fix.
- Evidence: logs, stack traces, before/after test results.

## Steps

1. **Define symptom** in one sentence. Be precise — "Runtime crashes on tag binding" not "it's broken".
2. **Determine phase**: Build (CMake/compile error), Startup (QML engine init, plugin load), Runtime (binding, action, MQTT), Shutdown (destructor order, thread join).
3. **Collect evidence**: `ctest --output-on-failure` for test failures; `cmake --build build --verbose` for build errors; QML engine warnings via `qWarning()`; debugger backtrace for crashes.
4. **List hypotheses**, ordered by likelihood. For each, note what evidence would confirm or refute it.
5. **Identify files**: narrow to the minimum set of source files most likely containing the root cause, based on evidence and phase.
6. **Apply fix**: make the minimal change. Do not delete error handling, assertions, or logging to silence failures.
7. **Verify fix**: reproduce the original failure scenario; confirm the fix resolves it without new side effects.
8. **Run regression checks**: `cmake --build build && ctest --test-dir build --output-on-failure`; re-run the specific test or reproducer; check for new warnings.

## QA Scenarios

### Scenario: QML binding silently fails
- **Tool**: `qWarning()` output, QML debugger, file read of binding model
- **Preconditions**: A tag-to-UI-property binding does not update the UI when the tag value changes.
- **Steps**: Capture QML engine warnings; check `BindingEngine` logs; verify tag exists in `ProjectDocument`; confirm property path matches QML component.
- **Expected Result**: Root cause identified (missing tag, wrong path, or signal not emitted). Fix applied and verified with manual Runtime test.
- **Evidence**: Before/after QML console output + fix commit diff.

### Scenario: Test suite regression after refactor
- **Tool**: `ctest --test-dir build --output-on-failure`, `git bisect`
- **Preconditions**: 3 tests fail after a refactor PR, but all tests passed before merge to main.
- **Steps**: Read failing test output; trace changed files from the refactor PR; cross-reference test assertions with refactored code; form hypothesis about which change broke the invariant.
- **Expected Result**: Specific commit and file identified as root cause. Fix applied. Full test suite passes.
- **Evidence**: `git bisect log` or equivalent tracing + ctest pass output.
