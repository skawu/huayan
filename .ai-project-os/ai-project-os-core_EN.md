# AI Project OS Core

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: ai-project-os-core.md

This document defines the tool-agnostic AI Project OS core that can be migrated to other projects. It is not bound to Huayan, GitHub, OpenSpec, OpenCode, Oh-My-OpenAgent, Qt, C++, or any single development language.

Huayan is the first high-confidence industrial software reference project for this core, but it is not the core itself.

---

## 1. Core Principles

1. Governance above tools.
2. Tools are only adapters, not fact sources.
3. Tasks must have an entry point, specification, plan, change, validation, review, gate, and record.
4. AI may execute, organize, review, and flag risks, but it must not replace human judgment on product direction, architecture boundaries, security boundaries, and final acceptance gates.
5. Generic processes must be implementable across different code hosting platforms, task systems, CI systems, language stacks, and Agent Runtimes.

---

## 2. Generic Object Model

| Object | Role | Common Implementations |
|---|---|---|
| Constitution | Project charter, defines non-negotiable boundaries | `AGENTS.md`, project charter, governance specifications |
| Work Item | Work entry point, describes task, boundaries, and status | GitHub Issue, GitLab Issue, Jira, Zentao, TAPD, Feishu Task |
| Spec | Specification, describes why, what, what not, and how to accept | OpenSpec, Markdown specification, requirements document |
| Plan | Execution plan, describes steps, involved files, risks, and validation | Prometheus plan, OpenCode plan, plain Markdown plan |
| Change | Change vehicle, carries code or document modifications | PR, MR, Patch, change order |
| Validation | Validation evidence, proves that the change has been checked | Local tests, CI, manual checklist, smoke records |
| Review | Review conclusion, checks scope, quality, security, and compliance | PR review, AI review, human review |
| Gate | Decision point, prevents AI from overstepping authority | Owner Gate, Architecture Gate, Security Gate, Release Gate |
| Record | Process and result recording | Decision records, acceptance records, release records, incident records, retrospectives |

---

## 3. Generic Process

```text
Work Item
  -> Spec
  -> Planning Agent
  -> Decision Gate
  -> Execution Agent
  -> Change Request
  -> Validation
  -> Review
  -> Integration
  -> Record
```

Each node in this process can be implemented by different tools, but the node responsibilities cannot be omitted.

---

## 4. Permission Model

| Permission | Allowed | Denied |
|---|---|---|
| Read | Read repository, tasks, documents, logs | Modify files or metadata |
| Plan | Generate plans, risks, and validation schemes | Direct code modification |
| Doc | Modify documents, specifications, templates | Modify business code |
| Patch | Modify code or configuration and submit change request | Directly merge to mainline |
| Command | Run build, test, and inspection commands | Read or commit secrets |
| Release | Execute release actions | Unauthorized release |
| Admin | Manage permissions, secrets, platform configuration | Must not be granted to AI by default |

By default, AI Agents should not have Release or Admin permissions.

---

## 5. Gate Types

The following gates are part of the generic governance system. Specific projects may merge or split them based on risk level:

- Product Gate: Changes in product positioning, target users, or version goals.
- Architecture Gate: Changes in architecture boundaries, core models, or major technical routes.
- Security Gate: Changes in secrets, credentials, network permissions, or security policies.
- License Gate: Risks from dependencies, assets, licenses, or commercial licensing.
- Data Gate: User data, customer data, production data, or privacy boundaries.
- Release Gate: Version releases, deliverables, or external commitments.
- Cost Gate: Large-scale multi-agent, high-cost model, or over-budget execution.

---

## 6. Context Budget

The generic governance system must control context cost:

1. Work Item stays short: only entry point, scope, out-of-scope, status, and associated Spec.
2. Spec holds complete requirements and acceptance criteria; do not stuff all chat history into the task entry.
3. Plan holds the current execution plan; do not repeat the full Spec.
4. Change Request holds change results and validation evidence; do not repeat long requirements.
5. Record holds key decisions and retrospectives; do not replace current fact sources.

Recommended principle: Entry point is short, specification is accurate, plan is actionable, record is auditable.

---

## 7. Tool Replaceability Principle

| Abstract Node | Example Tools |
|---|---|
| Work Item | GitHub Issue, GitLab Issue, Jira, Zentao, TAPD, Feishu Task |
| Spec | OpenSpec, Markdown, Confluence, Feishu Document |
| Plan | Prometheus, OpenCode plan, Codex plan, Claude plan, handwritten plan |
| Execution | OpenCode, Codex, Claude Code, Cursor, DeepSeek TUI, Trae |
| Review | Oh-My-OpenAgent, PR Review Bot, human Review, Checklist |
| Validation | GitHub Actions, GitLab CI, Jenkins, local scripts, manual acceptance |
| Record | PR description, decision log, release record, audit report |

When replacing tools, only the implementation method may be replaced, not the governance node.

---

## 8. Anti-patterns

The following must not be treated as generic governance:

- The mode name of a particular plugin.
- The Issue / PR implementation of a particular platform.
- The output format of a particular Agent Runtime.
- A long message in a single chat.
- A plan or log auto-generated by a tool without review.
- The language stack or directory structure of a particular project.

---

## 9. Relationship with Huayan

Huayan inherits this Core and binds the current fact sources, technology stack, tool chain, Owner Gate, and validation methods through `huayan-implementation-profile.md`.

When other projects reuse this, they should retain the Core's object model and Gate philosophy, then write their own Implementation Profile.
