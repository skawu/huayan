# External Tool License Review

> Status: canonical-draft
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-26

## Purpose

Verify licenses of external Skill and Plugin candidates for Huayan compatibility. Huayan requires permissive licenses (MIT, Apache-2.0, BSD) or explicit Owner Gate for copyleft / proprietary.

---

## Review Table

| Tool | Declared License | SPDX | Compatible | Notes |
|------|------------------|------|------------|-------|
| superpowers | MIT | MIT | Yes | Fully compatible. No restrictions. |
| @fro.bot/systematic | MIT | MIT | Yes | Fully compatible. |
| ui-ux-pro-max-skill | MIT | MIT | Yes | Fully compatible. |
| @tarquinen/opencode-dcp | AGPL-3.0 | AGPL-3.0-only | **Conditional** | Copyleft. If used as a CLI plugin, AGPL may not apply to host project, but requires legal review. |
| opencode-supermemory | **None** | NOASSERTION | **No** | No LICENSE file. Effectively all rights reserved. Cannot be used without explicit permission. |
| oh-my-openagent | **None** | NOASSERTION | **No** | Repository has no standard license declaration. Legal ambiguity. Cannot be used for corporate or open-source project work. |

---

## Detailed Findings

### superpowers (MIT)

- License file present and standard MIT text.
- No additional restrictions, patent grants, or CLAs.
- Safe for Huayan project reference and localized adaptation.

### @fro.bot/systematic (MIT)

- npm package `@fro.bot/systematic` declares MIT license.
- GitHub repository has LICENSE file matching MIT standard.
- Safe for pilot evaluation.

### ui-ux-pro-max-skill (MIT)

- GitHub LICENSE file is standard MIT.
- CLI tool `uipro-cli` distributes under MIT.
- Safe for localized design-pattern extraction.

### @tarquinen/opencode-dcp (AGPL-3.0)

- **AGPL-3.0 is a strong copyleft license.**
- If used as a separate plugin/process (not linked as a library), the AGPL may not apply to the host project.
- However, AGPL's network-interaction clause could be triggered if the plugin interacts with users over a network.
- **Recommendation:** Do not use until Owner and legal review confirms AGPL does not affect Huayan licensing.

### opencode-supermemory (No License)

- Repository has no LICENSE file, no LICENSE.md, no license field in package.json.
- Under copyright law, this means **all rights reserved** — no permission granted to use, copy, modify, or distribute.
- Cloud service supermemory.ai has its own terms of service (separate from the plugin).
- **Recommendation:** Do not use. Evaluate `opencode-mem` (MIT, local-only) as substitute if memory persistence is needed.

### oh-my-openagent (No License)

- Repository has no standard LICENSE file or license declaration in package.json.
- Previously named `oh-my-opencode`; now `oh-my-openagent`.
- **NOASSERTION** — no license rights granted.
- Anonymous PostHog telemetry is enabled by default, which is a data-governance issue independent of license.
- **Recommendation:** Do not use until a license is declared and Owner Gate approves.

---

## Action Items

- [ ] AGPL-3.0 legal review for opencode-dcp (Owner Gate, not worker task).
- [ ] Evaluate `opencode-mem` (MIT) as local-only alternative to opencode-supermemory (separate Issue if needed).
- [ ] Monitor oh-my-openagent for future license declaration.
- [ ] No change to `.opencode/` or `.claude/` configuration by workers.

## Out of Scope

- No install, enablement, vendoring, or configuration changes.
- No legal advice — this document is a factual record for Owner decision-making.
