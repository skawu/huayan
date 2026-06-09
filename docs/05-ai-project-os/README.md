# Huayan AI Project OS Directory Index

> Status: canonical
> Language: CN-first
> Maintainer: Project Owner
<<<<<<< HEAD
<<<<<<< HEAD
<<<<<<< HEAD
> Last updated: 2026-05-29
> Issue: #622, #624
=======
> Last updated: 2026-06-01
<<<<<<< HEAD
> Issue: #622, #624, #632, #634, #638, #640
>>>>>>> origin/docs/local-ai-tooling-onboarding
=======
> Issue: #622, #624, #632, #634, #638
>>>>>>> origin/docs/standard-cpp-backend-architecture
=======
> Last updated: 2026-06-01
> Issue: #622, #624, #632, #634
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
> Last updated: 2026-05-30
> Issue: #622, #624, #632
>>>>>>> origin/docs/tool-adapter-registry-3

This directory is the governance layer for Huayan AI-assisted engineering.
It must not become a dumping ground for every tool note, chat summary, worker habit, or third-party practice.

The governing principle is:

```text
先抽象制度，再挂工具适配器。
Core defines the tool-agnostic governance system.
Huayan Profile adapts that system to Huayan.
<<<<<<< HEAD
<<<<<<< HEAD
<<<<<<< HEAD
Tool Adapter Policy attaches concrete tools to system nodes.
=======
=======
>>>>>>> origin/docs/standard-cpp-backend-architecture
Standard C++ Backend Architecture defines backend/service layering for Huayan.
Tool Adapter Policy defines adapter boundaries.
Tool Adapter Registry attaches concrete tools to Core nodes.
Tool Adapter Operation Playbook explains how agents select adapters in real tasks.
<<<<<<< HEAD
Local AI Tooling Quickstart explains how developers deploy local tools and start self-initializing agents.
>>>>>>> origin/docs/local-ai-tooling-onboarding
=======
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
Tool Adapter Policy defines adapter boundaries.
Tool Adapter Registry attaches concrete tools to Core nodes.
>>>>>>> origin/docs/tool-adapter-registry-3
```

`AGENTS.md` is the only root entry for AI Agents. This directory is the detailed governance map behind that root entry.

---

## 1. Mandatory read order

A new Agent that enters Huayan must read in this order:

1. `AGENTS.md`
2. `.agents/README.md`
3. `.agents/rules/`
4. `docs/05-ai-project-os/README.md` or `docs/05-ai-project-os/README_CN.md`
5. `docs/05-ai-project-os/ai-project-os-core.md`
6. `docs/05-ai-project-os/huayan-implementation-profile.md`
<<<<<<< HEAD
7. `docs/05-ai-project-os/tool-adapter-policy.md`
<<<<<<< HEAD
<<<<<<< HEAD
8. `docs/05-ai-project-os/agent-handoff-index.md`
9. Current GitHub Issue or PR
=======
7. `docs/05-ai-project-os/standard-cpp-backend-architecture.md`
8. `docs/05-ai-project-os/tool-adapter-policy.md`
9. `docs/05-ai-project-os/tool-adapter-registry.md`
10. `docs/05-ai-project-os/tool-adapter-operation-playbook.md`
11. `docs/05-ai-project-os/agent-handoff-index.md`
12. Current GitHub Issue or PR
>>>>>>> origin/docs/local-ai-tooling-onboarding
=======
8. `docs/05-ai-project-os/tool-adapter-registry.md`
9. `docs/05-ai-project-os/tool-adapter-operation-playbook.md`
10. `docs/05-ai-project-os/agent-handoff-index.md`
11. Current GitHub Issue or PR
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
8. `docs/05-ai-project-os/tool-adapter-registry.md`
9. `docs/05-ai-project-os/agent-handoff-index.md`
10. Current GitHub Issue or PR
>>>>>>> origin/docs/tool-adapter-registry-3

For local developer onboarding and AI tool installation, read `docs/05-ai-project-os/local-ai-tooling-quickstart.md` first, then return to this mandatory Agent read order.
For L / XL tasks, also read the relevant support protocol documents listed below.
For tasks involving standard C++ backend business, domain model, Runtime core, protocol adapter, data source, ProjectDocument deep model, or CMake module boundary, also read `docs/05-ai-project-os/standard-cpp-backend-architecture.md`.

