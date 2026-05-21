# Huayan AI Project OS Directory

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/05-ai-project-os/README_CN.md
> Issue: #451

This directory is the current entry for Huayan AI handoff, worker coordination, batch execution, and AI development rules.

## Who This Directory Serves

- AI workers who need the current handoff entry and execution rules.
- PO agents who coordinate Issues, PR review, rework, and batch execution.
- Maintainers who audit AI execution boundaries and local validation requirements.

## Directory Responsibility

- Hold the current AI handoff index, context pack, development standard, branch-cleanup rules, and coordination hard gates.
- Define how workers read GitHub tasks, execute atomic tasks, validate locally, and write results back.
- Keep AI coordination rules separate from general engineering baseline and business architecture documents.

## Recommended Starting Points

| Document | Why read it |
|---|---|
| `agent-handoff-index.md` | Unified handoff index for AI workers. |
| `huayan-agent-context-pack.md` | Default context package for normal tasks. |
| `ai-development-standard.md` | Current consolidated AI execution standard. |
| `po-worker-coordination-hard-gate.md` | Current hard gate for PO-agent and worker coordination. |
| `atomic-task-local-validation-branch-cleanup.md` | Atomic task, validation, and source-branch cleanup rules. |

## What Should Not Go Here

- Product-definition or release-planning content.
- General build, dependency, or CI rules that belong in `../04-development/`.
- Historical process logs that should eventually move to `../archive/process/`.

## Migration Relation

- `docs/05-ai-project-os/` is the target directory for current AI execution and coordination rules.
- Legacy directories such as `docs/ai-governance/` and `docs/roles/` remain migration debt and must not override the current entry.
- This task only closes the directory entry pair and does not change AI Project OS semantics.

## Archive Reminder

- Archive materials are traceability only and cannot override the current AI execution rules in this directory.
- Superseded AI coordination material should move to `../archive/process/` or another archive location through later atomic tasks.
