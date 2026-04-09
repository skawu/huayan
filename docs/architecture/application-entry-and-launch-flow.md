# Application Entry And Launch Flow

## Formal Product Entry Paths

### Designer

- C++ entry: [designer/src/designer_entry.cpp](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
- QML root loaded by the application engine: [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- Product path meaning:
  - initializes `QGuiApplication`
  - registers runtime-facing services and widget factory context
  - loads the packaged QML entry through `qrc:/src/DesignerShell.qml`

### Runtime

- C++ entry: [runtime/src/main.cpp](/f:/workspace/scada/huayan/runtime/src/main.cpp)
- QML root loaded by the application engine: [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)
- Product path meaning:
  - initializes `QGuiApplication`
  - loads project document and tag backend
  - exposes runtime services to QML
  - loads the packaged QML entry through `qrc:/runtime/RuntimeShell.qml`

## Development Validation Paths

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`

These are development-only validation paths.

They are used for:

- short visual smoke tests
- syntax/runtime validation after local QML edits
- screenshot capture during PR validation

They are not the formal product launch flow because they bypass:

- the normal C++ application bootstrap
- packaged resource loading assumptions
- full service and import-path setup used by the product binaries

## Required Validation Discipline

- Product behavior should be reasoned about against the C++ entry path first.
- `qml.exe` validation is only a short smoke-test path.
- GUI validation runs must use:
  - `QT_QUICK_CONTROLS_STYLE=Basic`
  - 2 to 3 seconds maximum runtime
- Long-running `qml.exe` sessions are not acceptable as a normal validation method.

## Path Classification

### Formal product paths

- `designer/src/designer_entry.cpp -> qrc:/src/DesignerShell.qml`
- `runtime/src/main.cpp -> qrc:/runtime/RuntimeShell.qml`

### Development-only validation paths

- `qml.exe src/DesignerShell.qml`
- `qml.exe runtime/RuntimeShell.qml`
