# Huayan AI Project OS Directory Index

> Status: canonical
> Language: CN-first
> Maintainer: Project Owner
> Last updated: 2026-05-29
<<<<<<< HEAD
> Issue: #622, #624
=======
> Issue: #622
>>>>>>> origin/docs/ai-os-index-622

This directory is the governance layer for Huayan AI-assisted engineering.
It must not become a dumping ground for every tool note, chat summary, worker habit, or third-party practice.

The governing principle is:

```text
制度先行，工具后挂。
Core defines the system.
Huayan Profile adapts the system.
Tool Adapter Policy controls tools.
```

`AGENTS.md` is the only root entry for AI Agents. This directory is the detailed governance map behind that entry.

---

## 1. Mandatory read order

A new Agent that enters Huayan must read in this order:

1. `AGENTS.md`
2. `.agents/README.md`
3. `.agents/rules/`
<<<<<<< HEAD
4. `docs/05-ai-project-os/README.md` or `docs/05-ai-project-os/README_CN.md`
5. `docs/05-ai-project-os/agent-handoff-index.md`
6. `docs/05-ai-project-os/ai-project-os-core.md`
7. `docs/05-ai-project-os/huayan-implementation-profile.md`
8. `docs/05-ai-project-os/tool-adapter-policy.md`
9. Current GitHub Issue or PR
=======
4. `docs/05-ai-project-os/agent-handoff-index.md`
5. `docs/05-ai-project-os/ai-project-os-core.md`
6. `docs/05-ai-project-os/huayan-implementation-profile.md`
7. `docs/05-ai-project-os/tool-adapter-policy.md`
8. Current GitHub Issue or PR
>>>>>>> origin/docs/ai-os-index-622

For L / XL tasks, also read the relevant support protocol documents listed below.

---

## 2. Canonical document layers

| Layer | File | Status | Responsibility |
|---|---|---|---|
| Root entry | `AGENTS.md` | canonical | The only root entry for AI Agents. No `.ai-project` or second root entry is allowed. |
| Directory index | `docs/05-ai-project-os/README.md` / `README_CN.md` | canonical | Directory map, read order, document status, and cleanup policy. |
| Handoff index | `agent-handoff-index.md` | canonical | First-session initialization and handoff path. |
| Core | `ai-project-os-core.md` | canonical | Tool-agnostic, platform-agnostic, language-agnostic AI Project OS concepts. |
| Huayan profile | `huayan-implementation-profile.md` | canonical | Huayan-specific adaptation of the Core. |
| Tool adapter | `tool-adapter-policy.md` | canonical | Boundaries for OpenSpec, OpenCode, Oh-My-OpenAgent, Superpowers, MCP, hooks, and other tools. |
| Compressed context | `huayan-agent-context-pack.md` | canonical-support | Daily compact context pack for Agents. Must follow Core/Profile/Adapter. |
| New chat handoff | `new-chat-handoff.md` | canonical-support | Current project state handoff. Must not override GitHub or AGENTS.md. |

There is no canonical file named `docs/05-ai-project-os/ai-project-os.md` on `main`. Do not reference it as the execution rule body.

---

## 3. Support protocol documents

These files remain useful, but they are not higher than Core/Profile/Adapter.
They should be read only when the task touches their scope.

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

## 4. Worker profiles

`worker-profiles/` is a runtime/role adaptation layer. It is not the governance core.

Current files include:

- `worker-profiles/base-worker-profile.md`
- `worker-profiles/po-agent-profile.md`
- `worker-profiles/opencode-worker-profile.md`
- `worker-profiles/codex-worker-profile.md`
- `worker-profiles/deepseek-tui-worker-profile.md`

Rules:

1. Worker profiles may define runtime behavior, command habits, and role boundaries.
2. Worker profiles must not override `AGENTS.md`, Core, Huayan Profile, or Tool Adapter Policy.
3. Tool-specific profiles are compatibility/adaptation layers only.
4. Any new worker profile must state which Core/Profile rules it inherits.

---

## 5. Skills and external tool references

`skills/` documents are evaluation and governance notes. Repo-discoverable shared skills live under `.agents/skills/`.

External references such as OpenCode, OpenSpec, Oh-My-OpenAgent / OMO, Superpowers, Context7, grep_app, websearch, hooks, or MCP may be studied, but must enter Huayan only through `tool-adapter-policy.md`.

Default policy:

| Capability | Default decision |
|---|---|
| OpenSpec-style spec workflow | Allowed as controlled adapter when linked to Issue/PR. |
| OpenCode execution runtime | Allowed as execution adapter, not as source of truth. |
| Oh-My-OpenAgent planning/execution modes | Evaluation allowed; high-autonomy modes require Owner Gate. |
| Superpowers-style skills | Reference allowed; import requires license/supply-chain/quality review. |
| Ultrawork / endless repair loops / ralph-loop-like automation | Not allowed by default; Owner Gate required. |
| MCP / websearch / context providers / hooks | Not allowed by default; Owner Gate required. |
| Auto-generated nested AGENTS files | Not allowed by default. `AGENTS.md` remains the only root entry. |

---

<<<<<<< HEAD
## 6. Cleanup policy

Identified governance residue must be fixed in the active task that finds it when it affects current canonical paths, live handoff paths, or completion auditability.

Do not leave known active-path problems as empty future work. A separate Atomic Task is allowed only when the candidate is historical, non-canonical, safely disconnected from current execution, and moving it could break traceability links.

A document becomes a cleanup candidate when one of these is true:
=======
## 6. Archive candidates and cleanup policy

Do not delete or move documents only because they are old. Some files are linked from Issues, PRs, audits, or handoff records.

A document becomes an archive candidate when one of these is true:
>>>>>>> origin/docs/ai-os-index-622

1. It duplicates Core/Profile/Adapter without adding a scoped rule.
2. It references nonexistent canonical files.
3. It describes a tool-specific workflow as if it were the project governance system.
4. It contains historical state that should be in an audit or record.
5. It conflicts with `AGENTS.md` or `.agents/`.

<<<<<<< HEAD
For active-path documents, cleanup is not optional: fix, archive, or explicitly mark as historical in the same PR that closes the task.
=======
Archive work must be a separate Atomic Task. This PR only establishes the directory map and status model.
>>>>>>> origin/docs/ai-os-index-622

---

## 7. Anti-drift rules

- Do not add a second project root entry such as `.ai-project`.
- Do not introduce a tool directory as the canonical source of governance.
- Do not treat OpenSpec, OpenCode, OMO, Superpowers, MCP, hooks, or any tool output as the system itself.
- Do not bypass GitHub Issue / PR as the current Huayan fact source.
- Do not bypass Owner Gate for product direction, architecture direction, security boundary, licensing, external tool activation, MCP, credentials, or webhook changes.
- Do not move Huayan away from Qt/QML/C++/CMake or Runtime First through AI tooling changes.

---

## 8. Minimal mental model

```text
AGENTS.md
  ↓
<<<<<<< HEAD
.agents rules
  ↓
AI Project OS Directory Index
  ↓
Agent handoff index
=======
.agent rules and handoff index
>>>>>>> origin/docs/ai-os-index-622
  ↓
AI Project OS Core
  ↓
Huayan Implementation Profile
  ↓
Tool Adapter Policy
  ↓
Worker Profiles / Skills / Support Protocols
  ↓
GitHub Issue / PR execution
```

The goal is not to collect more tools. The goal is to make Huayan AI collaboration stable, auditable, reusable, and aligned with the product direction.
