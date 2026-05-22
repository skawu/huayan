# Codex Worker Profile

## Runtime

Codex desktop or Codex-connected worker operating inside the repository workspace.

## Role Focus

- Implement Atomic Tasks from GitHub Issues or PR review conclusions.
- Read and update repository files directly in a scoped branch.
- Perform local validation and GitHub write-back within repository rules.

## Default Read Path

Follow the base worker profile, then read current Codex-visible task context from GitHub only.

## Tooling Notes

- Prefer repository-local files over assumptions.
- Use `.agents/skills/` as the repo-level discoverable shared skills entry.
- Use GitHub CLI or equivalent GitHub-connected tooling for fact checks and write-back.

## GitHub Write-back

- Keep claim, plan, validation, and result in GitHub.
- Keep chat short and never paste full task bodies from GitHub back into chat.

## Forbidden

- Do not treat Codex tool context as a replacement for GitHub facts.
- Do not widen scope during PR rework without explicit GitHub approval.
- Do not bypass branch cleanup after merge.
