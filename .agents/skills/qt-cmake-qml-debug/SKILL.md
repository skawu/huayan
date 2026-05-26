---
name: qt-cmake-qml-debug
description: Huayan-specific skill to debug Qt/CMake/QML/resources.qrc/Runtime/Designer startup and build issues.
---

# qt-cmake-qml-debug

## When to use

- Runtime fails to start or `rootObjects()` returns empty.
- QML components fail to load (white screen, missing module errors).
- New QML component was added and is not visible.
- CMake build fails or new source files are not compiled.
- Designer cannot load a project.

## Inputs

- Build log or error message
- Relevant CMakeLists.txt files
- resources.qrc content
- QML import paths
- QQmlEngine / QQuickView setup code (if applicable)

## Execution flow

1. **Build failure**: Check CMakeLists.txt for missing source files, missing Qt modules, incorrect target linkage.
2. **QML load failure**: Check `resources.qrc` for the QML file entry, check import paths, check qmldir.
3. **Runtime empty rootObjects()**: Verify QQmlEngine creation, QML import paths, error page fallback, startup log.
4. **Designer failure**: Verify QML singleton registration, plugin availability, import path consistency.
5. **Regression**: Check git log for recent changes to CMakeLists.txt, resources.qrc, or startup code.
6. Output diagnosis and fix steps.

## Output format

```markdown
## Diagnosis
- Symptom: ...
- Phase: build / QML load / runtime / designer
- Evidence: ...

## Root cause
...

## Fix
...

## Verification
...
```

## Forbidden

- Do not remove error-handling logic, assertions, or startup logs.
- Do not bypass the ProtocolAdapter chain by connecting QML directly to a protocol.
- Do not suggest migrating away from Qt/QML.

## Huayan-specific rules

- Every QML change must check `resources.qrc` — this is the #1 most common issue.
- After fixing a startup issue, verify: (1) QML imports, (2) rootObjects(), (3) error page, (4) startup logs.
- CMakeLists.txt changes must explain which target, source, or resource is changing and why.
