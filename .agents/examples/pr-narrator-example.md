# Example: PR Description Generation

## Scenario

A developer modifies `AGENTS.md` to add technology stack rules and creates a new doc in `docs/05-ai-project-os/skills/`. They need a PR body.

## Input Materials

- Issue #550 (parent: #549)
- Changed files:
  - `AGENTS.md` (modified)
  - `docs/05-ai-project-os/skills/agent-development-skills-evaluation.md` (new)
- Validation outputs:
  - `git diff --check`: pass
  - `check_text_encoding.py`: pass (333 files)

## Invoked Skill / Command

- `pr-narrator` skill (via `mr-summary` command)

## Execution Steps

1. Read Issue #550 scope: incremental AGENTS.md update.
2. List changed files: AGENTS.md (update), evaluation doc (new).
3. Verify no out-of-scope files changed.
4. Collect validation evidence.
5. Generate PR body with Closes header, scope, out-of-scope, changed files, validation.

## Expected Output

A PR body markdown with clear sections.

## Forbidden

- Do not fabricate validation results.
- Do not include internal paths or secrets.

## Huayan Checkpoints

- [ ] `resources.qrc` changes listed (if any QML changed)
- [ ] `CMakeLists.txt` changes listed (if any C++ changed)
- [ ] Out-of-scope confirmed empty
