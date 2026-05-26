# Debug Command

## Invokes

- `debug-radar` skill
- `qt-cmake-qml-debug` skill

## Input

- Bug description or error message
- Build log or QML error output
- Reproduction steps

## Execution steps

1. Run `debug-radar` for structured bug analysis: symptom, phase, evidence, hypotheses, files.
2. If Qt/QML/CMake/runtime startup related, run `qt-cmake-qml-debug` for Huayan-specific checks.
3. Combine findings and propose a fix.

## Output

Symptom, phase, evidence, root cause hypothesis, relevant files (including resources.qrc and CMakeLists.txt), proposed fix, verification steps.

## Forbidden

- Do not delete logs, assertions, or error handling to mask the issue.
- Do not fix without identifying root cause.
