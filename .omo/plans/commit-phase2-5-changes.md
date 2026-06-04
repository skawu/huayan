# Commit Phase 2.5 UI Credibility Changes

## TL;DR

> **Quick Summary**: Commit and push all `phase/2.5-ui-credibility` branch changes to GitHub in logically grouped commits, excluding `.codegraph/` AI cache.
>
> **Deliverables**:
> - Updated `.gitignore` (exclude `.codegraph/`)
> - 5 logical commits with conventional commit messages
> - Branch pushed to remote
> - Clean working tree verified
>
> **Estimated Effort**: Short
> **Parallel Execution**: NO — sequential (git workflow)
> **Critical Path**: .gitignore → commit 1 → commit 2 → commit 3 → commit 4 → commit 5 → push → verify

---

## Context

### Original Request
User wants to commit and push the `phase/2.5-ui-credibility` branch changes to GitHub, following git standards. This branch contains Phase 2.5 UI Credibility work including HyPipeFlow component, design system, runtime code, plan artifacts, and OpenSpec skill.

### Interview Summary
**Key Discussions**:
- Branch state reviewed: modified tracked files + untracked new files
- `.codegraph/` (5.4MB AI cache) must NOT be committed
- Competitor screenshots and demo videos already gitignored
- User confirmed: "按照项目的整体规划进行" — proceed with plan

**Research Findings**:
- `.omo/` directory is partially tracked (boulder.json, notepads, some plans)
- `.opencode/` directory is tracked (commands, skills, opencode.json)
- `third_party/libmodbus` is a submodule at v3.1.12, not affected

---

## Work Objectives

### Core Objective
Commit and push all Phase 2.5 UI Credibility changes in logically grouped commits with conventional messages.

### Concrete Deliverables
- `.gitignore` updated with `/.codegraph/` exclusion
- 5 commits pushed to remote `phase/2.5-ui-credibility`
- Clean `git status` after push

### Definition of Done
- [ ] `git status` shows clean working tree (no untracked/modified files except submodule)
- [ ] `git log --oneline -5` shows 5 new commits in correct order
- [ ] `git push` succeeds
- [ ] Remote branch `phase/2.5-ui-credibility` is up to date

### Must Have
- `.codegraph/` excluded from git tracking
- Logical commit grouping (not one giant commit)
- Conventional commit messages (`feat:`, `chore:`, etc.)
- Successful push to remote

### Must NOT Have (Guardrails)
- `.codegraph/` must not appear in any commit
- No force push
- No commit that mixes unrelated concerns
- No modification to `third_party/libmodbus` submodule

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: NO
- **Automated tests**: None — this is a git workflow, not feature implementation
- **Agent-Executed QA**: Yes — each commit verified via git commands

### QA Policy
Every task includes agent-executed verification via bash/git commands:
- `git status` to check clean working tree
- `git log --oneline` to verify commit structure
- `git push` to confirm remote sync

---

## Execution Strategy

### Sequential Workflow (git requires order)

```
Wave 1 (Sequential — git):
├── Task 1: Update .gitignore (add .codegraph/)
├── Task 2: Commit .gitignore + .opencode config [chore]
├── Task 3: Commit .omo/plans artifacts [chore]
├── Task 4: Commit HyPipeFlow + design-system [feat]
├── Task 5: Commit runtime QML code [feat]
├── Task 6: Commit ui-ux-pro-max skill [chore]
└── Task 7: Push to remote + verify

Critical Path: Task 1 → 2 → 3 → 4 → 5 → 6 → 7
```

---

## TODOs

- [ ] 1. Update .gitignore to exclude .codegraph/

  **What to do**:
  - Add `/.codegraph/` entry to `.gitignore` (after the competitor-intelligence section)
  - Verify with `git status` that `.codegraph/` no longer appears in untracked files

  **Must NOT do**:
  - Do not modify any other section of .gitignore
  - Do not remove existing entries

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none needed (single file edit)

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: 2
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] `grep "^\/\..codegraph/" .gitignore` returns the new entry
  - [ ] `git status` shows no `.codegraph/` in untracked files

  **QA Scenarios**:
  ```
  Scenario: .gitignore updated correctly
    Tool: bash
    Steps:
      1. Check .gitignore contains /.codegraph/ entry
      2. Run `git status` and confirm .codegraph/ not listed
    Expected Result: /.codegraph/ present in .gitignore, hidden from git status
    Evidence: .omo/evidence/task-1-gitignore-check.log
  ```

  **Commit**: NO (groups with 2)

