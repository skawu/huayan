# Historical OMO Plan Tombstone: skills-and-openspec

> Status: historical
> Canonical: no
> Source: Oh-My-OpenAgent runtime output
> Issue: #630
> Reason: invalid encoding / corrupted historical tool output

This file used to contain an Oh-My-OpenAgent generated plan about Skills and OpenSpec.
The previous content was not readable due to encoding corruption and must not be used as a task source, fact source, execution plan, or governance rule.

## Current policy

Huayan AI Project OS is governed by the following chain:

```text
AGENTS.md
  -> docs/05-ai-project-os/README.md / README_CN.md
  -> docs/05-ai-project-os/ai-project-os-core.md
  -> docs/05-ai-project-os/huayan-implementation-profile.md
  -> docs/05-ai-project-os/tool-adapter-policy.md
  -> GitHub Issue / PR
```

Tool runtime outputs under `.omo/` are non-canonical by default.
They may be used only as historical reference after review and must not override GitHub Issue / PR, AGENTS.md, AI Project OS Core, Huayan Profile, or Tool Adapter Policy.

## Do not use this file for

- OpenSpec installation or activation.
- Skill import or default activation.
- Task planning.
- Worker instructions.
- Owner Gate decisions.
- Project governance rules.

## If this topic is needed again

Create a new GitHub Issue and write a fresh, readable Spec or plan under the current AI Project OS governance chain.
Do not recover or reuse the corrupted historical output as authority.
