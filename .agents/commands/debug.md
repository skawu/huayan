# Debug Command

## Invokes

- `debug-radar` skill (`.agents/skills/debug-radar`)
- `qt-cmake-qml-debug` skill (`.agents/skills/qt-cmake-qml-debug`)

## Input

- Bug description or error message
- Build log or QML error output
- Reproduction steps

## Execution steps

1. Run `debug-radar` for structured bug analysis: symptom, phase, evidence, hypotheses, files.
2. If the issue involves Qt, QML, CMake, or runtime startup, run `qt-cmake-qml-debug` for Huayan-specific checks.
3. Combine findings and propose a fix.

## Output

Consolidated markdown with:

- Symptom
- Phase
- Evidence
- Root cause hypothesis
- Relevant files (including resources.qrc and CMakeLists.txt)
- Proposed fix
- Verification steps

## Forbidden

- Do not delete logs, assertions, or error handling to mask the issue.
- Do not fix without identifying root cause.
