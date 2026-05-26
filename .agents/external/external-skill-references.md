# External Skill & Plugin Evaluation

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-26

## Policy

- External Skills and Plugins require **Owner Gate** before use in any Huayan project context.
- Workers may not add external tools to default project configuration.
- No external tool content is vendored, copied, or installed by this evaluation.
- Each entry documents: license, security, supply chain, data flow, default-config impact, Huayan fit, Owner Gate status.

---

## Evaluations

### 1. superpowers (`obra/superpowers`)

| Dimension | Assessment |
|-----------|------------|
| License | MIT — compatible |
| Security | Skills execute file read/write, git ops, shell commands. Plugin system loads SKILL.md from disk. No sandbox isolation. Subagent spawning creates lateral movement risk. |
| Supply chain | Well-maintained (206k stars). Low risk of abandonment. Methodology-oriented (not a dependency). |
| Data flow | Local-only. No telemetry. Subagent output piped back to main agent. |
| Default-config impact | None — used on-demand by agent, not a project default. |
| Huayan fit | **High** — methodology (brainstorming, TDD, systematic debugging, code review) applicable to industrial platform development. |
| Owner Gate | **Allowed as methodology reference only.** Localize selected patterns into `.agents/skills/`. Do not depend on the external repo. |

### 2. `@fro.bot/systematic` (`marcusrbrown/systematic`)

| Dimension | Assessment |
|-----------|------------|
| License | MIT — compatible |
| Security | Plugin injects system prompts — risk of instruction poisoning if npm supply chain compromised. Requires OpenCode plugin permissions. |
| Supply chain | Small community (22 stars). Low adoption = uncertain long-term maintenance. |
| Data flow | Local configuration. CLI tooling runs on host. No external data exfiltration identified. |
| Default-config impact | Could be added to `.opencode/opencode.json` as a plugin — must not be enabled by default. |
| Huayan fit | **Medium** — structured workflows are useful for team standardization. Low risk but low adoption. |
| Owner Gate | **Pilot evaluation only.** Not default config. Evaluate per developer. |

### 3. UI/UX Pro Max Skill (`nextlevelbuilder/ui-ux-pro-max-skill`)

| Dimension | Assessment |
|-----------|------------|
| License | MIT — compatible |
| Security | CLI tool (uipro-cli) requires npm install — supply chain risk. Skill generates UI code but does not execute it. Network calls only during install/update. |
| Supply chain | Large community (82k stars). Well-maintained. |
| Data flow | Local skill files with embedded design data. CLI downloads from GitHub/npm on init. No telemetry reported. |
| Default-config impact | None — skill is on-demand. |
| Huayan fit | **Medium** — Huayan is Qt/QML industrial platform, not web frontend. This skill targets React/Tailwind/HTML. Design methodology (161 patterns, accessibility) is useful conceptually, but stack-specific code generation is wasted. |
| Owner Gate | **Allow localized adaptation only.** Extract design patterns into `.agents/skills/huayan-ui-design`. Do not depend on external tool for code generation. |

### 4. `@tarquinen/opencode-dcp` (`Opencode-DCP/opencode-dynamic-context-pruning`)

| Dimension | Assessment |
|-----------|------------|
| License | **AGPL-3.0** — copyleft. Requires compliance review if used in Huayan workflow. |
| Security | Plugin reads full conversation history (including passwords, keys discussed in chat). No exfiltration, but memory-resident access to all session data. |
| Supply chain | Moderate community (3k stars). Actively maintained. |
| Data flow | All processing local — compresses message history with LLM summarization via configured provider. No separate data egress. |
| Default-config impact | Would be added to `.opencode/opencode.json` — must not be enabled by default without Owner Gate. |
| Huayan fit | **High (functionally)** — token optimization is universally useful for long Huayan development sessions. **Blocker:** AGPL-3.0 license requires legal review. |
| Owner Gate | **Not approved.** AGPL-3.0 copyleft requires legal review before any use. Re-evaluate after Owner and legal sign-off. |

### 5. opencode-supermemory (`supermemoryai/opencode-supermemory`)

| Dimension | Assessment |
|-----------|------------|
| License | **None declared (no LICENSE file)** — effectively all rights reserved. Legal ambiguity for corporate use. |
| Security | **Critical:** requires `SUPERMEMORY_API_KEY`. Sends code context, user preferences, project knowledge to supermemory.ai cloud service. Data leaves the machine. |
| Supply chain | Moderate community (1.2k stars). Relies on cloud service availability. |
| Data flow | **Cloud dependency.** Data sent to supermemory.ai for storage and semantic search. Cross-tool sync shares data across OpenCode, Claude Code, etc. Privacy boundary is a single `<private>` tag convention. |
| Default-config impact | High — would require API key config in project config if enabled. |
| Huayan fit | **Low** — cloud dependency for an industrial platform is unacceptable without Owner Gate. Cannot justify sending Huayan source code to a third-party cloud service. |
| Owner Gate | **Rejected.** No LICENSE file + cloud data exfiltration = blocked. If local memory is needed, evaluate `opencode-mem` (MIT, local-only) as substitute. |

### 6. oh-my-openagent / oh-my-opencode (`code-yeongyu/oh-my-openagent`)

| Dimension | Assessment |
|-----------|------------|
| License | **NOASSERTION** — no standard license declared. Legal risk for corporate use. |
| Security | **High risk.** Spawns 11 specialized subagents with different LLM providers. **Anonymous telemetry (PostHog) enabled by default** — must disable with `OMO_DISABLE_POSTHOG=1`. Each subagent has file system, git, and tool access. Background task execution with tmux. Playwright browser automation included. |
| Supply chain | Very large community (59k stars). Most popular OpenCode plugin. |
| Data flow | Anonymous telemetry sends installation hash to PostHog by default. Subagent orchestration is local. MCP servers may call external APIs per skill configuration. |
| Default-config impact | High — multi-agent architecture would be deeply integrated into workflow. |
| Huayan fit | **Conditionally high** — multi-agent architecture maps well to complex Huayan development. **Blockers:** (1) No declared license. (2) Default telemetry. (3) Requires careful agent permission scoping. |
| Owner Gate | **Not approved.** Requires (a) license clarification, (b) security audit, (c) explicit telemetry opt-in process before any use. Re-evaluate after Owner review. |

---

## Summary

| Tool | License | Stars | Huayan fit | Gate status |
|------|---------|-------|------------|-------------|
| superpowers | MIT | 206k | High | Allowed as methodology reference |
| systematic | MIT | 22 | Medium | Pilot evaluation only |
| UI/UX Pro Max | MIT | 82k | Medium | Localized adaptation only |
| opencode-dcp | AGPL-3.0 | 3k | High (functional) | Blocked: copyleft |
| opencode-supermemory | None | 1.2k | Low | Rejected |
| oh-my-openagent | NOASSERTION | 59k | Conditional | Blocked: license + telemetry |

## Out of Scope

- No install, enablement, vendoring, code change, workflow change, or credential setup.
- No evaluation of tools not listed in this document.
- This document is an evaluation record only; it is not approval for use.
