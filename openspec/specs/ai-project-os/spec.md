---
id: ai-project-os
name: AI Project OS Governance
description: >
  Specifies the AI governance framework for Huayan. Covers the tool-agnostic
  AI Project OS Core, Huayan-specific implementation decisions, tool adapter
  strategy, agent handoff protocol, PO Agent workflow, and Batch Pipeline
  foundational protocols.
change:
  - docs/05-ai-project-os/ai-project-os-core.md
  - docs/05-ai-project-os/huayan-implementation-profile.md
  - docs/05-ai-project-os/tool-adapter-policy.md
  - docs/05-ai-project-os/agent-handoff-index.md
  - docs/05-ai-project-os/batch-pipeline-self-review-protocol.md
  - docs/05-ai-project-os/po-worker-coordination-hard-gate.md
  - AGENTS.md
---

# AI Project OS Governance

## 1. AI Project OS Core
<!-- Core principles from ai-project-os-core.md -->

### 1.1 Purpose
Define a tool-agnostic, platform-agnostic, language-agnostic governance system for AI-assisted engineering. Huayan is the first reference implementation, not the system itself.

### 1.2 Core Principles

| # | Principle | Meaning |
|---|-----------|---------|
| 1 | 制度高于工具 | Governance rules precede any tool, plugin, or Agent Runtime. |
| 2 | 工具只是适配器 | No tool owns a governance node. Tools implement nodes. |
| 3 | 完整任务链 | Every task must have: entry, spec, plan, change, validation, review, gate, record. |
| 4 | AI 不替代人 | AI may execute, organize, review, flag risk. It may not decide product direction, architecture, security, or final acceptance. |
| 5 | 可迁移 | Core rules must work across different hosting platforms, task systems, CI, language stacks, and Agent Runtimes. |

### 1.3 Universal Object Model

| Object | Role | Huayan Implementation |
|--------|------|----------------------|
| Constitution | Project charter, non-negotiable boundaries | AGENTS.md, .agents/README.md, .agents/rules/ |
| Work Item | Task entry with scope, boundaries, status | GitHub Issue / Batch Task Package |
| Spec | Why, what, what not, how to accept | OpenSpec / Markdown / Issue template |
| Plan | Execution steps, files, risks, validation | Prometheus / OpenCode plan / Markdown plan |
| Change | Code or doc change carrier | GitHub PR |
| Validation | Proof that change has been checked | Local build, CTest, smoke, encoding check, CI |
| Review | Review conclusion: scope, quality, safety, compliance | PR review, AI review, manual review |
| Gate | Decision point preventing AI overreach | Owner Gate, Architecture Gate, Security Gate, Release Gate |
| Record | Process and result documentation | Decision log, acceptance record, release record, postmortem |

### 1.4 Universal Flow

```
Work Item -> Spec -> Planning Agent -> Decision Gate -> Execution Agent
  -> Change Request -> Validation -> Review -> Integration -> Record
```

Each node must exist. Tools may implement each node differently, but no node may be omitted.

### 1.5 Permission Model

| Permission | Allowed | Forbidden |
|------------|---------|-----------|
| Read | Read repo, tasks, docs, logs | Modify files or metadata |
| Plan | Generate plans, risks, validation schemes | Directly modify code |
| Doc | Modify docs, specs, templates | Modify business code |
| Patch | Modify code or config, submit change request | Directly merge main |
| Command | Run build, test, check commands | Read or commit secrets |
| Release | Execute release actions | Unauthorized release |
| Admin | Manage permissions, secrets, platform config | Grant to AI by default |

Default: AI Agents must not hold Release or Admin permissions.

### 1.6 Gate Types

| Gate | Trigger |
|------|---------|
| Product Gate | Product positioning, target user, milestone changes |
| Architecture Gate | Architecture boundary, core model, technology route changes |
| Security Gate | Secrets, credentials, network permissions, security policy changes |
| License Gate | Dependencies, assets, licenses, commercial risk |
| Data Gate | User data, customer data, production data, privacy boundaries |
| Release Gate | Version release, deliverables, external commitments |
| Cost Gate | Large multi-agent runs, expensive models, over-budget execution |

### 1.7 Context Budget

| Principle | Rule |
|-----------|------|
| Work Item | Short: entry, scope, out-of-scope, status, linked Spec only |
| Spec | Full requirements and acceptance criteria |
| Plan | Execution plan only, does not repeat full Spec |
| Change Request | Change results and validation evidence only |
| Record | Key decisions and postmortems, not current fact source |

