# Huayan Worker Profiles

This directory defines the minimal Huayan worker profile baseline for different AI runtimes and roles.

## Purpose

- Keep worker identity, permission boundary, read path, and write-back rules separate from task skills.
- Make role differences explicit without changing the canonical AI Project OS rules.
- Provide one shared base profile plus runtime-specific overlays.

## Files

- `base-worker-profile.md`: shared baseline for all Huayan workers.
- `codex-worker-profile.md`: Codex-specific runtime notes.
- `opencode-worker-profile.md`: opencode-specific runtime notes.
- `deepseek-tui-worker-profile.md`: DeepSeek TUI-specific runtime notes.
- `po-agent-profile.md`: PO agent coordination profile.

## Relationship To Skills

- Profiles define identity, authority boundary, default read path, and write-back rules.
- Shared task skills live under `.agents/skills/`.
- `docs/05-ai-project-os/skills/README.md` is the governance and mapping index for those shared skills.
- All worker profiles may pair with `context-pruning` to keep task context narrow, but the skill does not change claim, validation, review, or write-back authority.

## Non-goals

- This directory does not replace `AGENTS.md`.
- This directory does not replace `docs/05-ai-project-os/ai-development-standard.md`.
- This directory does not authorize work beyond Atomic Tasks.
