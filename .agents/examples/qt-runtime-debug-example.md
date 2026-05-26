# Example: Runtime Startup Failure (rootObjects() empty)

## Scenario

After modifying the QML entry file, `rootObjects()` returns an empty list and the runtime shows a blank window.

## Input Materials

- Modified `runtime/main.qml` (added a new import — example path)
- Error log: `qrc:/main.qml: module "Huayan.Controls" is not installed`
- `resources.qrc` listing

## Invoked Skill / Command

- `qt-cmake-qml-debug` skill (via `debug` command)

## Execution Steps

1. Check `resources.qrc` for the new QML file entry.
2. Check QML import paths in `QQmlEngine::addImportPath()`.
3. Verify the imported module exists in the build output.
4. Check `qmldir` files for module registration.

## Expected Output

Diagnosis: missing import path for `Huayan.Controls` in `QQmlEngine::addImportPath()`.
Fix: add the import path or install the missing module.
Verification: run the runtime, confirm `rootObjects()` returns one object.

## Forbidden

- Do not remove the error page fallback.
- Do not bypass the QML engine setup.

## Huayan Checkpoints

- [ ] `resources.qrc` checked for the modified QML file
- [ ] CMakeLists.txt checked for any new QML resource
- [ ] `rootObjects()` verified
- [ ] Error page tested on failure
