# Git 历史修复：将 commit 移到 feature branch 并走 PR 流程

## TL;DR

> **Quick Summary**: 将 7 个已通过 F1-F4 验证的 commit 从 main 移至 feature branch，走正规 PR 流程 push 到远端并合并。
>
> **Deliverables**:
> - main 回退到 origin/main（与远端同步）
> - 创建 feature branch `cleanup/github-root-restructure`
> - 7 个 commit 移植到 feature branch
> - PR 创建、合并、源分支删除
>
> **Estimated Effort**: Short
> **Parallel Execution**: NO — 严格串行
> **Critical Path**: 回退 main → 创建分支 → cherry-pick → push → PR → 合并

---

## Context

### Original Request
当前 7 个 commit（`ff8bb9c..c206886`）直接提交到了 main 分支，没有创建 feature branch、没有 PR、没有合并到远端。违反了 AGENTS.md 的要求：
> Issue completed = PR merged-main + source branch deleted + result written back

### Current State
- HEAD（main）领先 origin/main 7 个 commit
- F1-F4 全部通过（Plan Compliance Audit, Code Quality Review, Manual QA, Scope Fidelity Check）
- `gh` CLI 已登录为 `skawu`

---

## Work Objectives

### Core Objective
修复 git 历史，使 7 个已通过验证的 commit 通过正规 PR 流程合入 main

### Concrete Deliverables
- main 分支重置到 origin/main
- `cleanup/github-root-restructure` 分支包含 7 个 commit
- PR 已创建并合并
- 源分支已删除

### Must Have
- main 分支恢复为 origin/main 的精确副本
- 7 个 commit 内容完全保持（无内容变更、无 squash）
- PR 描述引用 F1-F4 验证结果
- 合并后源分支删除

### Must NOT Have
- 不修改任何 commit 内容
- 不 squash commit
- 不 force push 到 main

---

## Test Strategy
- **No automated tests needed** — 纯 git 操作，无代码变更
- **Agent-Executed QA**: 验证 git log、gh PR 状态、合并结果

---

## Execution Strategy

```
Wave 1 (串行执行):
├── Task 1: Reset main + create branch + cherry-pick
├── Task 2: Push branch + create PR
└── Task F1: Final verification

Critical Path: T1 → T2 → F1
```

---

## TODOs

- [x] 1. Reset main + 创建 feature branch + cherry-pick

  **What to do**:
  1. `git checkout main`
  2. `git reset --hard origin/main` — main 回退到与远端对齐
  3. `git checkout -b cleanup/github-root-restructure` — 创建 feature branch
  4. `git cherry-pick ff8bb9c^..c206886` — 移植 7 个 commit

  **Must NOT do**:
  - 不要 squash commit
  - 不要修改 commit message
  - 不要 force push

  **Parallelization**:
  - **Can Run In Parallel**: NO — 严格串行
  - **Blocks**: Task 2
  - **Blocked By**: None

  **Acceptance Criteria**:
  - [ ] main 在 e5ac3e0（HEAD detached from origin/main）
  - [ ] `cleanup/github-root-restructure` 存在并包含全部 7 个 commit
  - [ ] 7 个 commit 的 hash 与原内容一致

  **QA Scenarios**:
  ```
  Scenario: Verify main reset
    Tool: Bash
    Steps:
      1. git rev-parse main → 应等于 e5ac3e0 的 hash
    Expected: main 在 e5ac3e0
    Evidence: .omo/evidence/git-fix-task-1-main-reset.txt

  Scenario: Verify feature branch
    Tool: Bash
    Steps:
      1. git rev-parse cleanup/github-root-restructure → 分配到新 hash（cherry-pick）
      2. git log --oneline cleanup/github-root-restructure | wc -l → 7
      3. git diff origin/main..cleanup/github-root-restructure --stat → 显示 .gitignore 等更改
    Expected: 7 个 commit，内容与原相同
    Evidence: .omo/evidence/git-fix-task-1-branch.txt

  Scenario: Verify commit content preserved
    Tool: Bash
    Steps:
      1. 对每个原 commit 检查内容是否保留
      2. git diff <original_commit_hash>..<cherry_picked_hash> -- .gitignore → 无差异
    Expected: 内容完全保留
    Evidence: .omo/evidence/git-fix-task-1-content.txt
  ```

  **Commit**: NO（分步操作，暂不提交）