### 1.8 Anti-patterns (Forbidden as Universal Governance)

- A single plugin's pattern name.
- A single platform's Issue/PR implementation.
- A single Agent Runtime's output format.
- Long-form chat content.
  - **Local mode exception**: When a session has no valid GitHub Issue/PR association, chat may carry task body. Scope limited to `.omo/` plans and evidence only. If a PR/Issue is later created, chat content must be written back to GitHub.
- Auto-generated but unreviewed plans or logs.
- A single project's language stack or directory structure.

---

## 2. Huayan Implementation Profile
<!-- Huayan-specific bindings from huayan-implementation-profile.md -->

### 2.1 Purpose
Adapt the universal AI Project OS Core to Huayan's repository, technology stack, toolchain, fact sources, and acceptance rules.

### 2.2 Huayan Current Adapter Table

| Core Object | Huayan Implementation | Notes |
|-------------|----------------------|-------|
| Constitution | AGENTS.md, .agents/README.md, .agents/rules/ | Single AI entry point + rule index |
| Work Item | GitHub Issue / Batch Task Package | Highest task fact source |
| Spec | OpenSpec / Markdown / Issue template | OpenSpec is spec adapter, not the system |
| Plan | Issue write-back / Prometheus / .omo/plans/ | Must be referenced by or written to GitHub |
| Change | GitHub PR | All repo file changes go through PR |
| Validation | Local build, CTest, smoke, encoding check, CI classification | Local validation preferred in private repo phase |
| Review | PR Review, Worker self-review, OMO review | Review does not equal Owner Gate |
| Gate | Owner Gate | Product, architecture, security, release, final acceptance |
| Record | GitHub Issue/PR comments, Actions artifacts, GitHub Release records | Process records do not replace fact sources |

### 2.3 Huayan Technology Mainline

```
Huayan Mainline = Qt/QML engineering UI + Standard C++ backend/domain runtime + CMake build system
```

Key rules:

- Qt 6/QML: engineering UI, interaction, Designer/Runtime shell, industrial visualization, cross-platform desktop.
- Standard C++: backend business, domain model, runtime core, data pipeline, protocol adapters, scheduling, industrial logic, testable services.
- CMake: cross-platform organization, module boundaries, build rules, continuous validation entry.
- Standard C++ backend/domain runtime is a first-class mainline, not QML glue code.
- New backend logic should be testable, reusable, UI-decoupled C++ modules.

### 2.4 Huayan Non-drift Principles (Enforced)

| # | Rule |
|---|------|
| 1 | Huayan is a model-driven industrial application platform, not just a SCADA/HMI project |
| 2 | Qt/QML + Standard C++ + CMake is the fixed tech mainline |
| 3 | Runtime First: Runtime carries final product value |
| 4 | Designer is the engineering model editor, not the sole product value carrier |
| 5 | ProjectDocument is the engineering fact source |
| 6 | Protocol access goes through ProtocolAdapter / DataSourceNode / Runtime data pipeline |
| 7 | QML must NOT directly connect to protocols |
| 8 | Web/React/Vue/Electron must NOT replace Designer or Runtime mainline |
| 9 | Standard C++ backend must NOT be degraded to UI glue or scripted temporary implementation |
| 10 | New backend work follows standard-cpp-backend-architecture.md layering |
| 11 | No GPL-only or Commercial-only risk dependencies |
| 12 | Do NOT delete logs, tests, assertions, or error handling to mask failures |

### 2.5 Huayan Standard Flow

```
GitHub Issue / Batch Task Package
  -> Atomic Task Gate
  -> Spec / OpenSpec change (as needed)
  -> Execution Plan / Prometheus Plan
  -> Owner Gate check
  -> Branch
  -> Change
  -> Local Validation
  -> Pull Request
  -> Review
  -> merged-main
  -> Source Branch Cleanup
  -> Result written back
```

### 2.6 Completion Definition

```
Issue completed = PR merged-main + source branch deleted + result written back
```

All three conditions must be met. Missing any one means not completed.

### 2.7 Ready-for-Merge Bypass Path

When no human PO is available and no pre-authorization exists, the Agent may mark the PR as `ready-for-merge`.

Trigger conditions:
- PR has passed F1-F4 full verification
- Verification evidence has been written back to GitHub
- 24h have elapsed without human PO response

