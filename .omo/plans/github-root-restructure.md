# GitHub 根目录重构 + V0.2 旧计划收尾

## TL;DR

> **Quick Summary**: 清理 GitHub 仓库根目录：移除已跟踪的构建 artifacts 和 .deb 文件、删除重复的 feature-ci.yml、将 package.json 移至 scripts/、归档过期计划文件，并验证 4 个关联 Issue 的关闭状态 — 全部通过 git-only 操作，零代码变更。
>
> **Deliverables**:
> - `.gitignore` 覆盖构建目录和 .deb 文件
> - `build-project-mgmt/`、`build-realtime/`、`*.deb` 从 git 跟踪移除
> - `feature-ci.yml` 删除（`.github/workflows/ci.yml` 的重复文件）
> - `package.json` + `package-lock.json` 移至 `scripts/`
> - `.omo/plans/roadmap-v0.2-preparation.md` 归档至 `.omo/archives/`
> - 4 个 Issue（#267, #327, #320, #279）关闭状态验证
> - 构建 + 测试通过
>
> **Estimated Effort**: Short (1-2h)
> **Parallel Execution**: YES — 3 waves + final verification
> **Critical Path**: Task 3 (.gitignore) → Tasks 4-9 (git rm + file moves) → Wave 3 (build verify)

---

## Context

### Original Request
用户发现 GitHub 根目录混乱（60+ 条目），要求全量重构。同时 V0.2 旧计划 `roadmap-v0.2-preparation.md` 所有检查项已完成，需收尾。

### Interview Summary
**Key Discussions**:
- GitHub root `github.com/skawu/huayan` 目录有 60+ 根级条目，含已跟踪的构建目录（1280 文件）、.deb 文件、重复 CI 配置、错放文件
- 旧计划 `roadmap-v0.2-preparation.md` 全部 42 个检查项 [x] 完成
- 用户要求：两者结合为单个计划

**Research Findings**:
- Metis 发现关键事实更正：4 个 Issue 已 CLOSED，mp4/Testing/CMakeFiles/.pytest_cache 未跟踪无需处理，feature-ci.yml 是 ci.yml 重复文件
- 用户决策：resources.qrc 保留根目录，package.json 移至 scripts/，.deb 文件 git rm --cached + gitignore
- .deb 和 package.json 无 CI/Docker/脚本引用（grep 确认）

### Metis Review
**Identified Gaps** (addressed):
- Q1 resources.qrc（高风险）→ 用户决策：保留根目录
- Q2 package.json（CI 引用未知）→ 搜索无引用，用户决策：移至 scripts/
- Q3 .deb 文件（是否需要保留）→ 搜索无引用，用户决策：git rm + gitignore
- Q4 build dirs 1280 文件需分批提交 → 按目录拆分 task

---

## Work Objectives

### Core Objective
清理 GitHub 仓库根目录：移除已跟踪的构建 artifacts 和 .deb 文件、删除重复的 feature-ci.yml、将 package.json 移至 scripts/、归档过期计划文件，并验证 4 个关联 Issue 的关闭状态 — 全部通过 git-only 操作，零代码变更。

### Concrete Deliverables
- [ ] `.gitignore` 更新（新增 build-project-mgmt/、build-realtime/、\*.deb、.pytest_cache/ 等模式）
- [ ] `git rm --cached` 应用于 build-project-mgmt/、build-realtime/、\*.deb
- [ ] `feature-ci.yml` 删除（已验证为 `.github/workflows/ci.yml` 的重复文件）
- [ ] `package.json` + `package-lock.json` 移至 `scripts/`
- [ ] `.omo/plans/roadmap-v0.2-preparation.md` 归档至 `.omo/archives/`
- [ ] 4 个 Issue 关闭状态确认报告
- [ ] 构建通过：`cmake --build build --parallel`
- [ ] 测试通过：`ctest --test-dir build --output-on-failure`

### Must Have
- [ ] 所有计划文件操作均为 git-only（mv、rm --cached），零代码变更
- [ ] git rm 只用 --cached（不删磁盘文件）
- [ ] build dirs 按目录分批 commit（不分批 = 违反最佳实践）
- [ ] feature-ci.yml 删除前与 .github/workflows/ci.yml 内容比对确认
- [ ] build + ctest 在所有变更后验证通过
- [ ] 文本编码检查通过

