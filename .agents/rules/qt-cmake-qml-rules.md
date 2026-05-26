# Qt / CMake / QML Rules

- After modifying any `.qml` file, check `resources.qrc` for the entry.
- After adding a new `.qml` component, confirm registration in `resources.qrc` or `qmldir`.
- Missing qrc entry is the #1 most common runtime issue.
- After modifying the startup chain, verify: QML import paths, `rootObjects()`, fallback error page, startup logs.
- Every `CMakeLists.txt` change must explain which target, source file, or resource is added, removed, or modified, and why.
- No GPL-only or Commercial-only dependencies without explicit Owner Gate.
- No QML direct protocol connection — always use ProtocolAdapter chain.