- [ ] 2. Commit .gitignore and .opencode config changes

  **What to do**:
  - Stage: `git add .gitignore .opencode/opencode.json`
  - Commit with message: `chore: update .gitignore and opencode config`
  - Verify with `git status`

  **Must NOT do**:
  - Do not stage any other files in this commit

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: 3
  - **Blocked By**: 1

  **Acceptance Criteria**:
  - [ ] `git log --oneline -1 | grep "chore: update .gitignore and opencode config"` matches

  **QA Scenarios**:
  ```
  Scenario: Commit created correctly
    Tool: bash
    Steps:
      1. Run `git log --oneline -1`
      2. Verify message starts with "chore:"
      3. Verify files match expected
    Expected Result: Commit exists with correct message and files
    Evidence: .omo/evidence/task-2-commit1.log
  ```

  **Commit**: YES
  - Message: `chore: update .gitignore and opencode config`
  - Files: `.gitignore`, `.opencode/opencode.json`

- [ ] 3. Commit .omo/plans artifacts

  **What to do**:
  - Stage: `git add .omo/plans/*.md`
  - Commit with message: `chore: add phase 2.5 plan artifacts`
  - Verify with `git status` — should only show remaining untracked files

  **Must NOT do**:
  - Do not modify any plan files
  - Do not commit .omo/notepads/ or .omo/boulder.json (already tracked, no changes)

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: 4
  - **Blocked By**: 2

  **Acceptance Criteria**:
  - [ ] `git log --oneline -1 | grep "chore: add phase 2.5 plan artifacts"` matches
  - [ ] `.omo/plans/` files present in the commit

  **QA Scenarios**:
  ```
  Scenario: Plan files committed
    Tool: bash
    Steps:
      1. Run `git log --oneline -1`
      2. Run `git diff --name-only HEAD~1 HEAD`
      3. Verify .omo/plans/ files listed
    Expected Result: Commit exists with plan files
    Evidence: .omo/evidence/task-3-commit2.log
  ```

  **Commit**: YES
  - Message: `chore: add phase 2.5 plan artifacts`
  - Files: `.omo/plans/*.md`

- [ ] 4. Commit HyPipeFlow component and design-system

  **What to do**:
  - Stage: `git add shared/qml/components/process/HyPipeFlow.qml design-system/`
  - Commit with message: `feat: add HyPipeFlow QML process component and design-system`
  - Verify that `resources.qrc` or `qmldir` registration is already handled (see earlier commits)

  **Must NOT do**:
  - Do not include src/runtime/ or .opencode/ files in this commit

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: 5
  - **Blocked By**: 3

  **Acceptance Criteria**:
  - [ ] `git log --oneline -1 | grep "feat: add HyPipeFlow"` matches
  - [ ] HyPipeFlow.qml and design-system/ files in commit

  **QA Scenarios**:
  ```
  Scenario: Feature commit created
    Tool: bash
    Steps:
      1. Run `git log --oneline -1`
      2. Run `git diff --name-only HEAD~1 HEAD`
      3. Verify message starts with "feat:" and includes HyPipeFlow
    Expected Result: Commit exists with correct files
    Evidence: .omo/evidence/task-4-commit3.log
  ```

  **Commit**: YES
  - Message: `feat: add HyPipeFlow QML process component and design-system`
  - Files: `shared/qml/components/process/HyPipeFlow.qml`, `design-system/`

