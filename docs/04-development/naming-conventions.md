# Naming Conventions

This document defines the active naming baseline for QML and C++ in the Huayan codebase. The goal is to align the project with Qt 6 / Qt Quick conventions without triggering a disruptive mass rename.

## QML Naming

- QML files use `PascalCase.qml`.
- Exported type names match file names exactly.
- Recommended role suffixes:
  - application shell: `*Shell` or `*Window`
  - workspace: `*Workspace`
  - page template: `*Template`
  - industrial reusable component: `Industrial*`
  - preset component or preset assembly: `*Preset`

Examples:

- `DesignerShell.qml`
- `RuntimeShell.qml`
- `IndustrialProcessTemplate.qml`
- `IndustrialConveyorSegment.qml`

Anti-pattern:

- `designer_shell.qml`
- `runtime_shell.qml`

## C++ Naming

- Class names use `PascalCase`.
- Functions use `lowerCamelCase`.
- Local variables use `lowerCamelCase`.
- Parameters use `lowerCamelCase`.
- Private members use `m_memberName`.
- Constants should follow a consistent Qt-style project convention such as `kName`.

## Current Project Naming Problems

- `src/designer_shell.qml`
  - problem: snake_case QML type file
  - why it is bad:
    - does not match normal QML type naming habits
    - weakens consistency between file path and entry type
    - makes future component and workspace abstraction harder
- `runtime/runtime_shell.qml`
  - problem: snake_case QML type file
  - why it is bad:
    - same mismatch with QML type naming expectations
    - increases friction when runtime shells, templates, and components coexist
    - makes entrypoint naming less predictable
- other snake_case QML files
  - if they are real QML types, they should be treated as naming debt
  - if they are historical or transitional entry shells, they should be explicitly documented and gradually retired

## Recommended Mapping

- `src/designer_shell.qml` -> `src/DesignerShell.qml`
- `runtime/runtime_shell.qml` -> `runtime/RuntimeShell.qml`

## This Round's Safe Rename Boundary

This round only renames the two active shell files above. No broader QML rename is performed here. Future renames should happen in small verified batches with all qrc, C++, docs, and validation references updated together.
