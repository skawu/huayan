# Example: New QML Component Missing from resources.qrc

## Scenario

A developer adds a new QML component `CustomButton.qml` and uses it in `main.qml`. The runtime builds successfully but the component is not visible.

## Input Materials

- New file: `runtime/components/CustomButton.qml`
- Modified file: `runtime/main.qml`
- `resources.qrc`

## Invoked Skill / Command

- `qt-cmake-qml-debug` skill (via `debug` command)

## Execution Steps

1. Check `resources.qrc` for `CustomButton.qml`.
2. Add `<file>components/CustomButton.qml</file>` to `resources.qrc`.
3. Rebuild (`cmake --build build`).
4. Re-run and confirm the component renders.

## Expected Output

Fix: `resources.qrc` updated with the new QML file entry.
Verification: rebuild and runtime renders the button correctly.

## Forbidden

- Do not skip `resources.qrc` — this is the most common QML issue in Huayan.

## Huayan Checkpoints

- [ ] `resources.qrc` updated
- [ ] QML import path verified
- [ ] `qmldir` updated if the component is a module export