### Must NOT Have (Guardrails)
- [ ] resources.qrc 不移动（Qt 标准位置，保留根目录）
- [ ] 不重组 src/、shared/、runtime/ 等内部目录结构
- [ ] 不修改 CMakeLists.txt
- [ ] 不修改 CI 工作流逻辑（.github/workflows/）
- [ ] 不添加新文件
- [ ] 不修改现有代码文件（.cpp、.h、.qml）

---

## Verification Strategy (MANDATORY)

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed.

### Test Decision
- **Infrastructure exists**: YES (CTest, cmake --build)
- **Automated tests**: tests-after (build + ctest after all changes)
- **Framework**: CTest (cmake --build → ctest)
- **Agent QA**: grep verify (tracking state, gitignore patterns, Issue status)

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.

- **Git/CLI**: Use Bash — git status, git ls-files, grep, gh issue view
- **Build/Test**: Use Bash — cmake --build, ctest, python check_text_encoding.py
- **Verification**: Use Bash — compare files, count matches, assert exit codes

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — verification + archive):
├── Task 1: Verify 4 Issues on GitHub [quick]
├── Task 2: Archive old plan file [quick]
└── (Depends: None — starts immediately)

Wave 2 (After Wave 1 — must start with Task 3 .gitignore, then max parallel):
├── Task 3: Update .gitignore (BLOCKING — must be first in Wave 2) [quick]
├── Task 4: git rm --cached build-project-mgmt/ (depends: 3) [unspecified-low]
├── Task 5: git rm --cached build-realtime/ (depends: 3) [unspecified-low]
├── Task 6: git rm --cached *.deb (depends: 3) [quick]
├── Task 7: Delete feature-ci.yml (depends: none in Wave 2 — parallel with 3-9) [quick]
├── Task 8: Move package.json + package-lock.json to scripts/ (depends: none) [quick]
└── (All parallel after Task 3 complete)

Wave 3 (After Wave 2 — integration verification):
├── Task 9: Build + Test verification (cmake --build + ctest) [unspecified-low]
├── Task 10: grep verification — tracking state, gitignore patterns [quick]
└── (Depends: all Wave 2 tasks complete)

Wave FINAL (After ALL tasks — 4 parallel reviews):
├── Task F1: Plan Compliance Audit (oracle)
├── Task F2: Code Quality Review (unspecified-low)
├── Task F3: Real Manual QA (unspecified-high)
└── Task F4: Scope Fidelity Check (deep)
     → Present results → Get explicit user okay

