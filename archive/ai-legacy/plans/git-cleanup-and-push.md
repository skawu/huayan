# Git Cleanup & Push

## TL;DR
> **Quick Summary**: Commit remaining untracked files (`.omo/plans/`, `.omo/o3-workflow.md`, `third_party/libmodbus` submodule) to the correct branches and push all branches to remote.
>
> **Deliverables**:
> - `.gitignore` updated to exclude `.omo/plans/`
> - All 3 task branches pushed to remote
>
> **Estimated Effort**: Quick (< 5 min)
> **Parallel Execution**: NO — sequential steps

---

## Context

### Current State
We have 3 branches with committed work:
- `task/v0.3.1-canvas-hardening` — V0.3.1 code ✅ already pushed
- `task/v0.3.2-project-management` — V0.3.2 code ✅ already pushed
- `docs/release-gates-arch-2026-06` — docs ✅ already pushed

### Remaining Issues
1. `.gitignore` missing `.omo/plans/` pattern
2. `.omo/plans/*.md` and `.omo/o3-workflow.md` untracked (planning artifacts, should be ignored)
3. `third_party/libmodbus` is a git submodule — no action needed

---

## Work Objectives

### Concrete Deliverables
- [ ] `.gitignore` updated with `.omo/plans/` directory
- [ ] All branches pushed with .gitignore commit
- [ ] No untracked files remain (other than gitignored)

### Must NOT Have
- No changes to source code
- No changes to commits on main branch

---

## TODOs

- [ ] 1. Update `.gitignore`

  **What to do**:
  - Add `.omo/plans/` line after `.omo/drafts/` in `.gitignore` (line 187)

  **Files**:
  - `.gitignore` — insert one line

  **Commit**: YES
  - Message: `chore: add .omo/plans/ to gitignore`
  - Branch: `docs/release-gates-arch-2026-06` (or whichever we're on)

- [ ] 2. Push updated branch

  **What to do**:
  - `git add .gitignore`
  - `git commit -m "chore: add .omo/plans/ to gitignore"`
  - `git push origin docs/release-gates-arch-2026-06`

- [ ] 3. Verify

  **What to do**:
  - `git status --short` — should show no remaining issues
  - `.omo/plans/*.md` should no longer appear

---

## Verification
- `git status --short` → clean or only expected ignored files
- `git push` → all branches synced to remote

---

## Plan Details
- **Branch**: currently on `docs/release-gates-arch-2026-06`
- **Not on `main`** — compliant with git Skills
