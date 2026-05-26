# Example: Runtime Startup Failure (rootObjects() empty)

## Scenario

After modifying the QML entry file, `rootObjects()` returns an empty list and the runtime shows a blank window.

## Input Materials

- Modified `runtime/main.qml` (example path)
- Error log: `qrc:/main.qml: module "Huayan.Controls" is not installed` (example)
- `resources.qrc` listing

## Invoked Skill

- `qt-cmake-qml-debug`

## Execution Steps

1. Check `resources.qrc` for the new QML file entry.
2. Check QML import paths in `QQmlEngine::addImportPath()`.
3. Verify imported module exists in build output.
4. Check `qmldir` for module registration.

## Expected Output

Diagnosis: missing import path. Fix: add import path or install module. Verification: confirm `rootObjects()` returns one object.

## Forbidden

- Do not remove the error page fallback.
- Do not bypass the QML engine setup.

## Huayan Checkpoints

- [ ] `resources.qrc` checked
- [ ] CMakeLists.txt checked for new QML resource
- [ ] `rootObjects()` verified
- [ ] Error page tested on failure
