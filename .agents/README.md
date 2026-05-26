# Huayan AI Agent Assets

> Status: canonical
> Language: EN
> Maintainer: Project Owner
> Last updated: 2026-05-26

`.agents/` is the **only canonical** AI Agent asset directory for Huayan.

Tool-specific directories (`.opencode/`, `.claude/`, etc.) are compatibility layers only. They may reference `.agents/` content but must not serve as independent fact sources.

## Directory Structure

```
.agents/
  README.md            This file
  rules/               Project rules by domain
  skills/              Reusable task Skills (SKILL.md)
  commands/            Command templates
  templates/           Boilerplate templates
  examples/            Usage examples
  external/            External Skill / Plugin evaluation records
  scripts/             Compatibility sync scripts
```

## Entry Point

Start with `AGENTS.md` in the repository root, then navigate here for detailed rules and assets.