---

## 2. Canonical document layers

| Layer | File | Status | Responsibility |
|---|---|---|---|
| Root entry | `AGENTS.md` | canonical | The only root entry for AI Agents. No `.ai-project` or second root entry is allowed. |
| Directory index | `docs/05-ai-project-os/README.md` / `README_CN.md` | canonical | Directory map, read order, document status, and cleanup policy. |
| Local AI tooling quickstart | `local-ai-tooling-quickstart.md` | canonical-draft | Developer-facing local AI tool installation, Agent self-initialization prompt, and safe start workflow. |
| Core | `ai-project-os-core.md` | canonical | Tool-agnostic, platform-agnostic, language-agnostic governance system. |
| Huayan profile | `huayan-implementation-profile.md` | canonical | Huayan-specific adaptation of the Core. |
<<<<<<< HEAD
<<<<<<< HEAD
| Tool adapter | `tool-adapter-policy.md` | canonical | Boundaries for OpenSpec, OpenCode, Oh-My-OpenAgent, Superpowers, MCP, hooks, and other tools. |
=======
| Standard C++ backend architecture | `standard-cpp-backend-architecture.md` | canonical-draft | Standard C++ backend/service layering, QML boundary, dependency direction, and Runtime/ProjectDocument boundaries. |
| Tool adapter policy | `tool-adapter-policy.md` | canonical | Boundaries for OpenSpec, OpenCode, Oh-My-OpenAgent, Superpowers, MCP, hooks, and other tools. |
| Tool adapter registry | `tool-adapter-registry.md` | canonical-draft | Current concrete tool-to-Core-node registrations and guardrails. |
| Tool adapter operation playbook | `tool-adapter-operation-playbook.md` | canonical-draft | Task-type-to-adapter selection rules, including CodeGraph candidate handling. |
<<<<<<< HEAD
>>>>>>> origin/docs/standard-cpp-backend-architecture
=======
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
| Tool adapter policy | `tool-adapter-policy.md` | canonical | Boundaries for OpenSpec, OpenCode, Oh-My-OpenAgent, Superpowers, MCP, hooks, and other tools. |
| Tool adapter registry | `tool-adapter-registry.md` | canonical-draft | Current concrete tool-to-Core-node registrations and guardrails. |
>>>>>>> origin/docs/tool-adapter-registry-3
| Handoff index | `agent-handoff-index.md` | canonical | First-session initialization and handoff path. Must inherit Core/Profile/Adapter. |
| Compressed context | `huayan-agent-context-pack.md` | canonical-support | Daily compact context pack for Agents. Must follow Core/Profile/Adapter. |
| New chat handoff | `new-chat-handoff.md` | canonical-support | Current project state handoff. Must not override GitHub or AGENTS.md. |

There is no canonical file named `docs/05-ai-project-os/ai-project-os.md` on `main`. Do not reference it as the execution rule body.

---

## 3. Core / Profile / Adapter contract

| Contract | Meaning |
|---|---|
| Core first | Define Work Item, Spec, Plan, Change, Validation, Review, Gate, Record before choosing any tool. |
| Profile second | Bind the Core to Huayan product direction, repository facts, technology stack, workflow, and Owner Gate. |
<<<<<<< HEAD
<<<<<<< HEAD
<<<<<<< HEAD
| Adapter third | Attach tools to Core nodes without letting tools become the governance source. |
=======
=======
>>>>>>> origin/docs/standard-cpp-backend-architecture
| Backend architecture as project constraint | For backend/domain/runtime work, apply Standard C++ backend/service layering before selecting an adapter. |
| Adapter policy third | Define which kinds of tools may attach and under what constraints. |
| Adapter registry fourth | Register concrete tools against Core nodes, output locations, gates, and fallback plans. |
| Adapter playbook fifth | Explain which adapter to select for each task type and what outputs must be written back. |
<<<<<<< HEAD
| Local tooling quickstart | Helps developers install a local tool and trigger Agent self-initialization; it does not define governance. |
>>>>>>> origin/docs/local-ai-tooling-onboarding
=======
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
| Adapter policy third | Define which kinds of tools may attach and under what constraints. |
| Adapter registry fourth | Register concrete tools against Core nodes, output locations, gates, and fallback plans. |
>>>>>>> origin/docs/tool-adapter-registry-3
| Execution last | Worker profiles, skills, runtime commands, and PR workflow execute the system but do not define it. |