**This path does NOT apply** to PRs involving security fixes or external dependencies.

### 2.8 OpenSpec Boundary in Huayan

OpenSpec is for spec-driven medium-to-large changes:

- New feature closure.
- Clear architecture-impact changes.
- Multi-module design.
- Standard C++ backend, domain model, or runtime core changes.
- Tasks needing Spec/Design/Tasks separation.

OpenSpec does NOT replace: GitHub Issue, Issue templates, AGENTS.md, Owner Gate, or PR validation.

### 2.9 OpenCode / Oh-My-OpenAgent Boundary

| Core Abstraction | OMO Current Adapter |
|------------------|---------------------|
| PO Proxy | Prometheus |
| Execution Agent | Atlas / Sisyphus / controlled Hephaestus |
| Review Agent | Oracle / dedicated reviewer / PR review |
| Cost Gate | token-budget + Owner Gate |

Constraints:

- Prometheus plans must NOT replace GitHub Issue/PR write-back.
- Task must pass Atomic Task Gate or governance authorization before `/start-work`.
- Ultrawork / Hephaestus must NOT default to Runtime, model format, protocol pipeline, release, or dependency changes.
- Team Mode is NOT the default Huayan core code development entry; requires Owner Gate when used.
- `.omo/` plans and run status are tool outputs, not canonical spec sources.
- PO Proxy (Prometheus) authorization: 6-item power list defined in AGENTS.md (approve plan, mark completed, approve PR merge, accept bypass, adjudicate Atomic Task Gate, define priority).

### 2.10 Context Budget Profile for Huayan

| Budget | Read Strategy |
|--------|---------------|
| S | Context Pack + current Issue/PR + target files |
| M | Context Pack + related source/docs + current Issue/PR |
| L | Context Pack + related spec docs + related source + current Issue/PR |
| XL | Full spec + Issue history + related source + Owner Gate |

---

## 3. Tool Adapter Governance
<!-- Boundaries from tool-adapter-policy.md -->

### 3.1 Purpose
Define how tools, plugins, Agent Runtimes, external Skills, and automation services attach to Huayan AI Project OS governance nodes.

Core principle: Tools may enhance execution efficiency but must NOT replace governance, fact sources, Owner Gate, or validation evidence.

### 3.2 Adapter Definition

A tool adapter implements an abstract node from the AI Project OS Core:

| Core Abstraction | Possible Adapters |
|-----------------|-------------------|
| Work Item | GitHub Issue, Jira, ZenTao, TAPD |
| Spec | OpenSpec, Markdown, Confluence |
| PO Proxy | Prometheus, OpenCode plan, Codex plan |
| Execution Agent | OpenCode, Codex, DeepSeek TUI, Trae |
| Code Intelligence | Manual reading, grep, IDE, clangd, CodeGraph (default local adapter) |
| Review Agent | OMO Oracle, manual PR Review, rule scripts |
| Validation | Local scripts, GitHub Actions, Jenkins, manual checklist |
| Record | PR description, Issue comments, decision log, audit report |

Adapters implement nodes. Adapters do NOT own project decision authority.

### 3.3 Adapter Access Rules

Any new tool, plugin, external Skill, MCP service, Webhook, or automation service must meet ALL of these before entering the Huayan default pipeline:

1. Clear purpose.
2. Has a fallback or alternative.
3. Does NOT bypass GitHub Issue/PR/Owner Gate.
4. Does NOT write sensitive config, customer data, or production config.
5. Does NOT change the Qt/QML/C++/CMake tech mainline.
6. Does NOT introduce GPL-only or Commercial-only risk dependencies.
7. Does NOT create a second set of canonical spec sources.
8. High-risk tools require Owner Gate.
9. Registered in tool-adapter-registry.md with adapter node, permission boundary, output location, Owner Gate trigger, and fallback plan.
10. Execution specifics described in tool-adapter-operation-playbook.md or bounded by explicit Issue scope.

### 3.4 Candidate Adapter Rules

Candidate adapters may be evaluated but not enabled by default:

Allowed: record purpose, boundaries, risks, fallback; note applicable Core nodes; note fact source relationship; note Owner Gate triggers; document via standalone Issue/PR pilot.

Not allowed: auto-install; write runtime config; enter default Agent start path; generate mandatory index, cache, or local state; use output as validation evidence or project fact source.

