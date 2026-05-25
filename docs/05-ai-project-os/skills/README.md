# Huayan Skills Governance And Mapping

This directory is the governance and mapping entry for Huayan shared skills.

## Purpose

- Keep skill governance, index, and runtime mapping in one place.
- Keep repo-discoverable shared skill bodies under `.agents/skills/`.
- Avoid creating multiple full copies of the same skill content.

## Shared Repo-level Skills

The first minimal shared skills baseline is stored in:

```text
.agents/skills/
```

Current baseline:

- `branch-cleanup`
- `pr-review`
- `docs-migration`
- `local-validation`
- `issue-triage`
- `context-pruning`

Each skill must provide `SKILL.md` with YAML frontmatter and the required Huayan execution sections.

Recommended pairing:

- Use `context-pruning` before `branch-cleanup`, `pr-review`, `docs-migration`, `local-validation`, and `issue-triage` when the worker needs to keep context narrow without weakening GitHub fact checks or validation evidence.

## Agent Development Helper Skills

- `agent-development-skills-evaluation.md` defines the evaluation, admission classes, Owner Gate triggers, and use boundaries for Agent development helper Skills.
- Helper Skills are not business Skills and do not replace GitHub Issue / PR workflow.
- External Skills stay `reference-only` until a separate Atomic Task records license, supply-chain, security, and maintainability evidence.

## Relationship To Worker Profiles

- Worker profiles live in `docs/05-ai-project-os/worker-profiles/`.
- Profiles define role, authority boundary, default read path, and write-back rules.
- Skills define reusable task procedures.

## Why `.agents/skills/`

- Codex supports `.agents/skills/` as a repo-level discoverable path.
- opencode is compatible with `.agents/skills/`.
- One shared repo entry reduces duplicated skill trees.

## Why Not Mirror `.opencode/skills/`

This baseline does not create a full `.opencode/skills/` copy because that would introduce another skill body source to keep in sync. If opencode-specific adaptation is needed later, it should be a minimal pointer layer rather than a second full mirror.

## DeepSeek TUI Local Adaptation

DeepSeek TUI loads skills from a user-local path such as `~/.deepseek/skills/`. The repository does not write to a user home directory. Instead, DeepSeek TUI workers can sync or link the shared repo skills from `.agents/skills/` into their local skill directory as a local setup action.

Example PowerShell flow:

```powershell
$repoSkills = "F:\workspace\scada\codex\huayan\.agents\skills"
$userSkills = "$env:USERPROFILE\.deepseek\skills"
New-Item -ItemType Directory -Force $userSkills | Out-Null
Copy-Item -Recurse -Force "$repoSkills\*" $userSkills
```

## Governance Boundary

- This directory is an index and mapping layer.
- It does not replace `AGENTS.md`.
- It does not replace `docs/05-ai-project-os/ai-development-standard.md`.
- It does not authorize non-atomic work.

## Note On Existing Docs-native Skill Materials

This batch establishes the minimal shared `.agents/skills/` baseline and the governance index only. It does not migrate or delete existing docs-native skill materials elsewhere under `docs/05-ai-project-os/skills/`.
