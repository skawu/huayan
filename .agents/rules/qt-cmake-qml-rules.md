# Qt / CMake / QML Rules

> Status: canonical

## QML + resources.qrc

- After modifying any `.qml` file, check `resources.qrc` for the entry.
- After adding a new `.qml` component, confirm registration in `resources.qrc` or `qmldir`.
- Missing qrc entry is the #1 most common runtime issue.

## Runtime / Designer Startup

After modifying the startup chain, verify:
- QML import paths are correct.
- `rootObjects()` returns the expected object(s).
- Fallback error page loads on failure.
- Startup logs are present and actionable.

## CMakeLists.txt Changes

Every `CMakeLists.txt` change must explain which target, source file, or resource is added, removed, or modified, and why.

## Prohibited

- No GPL-only or Commercial-only dependencies without explicit Owner Gate.
- No deletion of logs, tests, assertions, or error handling to hide failures.
- No QML direct protocol connection — always use ProtocolAdapter chain.
