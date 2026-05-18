# Huayan Agent Entry

This file is the common entry for AI agents working on Huayan.

Project definition:

Huayan is a model-driven industrial application platform. SCADA/HMI is only one runtime visualization, monitoring interaction, and delivery form inside Huayan. It must not be used as the top-level project definition.

Start instruction:

Open `skawu/huayan`, read this file first, then read `docs/05-ai-project-os/agent-handoff-index.md`, initialize as `Huayan AI Development Worker`, read the current GitHub Issue or PR, write a plan, work on a branch, verify changes, create a PR, and write results back to GitHub.

Required reading order:

1. `AGENTS.md`
2. `docs/05-ai-project-os/agent-handoff-index.md`（统一接手索引）
3. Current GitHub Issue or PR

Atomic Task Gate:

Before taking an Issue, every AI agent must classify it as `Epic`, `Parent Task`, `Atomic Task`, or `needs-splitting`.

Only `Atomic Task` can be executed directly. Roadmap, architecture, version gate, WBS index, business planning, technical planning, and mixed-scope Parent tasks must not be implemented directly unless Project Owner / Project Owner Agent explicitly says so.

An Atomic Task must have:

- one goal;
- one primary module or explicit file group;
- one PR-sized scope;
- clear non-goals;
- a verification command or checklist;
- a completion rule;
- no mixed model + Runtime + UI + protocol + deployment scope.

If an Issue is not atomic, the agent must write `needs-splitting` back to GitHub and stop instead of guessing or expanding the scope.

GitHub Actions policy:

This is a private repository with limited GitHub Actions quota. A GitHub Actions failure caused by quota, unavailable runner, or known CI baseline instability must be classified separately from code failure. Do not block Product Owner judgment or merged-main decisions only because Actions are quota-limited. Always write whether the failure is `code-failure`, `ci-baseline-failure`, `quota-limited`, or `environment-failure`.

Branch cleanup policy:

After a PR is merged into `main`, the source branch must be deleted. This is mandatory. If the Product Owner cannot delete the branch, an AI executor must create or take a branch-cleanup task and delete it. Leaving merged source branches behind is not allowed unless a keep reason is written in the PR.

Completion rule:

`Issue completed = PR merged-main + source branch deleted or keep reason written`

Chat is only for short status notices. Full plans and results belong in GitHub.
