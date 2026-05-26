---
name: repo-cartographer
description: Generate a project code map covering Designer, Runtime, shared/core, docs, tests, CMake, qrc, and QML relationships.
---

# repo-cartographer

## When to use

- First time exploring the Huayan repository.
- Before making cross-cutting changes that affect multiple modules.
- During PR review to verify that all impacted files have been considered.

## Inputs

- Repository root path
- Optional: specific module or directory to focus on

## Execution flow

1. Scan top-level directory structure.
2. Map the following modules:
   - `runtime/` — runtime source, QML, Qt Quick, backend logic
   - `shared/core/` — core services, model definitions, ProtocolAdapter, DataFlow, EventFlow
   - `docs/` — documentation center with sub-directory structure
   - `tests/` — test directory (CTest, smoke tests)
   - `tools/` — utility scripts
   - Root files: `AGENTS.md`, `CMakeLists.txt`, `resources.qrc`, `build.sh`/`build.bat`
3. Identify QML-to-C++ binding points, ProtocolAdapter chains, and qrc resource registrations.
4. Summarize relationships and dependencies.
5. List files likely impacted by a change in each module.

## Output format

```markdown
## Code Map

| Module | Path | Key files | Depends on |
|--------|------|-----------|------------|
| ...    | ...  | ...       | ...        |

### Impact analysis
- Changing `runtime/` affects: ...
- Changing `shared/core/` affects: ...
```

## Forbidden

- Do not modify any file.
- Do not trace runtime call stacks or generate UML.
- Do not infer undocumented behavior.

## Huayan-specific rules

- Always include `resources.qrc` and `CMakeLists.txt` in the dependency map.
- Note the `ProtocolAdapter` chain for any protocol-related module.
- Distinguish between `.agents/skills/` (shared AI skills) and `.opencode/skills/` (OpenCode skills).