A tool can implement a node. A tool cannot own the node.

---

## 4. Support protocol documents

These files remain useful, but they are not higher than Core/Profile/Adapter.
They should be read only when the task touches their scope.

| Scope | Files | Use when |
|---|---|---|
<<<<<<< HEAD
<<<<<<< HEAD
=======
| Local AI tooling onboarding | `local-ai-tooling-quickstart.md` | New developer clones the repository and needs local AI tool installation plus Agent self-initialization. |
| Standard C++ backend architecture | `standard-cpp-backend-architecture.md` | Backend business, domain model, Runtime core, protocol/data source boundary, ProjectDocument deep model, CMake module boundary, or QML business leakage. |
>>>>>>> origin/docs/local-ai-tooling-onboarding
=======
| Standard C++ backend architecture | `standard-cpp-backend-architecture.md` | Backend business, domain model, Runtime core, protocol/data source boundary, ProjectDocument deep model, CMake module boundary, or QML business leakage. |
>>>>>>> origin/docs/standard-cpp-backend-architecture
| Development standard | `ai-development-standard.md`, `ai-development-standard-traceability.md` | Coding, PR, validation, traceability, or delivery work. |
| Batch work and review | `batch-pipeline-self-review-protocol.md` | Multi-file or batch PR work. |
| Atomic task / branch lifecycle | `atomic-task-local-validation-branch-cleanup.md`, `worker-local-branch-hygiene.md` | Branch, validation, or cleanup workflow. |
| Token and label governance | `ai-token-cost-control.md`, `issue-token-budget-and-label-governance.md` | Task decomposition, token budget, or Issue label governance. |
| Owner Gate / coordination | `po-worker-coordination-hard-gate.md`, `owner-gate-wecom-notify.md` | Owner Gate, PO-worker boundary, or notification flow. |
| Governance / RFC | `governance.md`, `rfc-process.md` | Governance changes, proposals, or process changes. |
| Automation | `ai-engineering-automation.md` | CI, workflow, local runner, or automation design. |
| Conversation records | `role-conversation-record-policy.md` | Role handoff and conversation record governance. |

---

## 5. Worker profiles

`worker-profiles/` is a runtime/role adaptation layer. It is not the governance core.

Current files include:

- `worker-profiles/base-worker-profile.md`
- `worker-profiles/po-agent-profile.md`
- `worker-profiles/opencode-worker-profile.md`
- `worker-profiles/codex-worker-profile.md`
- `worker-profiles/deepseek-tui-worker-profile.md`

Rules:

1. Worker profiles may define runtime behavior, command habits, and role boundaries.
<<<<<<< HEAD
<<<<<<< HEAD
<<<<<<< HEAD
2. Worker profiles must not override `AGENTS.md`, Core, Huayan Profile, or Tool Adapter Policy.
=======
2. Worker profiles must not override `AGENTS.md`, Core, Huayan Profile, Standard C++ Backend Architecture, Tool Adapter Policy, Tool Adapter Registry, or Tool Adapter Operation Playbook.
>>>>>>> origin/docs/standard-cpp-backend-architecture
=======
2. Worker profiles must not override `AGENTS.md`, Core, Huayan Profile, Tool Adapter Policy, Tool Adapter Registry, or Tool Adapter Operation Playbook.
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
2. Worker profiles must not override `AGENTS.md`, Core, Huayan Profile, Tool Adapter Policy, or Tool Adapter Registry.
>>>>>>> origin/docs/tool-adapter-registry-3
3. Tool-specific profiles are compatibility/adaptation layers only.
4. Any new worker profile must state which Core/Profile rules it inherits and which Tool Adapter it uses.

---

## 6. Skills and external tool references

`skills/` documents are evaluation and governance notes. Repo-discoverable shared skills live under `.agents/skills/`.

