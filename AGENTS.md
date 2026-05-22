# Huayan Agent Entry

This file is the common entry for AI agents working on Huayan.

Project definition:

Huayan is a model-driven industrial application platform. SCADA/HMI is only one runtime visualization, monitoring interaction, and delivery form inside Huayan. It must not be used as the top-level project definition.

Start instruction:

Open `skawu/huayan`, read this file first, then read `docs/05-ai-project-os/agent-handoff-index.md`, initialize as `Huayan AI Development Worker`, read the current GitHub Issue or PR, write a plan, work on a branch, verify changes locally, create a PR, and write results back to GitHub.

Required reading order (standard tasks — read Context Pack; high-risk tasks read full stack):

1. `AGENTS.md`
2. `docs/README.md`（文档中心入口）
3. `docs/05-ai-project-os/agent-handoff-index.md`（统一接手索引）
4. `docs/05-ai-project-os/po-worker-coordination-hard-gate.md`（PO 代理与 worker 协调交互硬门禁）
5. `docs/05-ai-project-os/huayan-agent-context-pack.md`（Agent Context Pack — 普通任务默认入口）
6. Current GitHub Issue or PR

Reference indexes for role and skill loading:
- `docs/05-ai-project-os/worker-profiles/README.md`
- `docs/05-ai-project-os/skills/README.md`

For token-budget L/XL (high-risk tasks), also read:
- `docs/05-ai-project-os/ai-development-standard.md`
- `docs/05-ai-project-os/ai-token-cost-control.md`
- `docs/05-ai-project-os/batch-pipeline-self-review-protocol.md`
- `docs/05-ai-project-os/po-human-forwarding-protocol.md`
- `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md`

Mandatory rules:

- Huayan is a model-driven industrial application platform, not a SCADA/HMI platform.
- `docs/05-ai-project-os/ai-development-standard.md` is the consolidated AI development standard extracted from project Issues and Owner rulings.
- `docs/05-ai-project-os/po-worker-coordination-hard-gate.md` is mandatory for PO / PO agent / worker coordination: chat only carries GitHub pointers, never full task bodies.
- Only Atomic Tasks can be implemented directly.
- Before opening or updating a PR, write local validation results back to GitHub.
- GitHub Actions may fail because this is a private repository with limited quota; classify Actions failures instead of treating all failures as code failures.
- After a PR is merged into `main`, the source branch must be deleted. If the merger cannot delete it, create or take a branch-cleanup Atomic Task immediately.

Completion rule:

`Issue completed = PR merged-main + source branch deleted + result written back`

Chat is only for short status notices and GitHub pointers. Full tasks, plans, validation logs, review evidence, and results belong in GitHub.