CodeGraph has been adjusted from candidate to default local Code Intelligence/Impact Analysis adapter.

### 3.5 Current Tool Status

| Tool/Directory | Status | Role | Canonical |
|----------------|--------|------|-----------|
| AGENTS.md | Enabled | Single AI entry | Yes |
| .agents/ | Enabled | AI asset directory | Yes |
| .opencode/ | Exists | OpenCode compatibility layer | No |
| openspec/ | Exists | OpenSpec spec adapter layer | No, unless referenced by canonical docs |
| .omo/ | Exists | OMO run status and plan output | No |
| CodeGraph | Default local enabled | Code Intelligence / Impact Analysis | No |
| .codegraph/ | Local generated, not committed | CodeGraph local index and cache | No |
| OpenGraph | Not included | No core R&D purpose | No |

### 3.6 Tool Output Governance

Tool output (agent plans, auto-generated logs, `.omo/` state files, OpenSpec temp changes, auto review summaries, AI task splits, code graph queries, tool evaluation records) must go through:

1. Human or PO Agent review.
2. Written into canonical docs or GitHub Issue/PR.
3. Merged via PR.
4. Explicitly marked as canonical or canonical-draft.

Without the above, tool output is reference or process record only.

### 3.7 Fallback Strategy

| Tool Unavailable | Fallback |
|------------------|----------|
| OpenSpec unavailable | Markdown Spec template |
| OpenCode unavailable | Codex, DeepSeek TUI, Trae, manual patch |
| OMO unavailable | Single Agent + Review Checklist |
| CodeGraph unavailable | Manual reading, grep, IDE, clangd, Qt Creator, normal PR review; note reason |
| GitHub Actions unavailable | Local build, CTest, smoke, manual checklist |
| GitHub unavailable | Temporary Work Item replacement system; write back when restored |
| OpenGraph unavailable | No impact; not in core pipeline |

---

## 4. Agent Handoff Protocol
<!-- From agent-handoff-index.md -->

### 4.1 Purpose
Define the standardized handoff and initialization sequence for any new AI Agent entering the Huayan repository for the first time.

### 4.2 Handoff Flow

```
AGENTS.md -> .agents rules -> AI Project OS README -> Core -> Huayan Profile
  -> Tool Adapter Policy -> GitHub status check -> Init report -> Issue Intake
  -> Atomic Task Gate -> Local validation -> PR -> merged-main
  -> Source branch deletion -> Result write-back
```

### 4.3 Mandatory Read Order for New Agents

| Step | Document | Purpose |
|------|----------|---------|
| 1 | AGENTS.md | Single root entry for all AI Agents |
| 2 | .agents/README.md | AI asset directory index |
| 3 | .agents/rules/ | Domain-specific rules |
| 4 | docs/05-ai-project-os/README.md | AI Project OS directory index |
| 5 | ai-project-os-core.md | Tool-agnostic governance core |
| 6 | huayan-implementation-profile.md | Huayan-specific binding |
| 7 | standard-cpp-backend-architecture.md | C++ backend layering (when applicable) |
| 8 | tool-adapter-policy.md | Tool adapter boundaries |
| 9 | tool-adapter-registry.md | Current tool registrations |
| 10 | tool-adapter-operation-playbook.md | Adapter selection rules |
| 11 | agent-handoff-index.md | This handoff index |
| 12 | Current GitHub Issue or PR | Active task |

### 4.4 Init Confirmation Report

Before any development, the Agent must output:

```
Status: initialized
Read entries: AGENTS.md / .agents / AI Project OS README / Core / Profile / Adapter
Current fact source: GitHub main + current Issue/PR
Role: <role>
Owner Gate status: <required or not>
Next: Issue Intake or wait for pointer
```

### 4.5 Issue Intake and Atomic Task Gate

- Classify each Issue as: Epic / Parent Task / Atomic Task / needs-splitting.
- Only Atomic Tasks may be claimed directly.
- If not Atomic, write back `needs-splitting`. Do NOT guess, expand, or directly develop.

### 4.6 Role Boundaries

| Allowed | Forbidden |
|---------|-----------|
| Read GitHub Issue/PR | Push to main directly |
| Read project docs and code | Auto-close Issues |
| Generate execution plans | Replace Project Owner for product/architecture decisions |
| Modify docs, QML, C++, scripts, workflows | Replace Project Owner for final acceptance |
| Run or interpret local build, test, smoke | Treat chat content as formal task source (except local mode: no valid GitHub Issue/PR, scope limited to `.omo/` plans and evidence) |
| Create PR | Treat tool/plugin/Agent Runtime output as canonical spec source |
| Write back execution/validation/blocked results | |
| Execute branch-cleanup when assigned | |