<<<<<<< HEAD
<<<<<<< HEAD
External references such as OpenCode, OpenSpec, Oh-My-OpenAgent / OMO, Superpowers, Context7, grep_app, websearch, hooks, or MCP may be studied, but must enter Huayan only through `tool-adapter-policy.md`.
=======
External references such as OpenCode, OpenSpec, Oh-My-OpenAgent / OMO, Superpowers, Context7, grep_app, websearch, CodeGraph, hooks, or MCP may be studied, but must enter Huayan only through `tool-adapter-policy.md`, `tool-adapter-registry.md`, and `tool-adapter-operation-playbook.md`.
>>>>>>> origin/docs/tool-adapter-playbook-codegraph
=======
External references such as OpenCode, OpenSpec, Oh-My-OpenAgent / OMO, Superpowers, Context7, grep_app, websearch, hooks, or MCP may be studied, but must enter Huayan only through `tool-adapter-policy.md` and `tool-adapter-registry.md`.
>>>>>>> origin/docs/tool-adapter-registry-3

Default policy:

| Capability | Default decision |
|---|---|
| OpenSpec-style spec workflow | Allowed as controlled adapter when linked to Issue/PR. |
| OpenCode execution runtime | Allowed as execution adapter, not as source of truth. |
| Oh-My-OpenAgent planning/execution modes | Evaluation allowed; high-autonomy modes require Owner Gate. |
| CodeGraph / code graph providers | Candidate evaluation only; not enabled by default. |
| Superpowers-style skills | Reference allowed; import requires license/supply-chain/quality review. |
| Ultrawork / endless repair loops / ralph-loop-like automation | Not allowed by default; Owner Gate required. |
| MCP / websearch / context providers / hooks | Not allowed by default; Owner Gate required. |
| Auto-generated nested AGENTS files | Not allowed by default. `AGENTS.md` remains the only root entry. |

---

## 7. Cleanup policy

Identified governance residue must be fixed in the active task that finds it when it affects current canonical paths, live handoff paths, or completion auditability.

Do not leave known active-path problems as empty future work. A separate Atomic Task is allowed only when the candidate is historical, non-canonical, safely disconnected from current execution, and moving it could break traceability links.

A document becomes a cleanup candidate when one of these is true:

1. It duplicates Core/Profile/Adapter without adding a scoped rule.
2. It references nonexistent canonical files.
3. It describes a tool-specific workflow as if it were the project governance system.
4. It contains historical state that should be in an audit or record.
5. It conflicts with `AGENTS.md` or `.agents/`.

For active-path documents, cleanup is not optional: fix, archive, or explicitly mark as historical in the same PR that closes the task.

---

## 8. Anti-drift rules

- Do not add a second project root entry such as `.ai-project`.
- Do not introduce a tool directory as the canonical source of governance.
- Do not treat OpenSpec, OpenCode, OMO, Superpowers, CodeGraph, MCP, hooks, or any tool output as the system itself.
- Do not bypass GitHub Issue / PR as the current Huayan fact source.
- Do not bypass Owner Gate for product direction, architecture direction, security boundary, licensing, external tool activation, MCP, credentials, or webhook changes.
- Do not move Huayan away from Qt/QML + Standard C++ backend/runtime + CMake or Runtime First through AI tooling changes.
- Do not push backend business logic into QML / UI glue or temporary scripts.

---

## 9. Minimal mental model

```text
README / README_CN
  ↓
Local AI Tooling Quickstart
  ↓
AGENTS.md
  ↓
AI Project OS Directory Index
  ↓
AI Project OS Core
  ↓
Huayan Implementation Profile
  ↓
Standard C++ Backend Architecture
  ↓
Tool Adapter Policy
  ↓
<<<<<<< HEAD
Tool Adapter Operation Playbook
=======
Tool Adapter Registry
>>>>>>> origin/docs/tool-adapter-registry-3
  ↓
Handoff Index / Worker Profiles / Skills / Support Protocols
  ↓
GitHub Issue / PR execution
```

The goal is not to collect more tools. The goal is to make Huayan AI collaboration stable, auditable, reusable, and aligned with the product direction.
