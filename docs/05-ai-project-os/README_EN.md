# Huayan AI Project OS Directory Index

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: docs/05-ai-project-os/README_CN.md

This directory is the governance layer for Huayan AI-assisted engineering. It must not become a dumping ground for every tool note, chat summary, worker habit, or third-party practice.

Core principle:

```text
Abstract the system first, then attach tool adapters.
Core defines the tool-agnostic governance system.
Huayan Profile adapts that system to Huayan.
Tool Adapter Policy defines adapter boundaries.
Tool Adapter Registry attaches concrete tools to Core nodes.
Tool Adapter Operation Playbook explains how agents select adapters in real tasks.
```

`AGENTS.md` is the only root entry for AI Agents. This directory is the detailed governance map behind that root entry.

---

## 1. Mandatory Read Order

A new Agent that enters Huayan must read in this order:

1. `AGENTS.md`
2. `.agents/README.md`
3. `.agents/rules/`
4. `docs/05-ai-project-os/README.md` or `docs/05-ai-project-os/README_CN.md`
5. `docs/05-ai-project-os/ai-project-os-core.md`
6. `docs/05-ai-project-os/huayan-implementation-profile.md`
7. `docs/05-ai-project-os/tool-adapter-policy.md`
8. `docs/05-ai-project-os/tool-adapter-registry.md`
9. `docs/05-ai-project-os/tool-adapter-operation-playbook.md`
10. `docs/05-ai-project-os/agent-handoff-index.md`
11. Current GitHub Issue or PR

For L / XL Token Budget tasks, also read the relevant support protocol documents based on the task scope.

---

## 2. Canonical Document Layers

| Layer | File | Status | Responsibility |
|---|---|---|---|
| Root entry | `AGENTS.md` | canonical | The only root entry for AI Agents. No `.ai-project` or second root entry is allowed. |
| Directory index | `docs/05-ai-project-os/README.md` / `README_CN.md` | canonical | Directory map, read order, document status, and cleanup policy. |
| Core | `ai-project-os-core.md` | canonical | Tool-agnostic, platform-agnostic, language-agnostic governance system. |
| Huayan profile | `huayan-implementation-profile.md` | canonical | Huayan-specific adaptation of the Core. |
| Tool adapter policy | `tool-adapter-policy.md` | canonical | Boundaries for OpenSpec, OpenCode, Oh-My-OpenAgent, Superpowers, MCP, hooks, and other tools. |
| Tool adapter registry | `tool-adapter-registry.md` | canonical-draft | Current concrete tool-to-Core-node registrations and guardrails. |
| Tool adapter operation playbook | `tool-adapter-operation-playbook.md` | canonical-draft | Task-type-to-adapter selection rules, including CodeGraph candidate handling. |
| Handoff index | `agent-handoff-index.md` | canonical | First-session initialization and handoff path. Must inherit Core/Profile/Adapter. |
| Compressed context | `huayan-agent-context-pack.md` | canonical-support | Daily compact context pack for Agents. Must follow Core/Profile/Adapter. |
| New chat handoff | `new-chat-handoff.md` | canonical-support | Current project state handoff. Must not override GitHub or AGENTS.md. |

There is no canonical file named `docs/05-ai-project-os/ai-project-os.md` on `main`. Do not reference it as the execution rule body.

---

## 3. Core / Profile / Adapter Contract

| Contract | Meaning |
|---|---|
| Core first | Define Work Item, Spec, Plan, Change, Validation, Review, Gate, Record before choosing any tool. |
| Profile second | Bind the Core to Huayan product direction, repository facts, technology stack, workflow, and Owner Gate. |
| Adapter policy third | Define which kinds of tools may attach and under what constraints. |
| Adapter registry fourth | Register concrete tools against Core nodes, output locations, gates, and fallback plans. |
| Adapter playbook fifth | Explain which adapter to select for each task type and what outputs must be written back. |
| Execution last | Worker profiles, skills, runtime commands, and PR workflow execute the system but do not define it. |

A tool can implement a node. A tool cannot own the node.

---

## 4. Support Protocol Documents

These files remain useful, but their status is below Core/Profile/Adapter. Only read them when the task touches their scope.

| Scope | Files | Use when |
|---|---|---|
| Development standard | `ai-development-standard.md`, `ai-development-standard-traceability.md` | Coding, PR, validation, traceability, or delivery work. |
| Batch work and review | `batch-pipeline-self-review-protocol.md` | Multi-file or batch PR work. |
| Atomic task / branch lifecycle | `atomic-task-local-validation-branch-cleanup.md`, `worker-local-branch-hygiene.md` | Branch, validation, or cleanup workflow. |
| Token and label governance | `ai-token-cost-control.md`, `issue-token-budget-and-label-governance.md` | Task decomposition, token budget, or Issue label governance. |
| Owner Gate / coordination | `po-worker-coordination-hard-gate.md`, `owner-gate-wecom-notify.md` | Owner Gate, PO-worker boundary, or notification flow. |
| Governance / RFC | `governance.md`, `rfc-process.md` | Governance changes, proposals, or process changes. |
| Automation | `ai-engineering-automation.md` | CI, workflow, local runner, or automation design. |
| Conversation records | `role-conversation-record-policy.md` | Role handoff and conversation record governance. |

---

## 5. Worker Profiles

`worker-profiles/` is a runtime/role adaptation layer. It is not the governance core.

Current files include:

- `worker-profiles/base-worker-profile.md`
- `worker-profiles/po-agent-profile.md`
- `worker-profiles/opencode-worker-profile.md`
- `worker-profiles/codex-worker-profile.md`
- `worker-profiles/deepseek-tui-worker-profile.md`

Worker Profiles must not override `AGENTS.md`, Core, Huayan Profile, Tool Adapter Policy, Tool Adapter Registry, or Tool Adapter Operation Playbook.

---

## 6. Anti-Drift Rules

- Do not add a second project root entry such as `.ai-project`.
- Do not introduce a tool directory as the canonical source of governance.
- Do not treat OpenSpec, OpenCode, OMO, Superpowers, CodeGraph, MCP, hooks, or any tool output as the system itself.
- Do not bypass GitHub Issue / PR as the current Huayan fact source.
- Do not bypass Owner Gate for product direction, architecture direction, security boundary, licensing, external tool activation, MCP, credentials, or webhook changes.
- Do not move Huayan away from Qt/QML/C++/CMake or Runtime First through AI tooling changes.

---

## 7. Minimal Mental Model

```text
AGENTS.md
  ↓
AI Project OS Directory Index
  ↓
AI Project OS Core
  ↓
Huayan Implementation Profile
  ↓
Tool Adapter Policy
  ↓
Tool Adapter Registry
  ↓
Tool Adapter Operation Playbook
  ↓
Handoff Index / Worker Profiles / Skills / Support Protocols
  ↓
GitHub Issue / PR execution
```

The goal is not to collect more tools. The goal is to make Huayan AI collaboration stable, auditable, reusable, and always serving the project objectives.
