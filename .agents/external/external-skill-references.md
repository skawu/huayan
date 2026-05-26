# External Skill & Plugin Evaluation

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-26

## Policy

- External Skills and Plugins require **Owner Gate** before use.
- Workers may not add external tools to default project configuration.
- No external content is copied or installed by this evaluation.

---

## Evaluations

### 1. superpowers (`obra/superpowers`)

| Dimension | Assessment |
|-----------|------------|
| License | MIT — compatible |
| Security | Skills execute file/git/shell operations. No sandbox isolation. Subagent spawning risk. |
| Supply chain | Well-maintained (206k stars). |
| Data flow | Local-only. No telemetry. |
| Huayan fit | High — methodology applicable. |
| Owner Gate | **Allowed as methodology reference only.** Localize patterns into `.agents/skills/`. No external dependency. |

### 2. @fro.bot/systematic (`marcusrbrown/systematic`)

| Dimension | Assessment |
|-----------|------------|
| License | MIT — compatible |
| Security | Plugin injects system prompts. Supply chain risk if npm compromised. |
| Supply chain | Small community (22 stars). |
| Data flow | Local configuration. No exfiltration. |
| Huayan fit | Medium — structured workflows useful for team standardization. |
| Owner Gate | **Pilot evaluation only.** Not default config. |

### 3. UI/UX Pro Max Skill (`nextlevelbuilder/ui-ux-pro-max-skill`)

| Dimension | Assessment |
|-----------|------------|
| License | MIT — compatible |
| Security | CLI requires npm install. Generates UI code, does not execute it. |
| Supply chain | Large community (82k stars). |
| Data flow | Local skill files. Network only on install. |
| Huayan fit | Medium — targets React/Tailwind/HTML, not Qt/QML. Design patterns useful conceptually. |
| Owner Gate | **Allow localized adaptation only.** Extract design patterns, do not depend on external tool. |

### 4. @tarquinen/opencode-dcp (`Opencode-DCP/opencode-dynamic-context-pruning`)

| Dimension | Assessment |
|-----------|------------|
| License | **AGPL-3.0** — copyleft, requires legal review. |
| Security | Reads full conversation history. No exfiltration, but memory-resident access to all session data. |
| Supply chain | Moderate (3k stars). |
| Data flow | All processing local. |
| Huayan fit | High functionally — token optimization universally useful. |
| Owner Gate | **Blocked.** AGPL-3.0 requires legal review before any use. |

### 5. opencode-supermemory (`supermemoryai/opencode-supermemory`)

| Dimension | Assessment |
|-----------|------------|
| License | **None declared** — all rights reserved. |
| Security | **Critical:** requires API key. Sends code context to cloud service. |
| Supply chain | Moderate (1.2k stars). Cloud dependency. |
| Data flow | **Cloud.** Data sent to supermemory.ai. Privacy boundary is `<private>` tag convention. |
| Huayan fit | Low — cloud dependency unacceptable for industrial platform. |
| Owner Gate | **Rejected.** No LICENSE + cloud data exfiltration = blocked. |

### 6. oh-my-openagent (`code-yeongyu/oh-my-openagent`)

| Dimension | Assessment |
|-----------|------------|
| License | **NOASSERTION** — no standard license. Legal risk. |
| Security | **High risk.** Spawns 11 subagents. Anonymous telemetry (PostHog) enabled by default. |
| Supply chain | Very large (59k stars). Most popular OpenCode plugin. |
| Data flow | Telemetry by default. Subagent orchestration local. |
| Huayan fit | Conditionally high — multi-agent architecture maps to complex workflows. |
| Owner Gate | **Blocked.** Requires license clarification + security audit + telemetry opt-in process. |

---

## Summary

| Tool | License | Huayan fit | Gate status |
|------|---------|------------|-------------|
| superpowers | MIT | High | Allowed as methodology reference |
| systematic | MIT | Medium | Pilot evaluation only |
| UI/UX Pro Max | MIT | Medium | Localized adaptation only |
| opencode-dcp | AGPL-3.0 | High (func) | Blocked: copyleft |
| opencode-supermemory | None | Low | Rejected |
| oh-my-openagent | NOASSERTION | Conditional | Blocked: license + telemetry |