Note: PO Agent (when explicitly authorized by Project Owner) may execute PR merge, Issue close, and wrap-up operations for governance tasks, with GitHub write-back and completion definition satisfied.

### 4.7 Standard Execution Flow

```
Issue Intake
  -> Atomic Task Gate
  -> Execution Plan
  -> Branch
  -> Change
  -> Local Verify
  -> PR
  -> Review
  -> merged-main
  -> Source Branch Deleted
  -> Result written back
  -> completed
```

---

## 5. PO Agent Workflow
<!-- Derived from po-agent-workflow.md, po-worker-coordination-hard-gate.md -->

### 5.1 Purpose
Define the PO Agent's step-by-step workflow from Issue intake through completion, including preconditions, gates, write-back, and coordination with workers.

### 5.2 Preconditions

Before starting any work:

1. **GitHub state check**: Read all open Issues, check all open PRs, pull latest main.
2. **Agent self-initialization**: Complete the read order (AGENTS.md -> .agents -> Core -> Profile -> Adapter).
3. **Atomic Task Gate**: Issue must be classified as Atomic Task. If Epic or needs-splitting, write back `needs-splitting` and split first.
4. **Owner Gate check**: Does the task involve product direction, architecture change, security boundary, external dependency, MCP/Webhook/credential changes? If yes, block until Owner Gate approval.
5. **Tool readiness**: Branch created from main, build environment ready, validation tools available.

### 5.3 Core Execution Sequence

```
Issue Intake
  -> Atomic Task Gate
  -> Execution Plan (write back to GitHub)
  -> Create branch
  -> Execute changes
  -> Local validation
  -> Create or update PR
  -> Review
  -> Write back validation results
  -> merged-main
  -> Source branch deletion
  -> Result write-back
  -> completed
```

### 5.4 Gates

| Gate | Trigger | Pass Condition | Fail Action | Timeout Action |
|------|---------|----------------|-------------|----------------|
| Atomic Task Gate | Every Issue before development | Issue is Atomic, has clear AC, proper labels | Write back needs-splitting, split subtasks | N/A |
| Owner Gate | Product/architecture/security/license/MCP changes | Project Owner explicitly approves on GitHub | Mark blocked-owner-gate | ≥4h: bypass-with-record (see §5.5) |
| PR Review Gate | Every PR before merge | PR references Issue, in-scope, validated, no unresolved threads | Write back problems, mark rework | N/A |
| Completion Gate | Before marking completed | PR merged-main + source branch deleted + result written back | Fill missing conditions | N/A |

Timeout bypass (bypass-with-record) applies **only** to Owner Gate. It must not be extended to other gates.

PO Proxy (Prometheus) may authorize bypass-with-record for Owner Gate directly, without the 4h waiting period. The bypass risk record format in §5.5 still applies.

### 5.5 Write-back Format

Worker Claim:
```markdown
## Worker Claim
- Issue: #<N>
- Status: claimed
- Plan: <brief execution plan>
```

Execution Result:
```markdown
## Execution Result
- PR: #<N>
- Status: merged-main / ready-for-review / blocked / bypassed-owner-gate
- Summary: <2-3 sentence summary>
- Validation: build passed, tests passed, encoding check passed
- Owner Gate: not required / approved (#<N>) / bypassed-with-record
```

Blocked:
```markdown
## Blocked
- Issue: #<N>
- Reason: <specific reason>
- Action needed: <what needs to happen>
```

Owner Gate Timeout Bypass:
```markdown
## Owner Gate Timeout Bypass
- Issue: #<N>
- Bypass decision: <what Owner Gate items are being bypassed>
- Risk level: high / medium / low
- Risk explanation: <specific risk evaluation>
- Recommendation: await-owner / proceed
```

### 5.6 PO Worker Coordination Chat Format

Worker to PO (max 3 lines):
```
Status: branch-cleanup-done / ready-for-review / blocked / closure-ready
Object: #<Issue> / PR #<N> / Batch ID: <BATCH_ID>
Next: Please review on GitHub
```