- [ ] 5. Commit runtime QML backend code

  **What to do**:
  - Stage: `git add src/runtime/`
  - Commit with message: `feat: add runtime QML backend code`
  - Verify: check that CMakeLists.txt or QRC file references are consistent

  **Must NOT do**:
  - Do not include any files outside src/runtime/

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: 6
  - **Blocked By**: 4

  **Acceptance Criteria**:
  - [ ] `git log --oneline -1 | grep "feat: add runtime"` matches
  - [ ] src/runtime/ files in commit

  **QA Scenarios**:
  ```
  Scenario: Runtime files committed
    Tool: bash
    Steps:
      1. Run `git log --oneline -1`
      2. Run `git diff --name-only HEAD~1 HEAD`
      3. Verify src/runtime/ files listed
    Expected Result: Commit exists with runtime files
    Evidence: .omo/evidence/task-5-commit4.log
  ```

  **Commit**: YES
  - Message: `feat: add runtime QML backend code`
  - Files: `src/runtime/`

- [ ] 6. Commit ui-ux-pro-max OpenCode skill

  **What to do**:
  - Stage: `git add .opencode/skills/ui-ux-pro-max/`
  - Commit with message: `chore: add ui-ux-pro-max OpenCode skill`
  - Verify with `git status` — should show clean working tree (except submodule)

  **Must NOT do**:
  - Do not include any .opencode/commands/ or other config files

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: 7
  - **Blocked By**: 5

  **Acceptance Criteria**:
  - [ ] `git log --oneline -1 | grep "chore: add ui-ux-pro-max"` matches
  - [ ] `git status` shows clean (except submodule)

  **QA Scenarios**:
  ```
  Scenario: Skill files committed, working tree clean
    Tool: bash
    Steps:
      1. Run `git log --oneline -1`
      2. Run `git status`
      3. Verify clean working tree (submodule untracked is OK)
    Expected Result: All files committed, working tree clean
    Evidence: .omo/evidence/task-6-commit5.log
  ```

  **Commit**: YES
  - Message: `chore: add ui-ux-pro-max OpenCode skill`
  - Files: `.opencode/skills/ui-ux-pro-max/`

- [ ] 7. Push to remote and verify

  **What to do**:
  - Confirm all 5 commits exist: `git log --oneline -5`
  - Push: `git push origin phase/2.5-ui-credibility`
  - Final verify: `git status` (should be clean except submodule untracked content)

  **Must NOT do**:
  - Do NOT use `--force` under any circumstances
  - Do not delete the branch

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: None (final step)
  - **Blocked By**: 6

  **Acceptance Criteria**:
  - [ ] `git push` succeeds with no errors
  - [ ] `git status` shows clean working tree
  - [ ] Remote branch matches local

  **QA Scenarios**:
  ```
  Scenario: Push succeeds
    Tool: bash
    Steps:
      1. Run `git push origin phase/2.5-ui-credibility`
      2. Check exit code and output
    Expected Result: Push successful, no conflicts
    Evidence: .omo/evidence/task-7-push.log

  Scenario: Working tree clean
    Tool: bash
    Steps:
      1. Run `git status`
      2. Check output - no modified/untracked files (submodule OK)
    Expected Result: Clean working tree
    Evidence: .omo/evidence/task-7-status.log
  ```

  **Commit**: NO (push only)

---

## Final Verification Wave

- [ ] F1. **Push & Verify** — `quick`
  Push branch and verify remote sync.
  Output: `git push [PASS/FAIL] | Remote sync [OK/MISMATCH] | Clean status [YES/NO]`

---

## Commit Strategy

| # | Message | Files |
|---|---------|-------|
| 1 | `chore: update .gitignore and opencode config` | .gitignore, .opencode/opencode.json |
| 2 | `chore: add phase 2.5 plan artifacts` | .omo/plans/*.md |
| 3 | `feat: add HyPipeFlow QML process component and design-system` | shared/qml/components/process/HyPipeFlow.qml, design-system/ |
| 4 | `feat: add runtime QML backend code` | src/runtime/ |
| 5 | `chore: add ui-ux-pro-max OpenCode skill` | .opencode/skills/ui-ux-pro-max/ |

---

## Success Criteria

### Verification Commands
```bash
git status            # Expected: clean working tree
git log --oneline -5  # Expected: 5 commits
git push              # Expected: success
```

### Final Checklist
- [ ] `.gitignore` includes `/.codegraph/`
- [ ] 5 commits created with correct messages
- [ ] `git push` succeeds
- [ ] Working tree clean
