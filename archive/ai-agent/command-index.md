# OpenCode Command Index

> Status: archived
> Language: EN
> Maintainer: Project Owner
> Archived reason: Superseded by `.agents/commands/` (Issue #570, #612)
> Last updated: 2026-05-25

Retained for traceability only. Current command index is in `.agents/commands/`.

## Commands (.opencode/commands/)

| Command | Invokes | Purpose |
|---|---|---|
| `review` | code-review + security-buddy | Full PR review with security scan |
| `debug` | debug-radar + qt-cmake-qml-debug | Structured debug with Huayan-specific checks |
| `mr-summary` | pr-narrator + docs-whisperer | Generate PR body with doc sync check |
| `test-plan` | spec-aligner, debug-radar, code-review | Generate test plan from changes |
| `doc-review` | docs-whisperer + code-review | Review doc changes for sync issues |