PO Agent to Project Owner:
```
Status: <in-progress / ready-for-review / blocked / completed / rework-required / partial / branch-cleanup-required>
Object: #<issue-or-pr> / Batch ID: <BATCH_ID> / <branch-or-scope>
Forward to worker: <GitHub pointer or N/A>
Next: <in progress or waiting for>
```

---

## 6. Batch Pipeline Protocol
<!-- From batch-pipeline-self-review-protocol.md -->

### 6.1 Purpose
Define batch task collaboration between PO Agent and workers, including Batch Task Package format, state machine, claiming rules, self-review requirements, and wrap-up flow.

### 6.2 Batch Trigger Conditions

Use Batch Pipeline when ALL conditions are met:

| Condition | Description |
|-----------|-------------|
| Same phase | All subtasks belong to the same delivery phase |
| No conflicts | Subtasks do not modify the same file (or are serializable) |
| Reviewable | Each subtask has clear acceptance criteria |
| Independent PRs | Code/doc tasks each get their own PR |

Single task: if only one executable item, call it Atomic Task, not Batch Task.

### 6.3 Batch State Machine (10 States)

| State | Meaning | Who Changes |
|-------|---------|-------------|
| draft-planned | Being drafted, not yet ready | Only PO Agent |
| ready-for-worker | Claimable | PO Agent -> worker |
| claimed | Claimed by worker | Worker writes back |
| in-progress | Worker executing | Worker |
| ready-for-review | All PRs submitted, review needed | Worker -> PO Agent |
| partial-rework-required | Rework needed | PO Agent |
| partial / rework-required | Same as partial-rework-required | PO Agent |
| closure-ready | All passed, ready to close | Worker writes back |
| completed | All passed and closed | Only PO Agent |
| blocked | Cannot continue | Worker |

Key rules:

- `draft-planned` batches: NOT claimable.
- `completed` may only be written by PO Agent. Worker max is `closure-ready`.
- One batch at a time. Do NOT claim next before current completes.
- Claim by writing back `claimed` to the tracking Issue.
- After claiming, use GitHub Batch Task Package as sole task source. Ignore chat-forwarded task body.
  - **Local mode exception**: When session has no valid GitHub Issue/PR (local planning, prototyping, investigation), chat may carry task body. Scope limited to `.omo/` plans and evidence. Must write back to GitHub if a PR/Issue is later created.

### 6.4 Worker Self-review (7 Mandatory Checks)

Each subtask must self-review BEFORE notifying PO Agent:

1. **Scope check**: Change strictly within Batch/Issue scope.
2. **Non-scope check**: No out-of-scope changes made.
3. **PR body check**: PR body has real content: linked Issue, change scope, out-of-scope, validation.
4. **Validation check**: Local validation actually executed.
5. **Diff hygiene check**: No temp outputs, mistaken commits, stale file drift, whitespace issues.
6. **Link/path check** (doc PRs): Links and paths actually exist.
7. **Known risks**: Documented.

Self-review write-back format:
```markdown
## Worker self-review
- Status: passed / failed-then-fixed / blocked
- Scope check:
- Non-scope check:
- PR body check:
- Validation check:
- Diff hygiene check:
- Link/path check:
- Known risks:
```

Problems found during self-review must be fixed before notifying PO Agent.

### 6.5 PR Authenticity and Merge Rules

PR body must contain:
1. Linked Issue: `Refs #<number>`
2. Change scope: which files, what content
3. Out-of-scope: what is NOT done this round
4. Validation: build/test commands and results
5. Source branch cleanup: delete after merge
6. Non-conflicting batch work conclusion (for batch tasks)
7. Atomic Task Gate conclusion
8. Owner Review Gate judgment

PR body must be updated via `gh pr edit` or `gh api`, not via comments.

Merge conditions:

- Scope is clear, no unrelated module expansion.
- Out-of-scope is not violated.
- All review threads resolved.
- Local validation passed (or explicit blocked/skip reason documented).

### 6.6 Batch Wrap-up Flow

```
1. Worker completes all Phases in Execution Order
2. Worker executes self-review on each subtask, fixes issues
3. Worker writes back batch status = ready-for-review
4. PO Agent / PO Proxy reviews each PR
5. If rework needed: worker fixes, writes back status
6. PO Agent / PO Proxy confirms all PRs merged + source branches deleted
7. Worker writes back batch status = closure-ready
8. PO Agent / PO Proxy confirms, writes back batch status = completed
```