Critical Path: Task 3 → Tasks 4-8 → Task 9-10 → F1-F4 → user okay
Parallel Speedup: ~60% faster than sequential
```

### Dependency Matrix

| Task | Depends On | Blocks | Wave |
|------|-----------|--------|------|
| T1 | - | - | 1 |
| T2 | - | - | 1 |
| T3 | - | T4, T5, T6 | 2 |
| T4 | 3 | T9, T10 | 2 |
| T5 | 3 | T9, T10 | 2 |
| T6 | 3 | T9, T10 | 2 |
| T7 | - | T9, T10 | 2 |
| T8 | - | T9, T10 | 2 |
| T9 | 4,5,6,7,8 | F1-F4 | 3 |
| T10 | 4,5,6,7,8 | F1-F4 | 3 |
| F1-F4 | 9,10 | user okay | FINAL |

---

## TODOs

- [x] 1. Verify 4 Issues on GitHub

  **What to do**:
  - Use `gh issue view <N> --repo skawu/huayan --json state,title,closedAt,closedBy` for each of #267, #327, #320, #279
  - Confirm all 4 show `state: "CLOSED"` with non-null `closedAt` and `closedBy`
  - Write verification report to `.omo/evidence/`

  **Must NOT do**:
  - Do NOT re-open any Issue
  - Do NOT change Issue state

  **Recommended Agent Profile**:
  - Category: `quick` — single command per Issue, read-only verification
  - Skills: none (bash-only)

  **Parallelization**:
  - Wave: 1
  - Can Run In Parallel: YES (with T2)
  - Blocks: None
  - Blocked By: None

  **Acceptance Criteria**:
  - [ ] `gh issue view 267 --repo skawu/huayan --json state,title,closedAt` → state: "CLOSED"
  - [ ] `gh issue view 327 --repo skawu/huayan --json state,title,closedAt` → state: "CLOSED"
  - [ ] `gh issue view 320 --repo skawu/huayan --json state,title,closedAt` → state: "CLOSED"
  - [ ] `gh issue view 279 --repo skawu/huayan --json state,title,closedAt` → state: "CLOSED"
  - [ ] Validation report saved to `.omo/evidence/issue-verification.txt`

  **QA Scenarios**:
  ```
  Scenario: Verify all 4 Issues are closed
    Tool: Bash (gh)
    Preconditions: gh authenticated to skawu/huayan
    Steps:
      1. gh issue view 267 --repo skawu/huayan --json state,title,closedAt,closedBy
      2. gh issue view 327 --repo skawu/huayan --json state,title,closedAt,closedBy
      3. gh issue view 320 --repo skawu/huayan --json state,title,closedAt,closedBy
      4. gh issue view 279 --repo skawu/huayan --json state,title,closedAt,closedBy
    Expected Result: All 4 return state="CLOSED" with non-null closedAt
    Evidence: .omo/evidence/task-1-issue-verification.txt
  ```

  **Commit**: YES (with T2)
  - Message: `docs: verify 4 V0.2 Issues closed + archive old plan`

- [x] 2. Archive old plan file (roadmap-v0.2-preparation.md)

  **What to do**:
  - Move `.omo/plans/roadmap-v0.2-preparation.md` → `.omo/archives/roadmap-v0.2-preparation.md`
  - Confirm `.omo/archives/` exists (create if not)
  - Verify archive has same file content as original

  **Must NOT do**:
  - Do NOT delete the file permanently — archive it
  - Do NOT modify the file content

  **Recommended Agent Profile**:
  - Category: `quick` — single file move
  - Skills: none

  **Parallelization**:
  - Wave: 1
  - Can Run In Parallel: YES (with T1)
  - Blocks: None
  - Blocked By: None

  **Acceptance Criteria**:
  - [ ] `ls .omo/archives/roadmap-v0.2-preparation.md` → file exists
  - [ ] `diff .omo/plans/roadmap-v0.2-preparation.md .omo/archives/roadmap-v0.2-preparation.md` → files identical (before archive move)
  - [ ] `ls .omo/plans/roadmap-v0.2-preparation.md` → file no longer in plans/

  **QA Scenarios**:
  ```
  Scenario: Archive file moved correctly
    Tool: Bash (mv, ls, diff)
    Preconditions: File exists at .omo/plans/roadmap-v0.2-preparation.md
    Steps:
      1. cp .omo/plans/roadmap-v0.2-preparation.md /tmp/roadmap-backup.md
      2. mkdir -p .omo/archives/ (if not exists)
      3. mv .omo/plans/roadmap-v0.2-preparation.md .omo/archives/roadmap-v0.2-preparation.md
      4. diff .omo/archives/roadmap-v0.2-preparation.md /tmp/roadmap-backup.md → exit 0
      5. ls .omo/plans/roadmap-v0.2-preparation.md → expect "No such file"
    Expected Result: File moved to archives, identical content, removed from plans/
    Evidence: .omo/evidence/task-2-archive-verification.txt
  ```

  **Commit**: YES (with T1)
  - Message: `docs: verify 4 V0.2 Issues closed + archive old plan`
  - Files: `.omo/plans/roadmap-v0.2-preparation.md` (deleted), `.omo/archives/roadmap-v0.2-preparation.md` (added)

- [x] 3. Update .gitignore (build dirs, .deb, .pytest_cache)

  **What to do**:
  - Read current `.gitignore`
  - Add patterns if not present:
    - `build-project-mgmt/` → block entire build directory for project-mgmt submodule
    - `build-realtime/` → block entire build directory for realtime submodule
    - `*.deb` → block Debian package files
    - `.pytest_cache/` → block pytest cache
  - Verify no duplicates (don't add patterns already covered by existing entries)
  - Note: `Testing/`, `CMakeFiles/`, `*.mp4` are ALREADY gitignored — do NOT add them

  **Must NOT do**:
  - Do NOT remove any existing .gitignore entries
  - Do NOT add patterns that should not be ignored (`.gitignore` should not contain source code patterns)
  - Do NOT add `node_modules/` (already gitignored)
  - Do NOT modify any file other than `.gitignore`

  **Recommended Agent Profile**:
  - Category: `quick` — single file edit
  - Skills: none

  **Parallelization**:
  - Wave: 2
  - Can Run In Parallel: NO (must complete before T4, T5, T6)
  - Blocks: T4, T5, T6
  - Blocked By: None (but Wave 2 starts after Wave 1)

  **Acceptance Criteria**:
  - [ ] `grep -q 'build-project-mgmt/' .gitignore` → match found
  - [ ] `grep -q 'build-realtime/' .gitignore` → match found
  - [ ] `grep -q '\.deb' .gitignore` → match found
  - [ ] `grep -q '\.pytest_cache' .gitignore` → match found
  - [ ] No duplicate entries (each pattern appears exactly once)

  **QA Scenarios**:
  ```
  Scenario: Verify .gitignore patterns added correctly
    Tool: Bash (grep)
    Preconditions: .gitignore exists and is readable
    Steps:
      1. grep -c 'build-project-mgmt/' .gitignore → 1
      2. grep -c 'build-realtime/' .gitignore → 1
      3. grep -c '\.deb' .gitignore → 1
      4. grep -c '\.pytest_cache' .gitignore → 1
    Expected Result: All 4 patterns present exactly once
    Evidence: .omo/evidence/task-3-gitignore-patterns.txt
  ```

  **Commit**: YES (standalone)
  - Message: `chore: update .gitignore for build dirs, .deb, .pytest_cache`
  - Files: `.gitignore`

- [x] 4. Untrack build-project-mgmt/

  **What to do**:
  - Run `git rm -r --cached build-project-mgmt/`
  - Verify: `git ls-files build-project-mgmt/` → empty
  - Do NOT delete files from disk (using `--cached`)

  **Must NOT do**:
  - Do NOT use `git rm` without `--cached` (would delete build from disk)
  - Do NOT touch `build-realtime/` in this task (separate task)

  **Recommended Agent Profile**:
  - Category: `unspecified-low` — large batch git operation (~1280 files)
  - Skills: none

  **Parallelization**:
  - Wave: 2
  - Can Run In Parallel: YES (with T5, T6, T7, T8)
  - Blocks: T9, T10
  - Blocked By: T3 (.gitignore)

  **Acceptance Criteria**:
  - [ ] `git rm -r --cached build-project-mgmt/` → exit 0
  - [ ] `git ls-files build-project-mgmt/` → empty output
  - [ ] `ls build-project-mgmt/` → directory still exists on disk

  **QA Scenarios**:
  ```
  Scenario: Verify build-project-mgmt/ untracked
    Tool: Bash
    Preconditions: .gitignore has build-project-mgmt/ pattern
    Steps:
      1. git rm -r --cached build-project-mgmt/
      2. git ls-files build-project-mgmt/
      3. ls build-project-mgmt/CMakeCache.txt
    Expected Result: git ls-files empty, directory still on disk
    Evidence: .omo/evidence/task-4-build-mgmt-untrack.txt
  ```

  **Commit**: YES (standalone)
  - Message: `chore: untrack build-project-mgmt/ build artifacts`
  - Pre-commit: `git status --porcelain | grep build-project-mgmt`

- [x] 5. Untrack build-realtime/

  **What to do**:
  - Run `git rm -r --cached build-realtime/`
  - Verify: `git ls-files build-realtime/` → empty

  **Must NOT do**:
  - Do NOT use `git rm` without `--cached`
  - Do NOT touch build-project-mgmt/ in this task

  **Recommended Agent Profile**:
  - Category: `unspecified-low` — large batch git operation
  - Skills: none

  **Parallelization**:
  - Wave: 2
  - Can Run In Parallel: YES (with T4, T6, T7, T8)
  - Blocks: T9, T10
  - Blocked By: T3 (.gitignore)

  **Acceptance Criteria**:
  - [ ] `git rm -r --cached build-realtime/` → exit 0
  - [ ] `git ls-files build-realtime/` → empty output
  - [ ] `ls build-realtime/` → directory still exists on disk

  **QA Scenarios**:
  ```
  Scenario: Verify build-realtime/ untracked
    Tool: Bash
    Preconditions: .gitignore has build-realtime/ pattern
    Steps:
      1. git rm -r --cached build-realtime/
      2. git ls-files build-realtime/
      3. ls build-realtime/CMakeCache.txt
    Expected Result: git ls-files empty, directory still on disk
    Evidence: .omo/evidence/task-5-build-realtime-untrack.txt
  ```

  **Commit**: YES (standalone)
  - Message: `chore: untrack build-realtime/ build artifacts`
  - Pre-commit: `git status --porcelain | grep build-realtime`

- [x] 6. Untrack .deb system packages

  **What to do**:
  - Find existing .deb files: `git ls-files '*.deb'`
  - For each: `git rm --cached <file>`
  - Verify: `git ls-files '*.deb'` → empty

  **Must NOT do**:
  - Do NOT delete files from disk
  - Do NOT skip any .deb files

  **Recommended Agent Profile**:
  - Category: `quick` — small batch (3 files)
  - Skills: none

  **Parallelization**:
  - Wave: 2
  - Can Run In Parallel: YES (with T4, T5, T7, T8)
  - Blocks: T9, T10
  - Blocked By: T3 (.gitignore)

  **Acceptance Criteria**:
  - [ ] `git ls-files '*.deb'` → empty output (no tracked .deb files remain)
  - [ ] Files still exist on disk

  **QA Scenarios**:
  ```
  Scenario: Verify .deb files untracked
    Tool: Bash
    Preconditions: .gitignore has *.deb pattern, .deb files exist on disk
    Steps:
      1. git ls-files '*.deb' → should be empty
      2. ls -la *.deb 2>/dev/null → should list files still on disk
    Expected Result: No .deb files tracked, files remain on disk
    Evidence: .omo/evidence/task-6-deb-untrack.txt
  ```

  **Commit**: YES (standalone)
  - Message: `chore: untrack .deb system packages`
  - Files: `<deleted .deb files>, .gitignore`

- [x] 7. Delete duplicate feature-ci.yml

  **What to do**:
  - **BEFORE deletion**: Compare `feature-ci.yml` with `.github/workflows/ci.yml` to confirm they are duplicates
    - `diff feature-ci.yml .github/workflows/ci.yml | head -50`
    - If identical: proceed with deletion
    - If different: document the differences in evidence, then ASK USER what to do
  - If duplicate confirmed: `git rm feature-ci.yml`
  - Verify: `git ls-files feature-ci.yml` → empty

  **Must NOT do**:
  - Do NOT delete without comparing first
  - Do NOT modify .github/workflows/ci.yml in any way

  **Recommended Agent Profile**:
  - Category: `quick` — diff + delete
  - Skills: none

  **Parallelization**:
  - Wave: 2
  - Can Run In Parallel: YES (with T4, T5, T6, T8)
  - Blocks: T9, T10
  - Blocked By: None (independent of .gitignore update)

  **Acceptance Criteria**:
  - [ ] `diff feature-ci.yml .github/workflows/ci.yml` → either identical or differences documented
  - [ ] `git ls-files feature-ci.yml` → empty (if duplicate confirmed)
  - [ ] Evidence saved showing comparison result

  **QA Scenarios**:
  ```
  Scenario: Verify feature-ci.yml is a duplicate and deleted
    Tool: Bash (diff, git)
    Preconditions: feature-ci.yml and .github/workflows/ci.yml both exist
    Steps:
      1. diff feature-ci.yml .github/workflows/ci.yml → confirm identity or save diff
      2. If duplicate: git rm feature-ci.yml
      3. git ls-files feature-ci.yml
    Expected Result: feature-ci.yml deleted from git, tracker removed
    Evidence: .omo/evidence/task-7-feature-ci-delete.txt
  ```

  **Commit**: YES (standalone)
  - Message: `chore: delete duplicate feature-ci.yml`
  - Pre-commit: diff comparison saved to evidence

- [x] 8. Move package.json + package-lock.json to scripts/

  **What to do**:
  - Ensure `scripts/` directory exists
  - Use `git mv` for EACH file (preserves git history):
    - `git mv package.json scripts/package.json`
    - `git mv package-lock.json scripts/package-lock.json`
  - Verify: `git log --follow -1 scripts/package.json --format="%H"` → commit hash matches original
  - Verify: `git ls-files package.json` → empty (no longer tracked at root)
  - Verify: `git ls-files scripts/package.json` → exists (now tracked at scripts/)

  **Must NOT do**:
  - Do NOT use `mv` + `git add` separately — use `git mv` for history preservation
  - Do NOT change file contents
  - Do NOT touch node_modules/ directory

  **Recommended Agent Profile**:
  - Category: `quick` — 2 file moves
  - Skills: none

  **Parallelization**:
  - Wave: 2
  - Can Run In Parallel: YES (with T4, T5, T6, T7)
  - Blocks: T9, T10
  - Blocked By: None

  **Acceptance Criteria**:
  - [ ] `git ls-files scripts/package.json` → file tracked in new location
  - [ ] `git ls-files package.json` → empty (removed from old location)
  - [ ] `git log --follow -1 scripts/package.json` → commit history preserved
  - [ ] `scripts/package-lock.json` → also moved
  - [ ] `diff <(git show HEAD:scripts/package.json) <(git show HEAD~1:package.json)` → identical content (test after commit)

  **QA Scenarios**:
  ```
  Scenario: Verify package.json moved with history preserved
    Tool: Bash (git)
    Preconditions: package.json exists at root
    Steps:
      1. git mv package.json scripts/package.json
      2. git mv package-lock.json scripts/package-lock.json
      3. git ls-files scripts/package.json
      4. git ls-files package.json
    Expected Result: Files tracked at scripts/, no longer at root
    Evidence: .omo/evidence/task-8-package-move.txt
  ```

  **Commit**: YES (standalone)
  - Message: `chore: move package.json to scripts/`
  - Files: `scripts/package.json` (added), `scripts/package-lock.json` (added), `package.json` (deleted), `package-lock.json` (deleted)

  **What to do**:
  - Ensure `scripts/` directory exists
  - Use `git mv` for EACH file (preserves git history):
    - `git mv package.json scripts/package.json`
    - `git mv package-lock.json scripts/package-lock.json`
  - Verify: `git log --follow -1 scripts/package.json --format="%H"` → commit hash matches original
  - Verify: `git ls-files package.json` → empty (no longer tracked at root)
  - Verify: `git ls-files scripts/package.json` → exists (now tracked at scripts/)

  **Must NOT do**:
  - Do NOT use `mv` + `git add` separately — use `git mv` for history preservation
  - Do NOT change file contents
  - Do NOT touch node_modules/ directory

  **Recommended Agent Profile**:
  - Category: `quick` — 2 file moves
  - Skills: none

  **Parallelization**:
  - Wave: 2
  - Can Run In Parallel: YES (with T4, T5, T6, T7)
  - Blocks: T9, T10
  - Blocked By: None

  **Acceptance Criteria**:
  - [ ] `git ls-files scripts/package.json` → file tracked in new location
  - [ ] `git ls-files package.json` → empty (removed from old location)
  - [ ] `git log --follow -1 scripts/package.json` → commit history preserved
  - [ ] `scripts/package-lock.json` → also moved
  - [ ] `diff <(git show HEAD:scripts/package.json) <(git show HEAD~1:package.json)` → identical content (test after commit)

  **QA Scenarios**:
  ```
  Scenario: Verify package.json moved with history preserved
    Tool: Bash (git)
    Preconditions: package.json exists at root
    Steps:
      1. git mv package.json scripts/package.json
      2. git mv package-lock.json scripts/package-lock.json
      3. git ls-files scripts/package.json
      4. git ls-files package.json
    Expected Result: Files tracked at scripts/, no longer at root
    Evidence: .omo/evidence/task-8-package-move.txt
  ```

  **Commit**: YES (standalone)
  - Message: `chore: move package.json to scripts/`
  - Files: `scripts/package.json` (added), `scripts/package-lock.json` (added), `package.json` (deleted), `package-lock.json` (deleted)

- [x] 9. Build + Test verification

  **What to do**:
  - Run: `cmake --build build --parallel`
  - Run: `cd build && ctest --output-on-failure`
  - Run: `python tools/ai-governance/check_text_encoding.py`
  - If any fail: diagnose and fix before proceeding

  **Must NOT do**:
  - Do NOT skip this step — it's the integration gate
  - Do NOT proceed to F1-F4 if this fails

  **Recommended Agent Profile**:
  - Category: `unspecified-low` — build + test execution
  - Skills: none

  **Parallelization**:
  - Wave: 3
  - Can Run In Parallel: NO (sequential: build → test → encoding)
  - Blocks: F1-F4
  - Blocked By: T4, T5, T6, T7, T8

  **Acceptance Criteria**:
  - [ ] `cmake --build build --parallel` → exit 0
  - [ ] `cd build && ctest --output-on-failure` → all tests pass
  - [ ] `python tools/ai-governance/check_text_encoding.py` → exit 0

  **QA Scenarios**:
  ```
  Scenario: Full build + test integration verification
    Tool: Bash
    Preconditions: All file moves and git rm operations committed
    Steps:
      1. cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug 2>&1 | tail -5
      2. cmake --build build --parallel 2>&1 | tail -10
      3. cd build && ctest --output-on-failure
      4. python ../tools/ai-governance/check_text_encoding.py
    Expected Result: Build succeeds, all tests pass, encoding check passes
    Evidence: .omo/evidence/task-9-build-test-verify.txt
  ```

  **Commit**: YES (with T10)
  - Message: `chore: verify build + tests pass after root cleanup`

- [x] 10. grep verification — tracking state + gitignore patterns

  **What to do**:
  - Verify gitignore patterns work:
    - `git ls-files build-project-mgmt/` → empty
    - `git ls-files build-realtime/` → empty
    - `git ls-files '*.deb'` → empty
  - Verify deleted files no longer tracked:
    - `git ls-files feature-ci.yml` → empty
    - `git ls-files package.json` → empty
  - Verify moved files tracked at new location:
    - `git ls-files scripts/package.json` → exists
    - `.omo/archives/roadmap-v0.2-preparation.md` → exists
  - Save comprehensive verification report

  **Must NOT do**:
  - Do NOT skip this step

  **Recommended Agent Profile**:
  - Category: `quick` — grep + ls verification
  - Skills: none

  **Parallelization**:
  - Wave: 3
  - Can Run In Parallel: YES (with T9 — runs after all Wave 2 operations)
  - Blocks: F1-F4
  - Blocked By: T4, T5, T6, T7, T8

  **Acceptance Criteria**:
  - [ ] All `git ls-files` commands confirm expected state
  - [ ] Comprehensive verification report saved to `.omo/evidence/`

  **QA Scenarios**:
  ```
  Scenario: Verify all changes are properly tracked/untracked
    Tool: Bash
    Preconditions: All Wave 2 tasks committed
    Steps:
      1. for dir in build-project-mgmt build-realtime; do git ls-files $dir/; done
      2. git ls-files '*.deb' feature-ci.yml package.json
      3. git ls-files scripts/package.json
      4. ls .omo/archives/roadmap-v0.2-preparation.md
    Expected Result: Build dirs untracked, .deb untracked, feature-ci.yml deleted,
                      package.json at scripts/, plan archived
    Evidence: .omo/evidence/task-10-final-verify.txt
  ```

  **Commit**: YES (with T9)
  - Message: `chore: verify build + tests pass after root cleanup`

---

## Final Verification Wave

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file, curl endpoint, run command). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found. Check evidence files exist in .omo/evidence/. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality Review** — `unspecified-low`
  Run `git status`, review all changed files (only .gitignore, moved files, deleted files). Check no code files changed. Verify git commit messages are clear.
  Output: `Git status [CLEAN/ISSUES] | Code files [NONE/ISSUES] | Commits [CLEAR/UNCLEAR] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high`
  Start from clean state. Execute EVERY QA scenario from EVERY task. Test cross-task integration. Verify: cmake --build, ctest, encoding check ALL pass.
  Output: `Scenarios [N/N pass] | Integration [N/N] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built, nothing beyond spec was built. Check "Must NOT do" compliance. Detect cross-task contamination.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

- **1** (T1+T2): `docs: verify 4 V0.2 Issues closed + archive old plan`
- **2** (T3): `chore: update .gitignore for build dirs, .deb, .pytest_cache`
- **3** (T4): `chore: untrack build-project-mgmt/ build artifacts`
- **4** (T5): `chore: untrack build-realtime/ build artifacts`
- **5** (T6): `chore: untrack .deb system packages`
- **6** (T7): `chore: delete duplicate feature-ci.yml`
- **7** (T8): `chore: move package.json to scripts/`
- **8** (T9+T10): `chore: verify build + tests pass after root cleanup`

---

## Success Criteria

### Verification Commands
```bash
git status --porcelain  # Clean working tree
cmake --build build --parallel  # Exit 0
cd build && ctest --output-on-failure  # All pass
python tools/ai-governance/check_text_encoding.py  # Exit 0
gh issue view 267 --repo skawu/huayan --json state  # state: CLOSED
git ls-files build-project-mgmt/ build-realtime/ '*.deb'  # Empty
```

### Final Checklist
- [ ] All "Must Have" present
- [ ] All "Must NOT Have" absent
- [ ] All tests pass
- [ ] GitHub root directory visibly cleaner
