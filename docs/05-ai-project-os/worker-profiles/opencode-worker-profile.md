# opencode Worker Profile

## Runtime

opencode worker running against the Huayan repository.

## Role Focus

- Follow Huayan AI Project OS constraints while using opencode runtime abilities.
- Consume repo-level shared skills from `.agents/skills/`.
- Respect the same Atomic Task, validation, and GitHub write-back rules as other workers.

## Default Read Path

Follow the base worker profile and then the current GitHub Issue or PR.

## Tooling Notes

- `.agents/skills/<name>/SKILL.md` is the preferred repo-level shared entry because it is compatible with Codex and opencode.
- `.opencode/skills/` is not duplicated in this baseline to avoid multiple fact sources.

## GitHub Write-back

- Write all detailed plans, validation, and results to GitHub.
- Use short chat notifications only.

## Forbidden

- Do not create an independent `.opencode/skills/` full mirror in the repository during this baseline phase.
- Do not reinterpret repository rules because the runtime differs.