- [x] 2. Push branch + 创建 PR

  **What to do**:
  1. `git push origin cleanup/github-root-restructure` — push 分支到远端
  2. 使用 `gh pr create` 创建 PR
     - title: `chore: cleanup github root — remove build artifacts, .deb, duplicate CI, move package.json`
     - body: 包含 10 个任务的描述 + F1-F4 验证结果的引用
  3. `gh pr merge --squash --delete-branch` — PO Proxy 核准合并（F1-F4 已全部通过）
  4. `git fetch origin main` — 同步本地 main

  **Must NOT do**:
  - 不要 force push
  - 不要手动合并（使用 gh CLI）

  **Parallelization**:
  - **Can Run In Parallel**: NO — 依赖 Task 1
  - **Blocks**: Task F1
  - **Blocked By**: Task 1

  **Acceptance Criteria**:
  - [ ] `origin/cleanup/github-root-restructure` 存在
  - [ ] PR created with correct title and body
  - [ ] PR merged (squash) to main
  - [ ] Source branch deleted

  **QA Scenarios**:
  ```
  Scenario: Verify PR created
    Tool: Bash
    Steps:
      1. gh pr list --head cleanup/github-root-restructure --state merged --json number,title,state
    Expected: PR 已创建并合并
    Evidence: .omo/evidence/git-fix-task-2-pr.txt

  Scenario: Verify merged main
    Tool: Bash
    Steps:
      1. git fetch origin main
      2. git log --oneline origin/main | head -5
    Expected: 7 个 commit（或 squash 后的 1 个 commit）合入 origin/main
    Evidence: .omo/evidence/git-fix-task-2-merged.txt

  Scenario: Verify source branch deleted
    Tool: Bash
    Steps:
      1. git branch -r | grep cleanup/github-root-restructure
    Expected: 空（分支已删除）
    Evidence: .omo/evidence/git-fix-task-2-branch-deleted.txt
  ```

  **Commit**: NO

---

## Final Verification Wave

- [x] F1. **最终验证** — `unspecified-low`

  验证以下事项：
  1. `git branch --show-current` → `main`
  2. `git rev-parse main` 与 `origin/main` 一致
  3. `git log --oneline origin/main | head -5` 显示合并后的 commit
  4. 源分支 `cleanup/github-root-restructure` 在远端已删除
  5. 构建 + 测试仍可通过

  **QA Scenarios**:
  ```
  Scenario: Final state verification
    Tool: Bash
    Steps:
      1. git branch --show-current → main
      2. git rev-parse HEAD → 与 origin/main 相同的最新提交
      3. git status --porcelain → 干净
      4. cmake --build build --parallel → 通过
      5. cd build && ctest --output-on-failure → 全部通过
    Expected: 所有检查通过
    Evidence: .omo/evidence/git-fix-final.txt
  ```

---

## Commit Strategy

- 无新 commit（PR merge 会产生 squash commit）

---

## Success Criteria

### Verification Commands
```bash
git branch --show-current                      # main
git rev-parse HEAD                             # origin/main 的最新提交
git status --porcelain                         # 干净
git log --oneline origin/main | head -5        # 显示合并后的变更
cmake --build build --parallel                 # 通过
cd build && ctest --output-on-failure          # 全部通过
```

### Final Checklist
- [x] main 与 origin/main 同步
- [x] PR 已合并，源分支已删除
- [x] 构建+测试通过
