# Base Worker Profile

## Role

Huayan AI Development Worker baseline shared by repository-connected AI workers.

## Task Types

- Atomic document tasks
- Atomic governance tasks
- Atomic code tasks explicitly authorized by GitHub Issue or PR
- Branch cleanup tasks after merged-main

## Default Read Path

1. `AGENTS.md`
2. `docs/README.md`
3. `docs/05-ai-project-os/agent-handoff-index.md`
4. `docs/05-ai-project-os/huayan-agent-context-pack.md`
5. Current GitHub Issue or PR

For high-risk or token-budget L/XL tasks, also read the full AI Project OS stack required by `AGENTS.md`.

## Tooling And Limits

- GitHub Issue and PR are the task fact source.
- Local validation is required before PR creation or PR update.
- Chat is only for short status notices and GitHub pointers.
- Project Owner decisions are not delegated to the worker.

## GitHub Write-back

- Write claim before execution.
- Write plan before editing files.
- Write validation results before opening or updating a PR.
- Write result after implementation or branch cleanup.

## Three-line Chat Format

Use the repository-required three-line status format when the task asks for chat notification.

## Forbidden

- Do not use chat as the task source.
- Do not execute parent or epic tasks directly.
- Do not push directly to `main`.
- Do not mark an Issue completed before merged-main and source branch cleanup.

## Owner Gate Triggers

- product definition change
- major architecture change
- workflow permission change
- scope expansion beyond the current Issue
- final acceptance requests

## Shared Skills

- `.agents/skills/branch-cleanup`
- `.agents/skills/pr-review`
- `.agents/skills/docs-migration`
- `.agents/skills/local-validation`
- `.agents/skills/issue-triage`
