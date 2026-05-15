# DeepSeek TUI Development Environment

This document defines the standard DeepSeek TUI development profile for Huayan.

## Purpose

DeepSeek TUI is the current low-cost local AI assistant profile for Huayan development. It must follow `AGENTS.md` and the AI Project OS workflow.

## Required environment

- Windows 10 or Windows 11
- Git
- GitHub CLI
- PowerShell 7
- Python 3.12 or newer
- CMake 3.25 or newer
- Ninja 1.11 or newer
- Qt 6.8.3
- MSVC 2022 or MinGW 13.1.0
- DeepSeek TUI

## Workspace

Recommended layout:

```text
F:\workspace\scada\huayan
F:\workspace\scada\huayan-artifacts
F:\workspace\scada\huayan-cache
```

## Environment lock

The local operator must record:

```text
DeepSeek TUI source:
DeepSeek TUI version:
Start command:
Model name:
Service endpoint:
Config path:
Repository path:
```

Do not write private credential values into the repository.

## First startup

Start DeepSeek TUI in the Huayan repository and ask it to read:

1. `AGENTS.md`
2. `docs/05-ai-project-os/README.md`
3. `docs/05-ai-project-os/ai-project-os.md`
4. `docs/05-ai-project-os/new-chat-handoff.md`
5. `docs/04-development/agent-runtime-profiles.md`
6. Current GitHub Issue or PR

## Work split

Local operator:

- Installs tools.
- Logs in to required services.
- Records local versions.
- Runs local verification commands.

DeepSeek TUI:

- Reads GitHub Issue or PR.
- Writes an execution plan.
- Assists with file changes.
- Helps analyze verification output.
- Prepares PR text.
- Writes results back to GitHub.

## Standard workflow

```text
Issue -> plan -> branch -> change -> verify -> PR -> review -> merged-main -> branch cleanup -> completed
```

## Basic commands

```powershell
gh auth status
git status
gh issue list --repo skawu/huayan --state open
```

For document changes:

```powershell
git diff --check
python tools/ai-governance/check_text_encoding.py
```

For Qt / QML / C++ changes:

```powershell
pwsh tools/product/Invoke-V1Build.ps1
```

If CTest is required:

```powershell
cmake -S . -B build -G Ninja -DHUAYAN_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Completion rule

DeepSeek TUI must use the project completion rule:

```text
Issue completed = PR merged-main + source branch deleted or keep reason written
```
