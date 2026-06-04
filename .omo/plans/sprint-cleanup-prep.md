# Sprint Cleanup & Preparation

## TL;DR

> **Quick Summary**: 清理 Huayan 项目构建产物/缓存/临时文件，初始化 OpenSpec 工具链并重建 CodeGraph 索引，为新 sprint 准备好干净的项目环境。
>
> **Deliverables**:
> - 项目目录从 ~1GB+ 缩减至 ~100MB（仅代码 + assets）
> - OpenSpec v1.4.1 CLI 已安装并初始化（config.yaml + specs/ + changes/）
> - CodeGraph 索引已重建
> - boulder.json 中 roadmap-documentation 标记为 completed
> - 构建可恢复（cmake build 验证通过）
>
> **Estimated Effort**: Quick (~15min execution)
> **Parallel Execution**: YES - 2 waves (7 + 4 tasks)
> **Critical Path**: T5 → T7 (OpenSpec) | T6 → T8 (CodeGraph) | T1 → T9 (Build)

---

## Context

### Original Request
用户完成路线图文档化后，请求：
1. 清理项目中无用目录、文件、缓存等
2. 准备 openspec-superpowers 与 opencode-codegraph 协同工作
3. 准备开始新的冲刺

### Interview Summary
**Key Discussions**:
- 深度清理 vs 轻度清理 → **深度清理**（所有 build 产物 + 缓存 + 临时文件）
- OpenSpec 初始化 → **完整初始化**（install CLI + openspec init + config）
- CodeGraph → **重建索引**（删旧 db + codegraph index）
- 新冲刺方向 → **TBD**，清理后再讨论

**Research Findings**:
- `build/` 888 MB, `_CPack_Packages/` 121 MB, `.codegraph/` 5.2 MB — 安全删除
- `runtime_screenshot.png` 78 KB — **git-tracked**，需 `git rm` 而非 `rm`
- `openspec/` 仅含 `COMPATIBILITY.md`（v1.3.1），CLI 未安装
- `codegraph CLI v0.9.8` 可用

### Metis Review
**Identified Gaps** (addressed):
- runtime_screenshot.png git-tracked → 已列入 `git rm` 删除策略
- OpenSpec v1.3.1→v1.4.1 升级风险 → 增加 COMPATIBILITY.md 备份步骤
- .agents/ 无条件保留 → 已明确列入 Scope OUT
- boulder.json 过期 → 添加 Boulder 状态更新任务

---

## Work Objectives

### Core Objective
清理 Huayan 项目构建产物/缓存/临时文件，初始化 OpenSpec 工具链并重建 CodeGraph 索引，为新 sprint 准备好干净的项目环境。

### Concrete Deliverables
- 项目目录清理：`build/`, `_CPack_Packages/`, `.codegraph/codegraph.db`, `1.jpeg`, `v1_demo_final.mp4`, `runtime_screenshot.png` (git rm), `.omo/run-continuation/`, 旧 drafts 全部删除
- OpenSpec CLI v1.4.1 安装 × `openspec init` 完成
- CodeGraph 索引重建：`codegraph index` 成功
- Boulder 状态更新：roadmap-documentation → completed
- 构建验证：`cmake --build build` 成功

### Definition of Done
- [ ] `git status` 确认无意外文件丢失
- [ ] `cmake -B build && cmake --build build` 通过
- [ ] `python tools/ai-governance/check_text_encoding.py` 通过
- [ ] `openspec --version` 返回 v1.4.1，`openspec status` 无错误
- [ ] `.codegraph/codegraph.db` 存在且 > 1 MB
- [ ] boulder.json 中 roadmap-documentation marked completed

### Must Have
- 删除所有构建产物/缓存（无残留）
- `runtime_screenshot.png` 从 git 跟踪中完全移除
- OpenSpec 工作台可用（`/opsx-propose`, `/opsx-explore` 等命令可触发）
- CodeGraph 索引重建成功
- 当前 `boulder.json` 状态更新

### Must NOT Have (Guardrails)
- 不动 `assets/`, `docs/`, `src/`, `runtime/`, `designer/`, `shared/`, `.agents/`, `.opencode/` 及核心代码
- 不安装 OpenSpec v1.3.1 — 必须 v1.4.1
- 不修改任何 `.qml`, `.cpp`, `.h`, `CMakeLists.txt`
- 在 OpenSpec init 前必须先备份 `openspec/COMPATIBILITY.md`
- 不在 `git rm runtime_screenshot.png` 前执行 `rm` 命令

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: YES (ctest, encoding check)
- **Automated tests**: None (cleanup task — build & encoding validation suffice)
- **Agent QA**: ALL tasks have executable QA scenarios

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.

- **File validation**: `test -f`, `grep -c` for existence & content
- **Git verification**: `git status`, `git log` for tracking
- **CLI validation**: `openspec --version`, `codegraph --help`
- **Build verification**: `cmake -B build && cmake --build build`

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — all independent):
├── Task 1: Clean build/ directory (rm -rf)
├── Task 2: Clean _CPack_Packages/ directory
├── Task 3: Clean temp files + git rm runtime_screenshot.png
├── Task 4: Clean .omo/run-continuation/ + old drafts
├── Task 5: Install OpenSpec CLI v1.4.1
├── Task 6: Clean old CodeGraph db + boulder.json update
└── Task 7: (empty — T7 was a wave membership concern, resolved)

Wave 2 (After Wave 1 — depends on install/clean):
├── Task 7: OpenSpec init (config.yaml + specs/ + changes/)
├── Task 8: CodeGraph rebuild
├── Task 9: Build verification (cmake -B build && cmake --build build)
└── Task 10: Final git status check

Wave FINAL (After ALL tasks — 4 parallel reviews, then user okay):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Cleanup audit (binary outcomes)
├── Task F3: Real manual QA (all scenarios re-run)
└── Task F4: Scope fidelity check (no contamination)
-> Present results -> Get explicit user okay

Critical Path: T5 → T7 (OpenSpec) | T6 → T8 (CodeGraph) | T1 → T9 (Build)
Parallel Speedup: ~60% faster than sequential
Max Concurrent: 7 (Wave 1)
```

### Dependency Matrix

- **1-6**: No deps → T9 (dep on 1), T10 (dep on 1-4, 6)
- **5 → 7**: OpenSpec install → init
- **6 → 8**: CodeGraph clean → rebuild
- **1 → 9**: Build dir clean → rebuild

### Agent Dispatch Summary

- **Wave 1**: **7 parallel** — T1-T6 → `quick`
- **Wave 2**: **4 parallel** — T7 → `quick`, T8 → `quick`, T9 → `deep`, T10 → `quick`
- **FINAL**: **4 parallel** — F1 → `oracle`, F2 → `writing`, F3 → `unspecified-high`, F4 → `deep`

---

## TODOs

- [x] 1. **删除 build/ 目录** ✅

  **What to do**:
  - 执行 `rm -rf build/` 删除 888 MB 构建产物
  - 确认 `build/` 目录不再存在
  - 记录删除前后大小差异

  **Must NOT do**:
  - 不要删除 `build/` 之外的任何目录
  - 不要运行 `git rm build/`（build/ 已在 `.gitignore`）

  **Recommended Agent Profile**:
  - **Category**: `quick`
    - Reason: 单一指令，无复杂逻辑
  - **Skills**: None needed
  - **Skills Evaluated but Omitted**: N/A

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 2-6)
  - **Blocks**: Task 9 (Build verification)
  - **Blocked By**: None

  **References**:
  - `.gitignore` line `build/` — 确认 build/ 在 gitignore 中，可直接 rm

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: build/ directory deleted
    Tool: Bash
    Preconditions: build/ exists (888 MB)
    Steps:
      1. `ls -d build/` → confirms directory exists
      2. `rm -rf build/`
      3. `ls build/ 2>&1` → should return "No such file or directory"
    Expected Result: build/ directory no longer exists
    Evidence: .omo/evidence/task-1-build-deleted.txt
  ```

  **Commit**: NO

- [x] 2. **删除 _CPack_Packages/ 目录** ✅

  **What to do**:
  - 执行 `rm -rf _CPack_Packages/` 删除 121 MB 打包产物
  - 确认目录不再存在

  **Must NOT do**: 不要删除其他目录

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1, 3-6)
  - **Blocks**: None
  - **Blocked By**: None

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: _CPack_Packages/ deleted
    Tool: Bash
    Preconditions: _CPack_Packages/ exists
    Steps:
      1. `ls -d _CPack_Packages/` → confirms exists
      2. `rm -rf _CPack_Packages/`
      3. `ls _CPack_Packages/ 2>&1` → "No such file or directory"
    Expected Result: directory deleted
    Evidence: .omo/evidence/task-2-cpack-deleted.txt
  ```

  **Commit**: NO

- [x] 3. **删除临时文件 + git rm runtime_screenshot.png** ✅

  **What to do**:
  - `rm -f 1.jpeg v1_demo_final.mp4`（已 gitignored）
  - `git rm runtime_screenshot.png`（git-tracked，需 git rm）
  - 确认三个文件均不再存在
  - `git status` 确认 runtime_screenshot.png 在 staged changes 中

  **Must NOT do**:
  - 不要先 `rm runtime_screenshot.png` 再 `git rm`（会导致文件已不存在）
  - 正确顺序：直接 `git rm runtime_screenshot.png`

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1-2, 4-6)
  - **Blocks**: None
  - **Blocked By**: None

  **References**:
  - `.gitignore` lines 169, 175 — 确认 `v1_demo_final.mp4` 和 `1.jpeg` 已 gitignored
  - `git rm --help` — 正确语法

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: Temp files deleted
    Tool: Bash
    Preconditions: 1.jpeg, v1_demo_final.mp4, runtime_screenshot.png exist
    Steps:
      1. `rm -f 1.jpeg v1_demo_final.mp4`
      2. `git rm runtime_screenshot.png`
      3. `ls 1.jpeg v1_demo_final.mp4 runtime_screenshot.png 2>&1` → all should error
      4. `git status --short` → should show "D  runtime_screenshot.png" or "deleted: runtime_screenshot.png"
    Expected Result: All 3 files deleted, runtime_screenshot.png staged for deletion in git
    Evidence: .omo/evidence/task-3-temp-files-deleted.txt
  ```

  **Commit**: NO

- [x] 4. **清理 .omo/run-continuation/ + 旧 drafts** ✅

  **What to do**:
  - `rm -rf .omo/run-continuation/`（已 gitignored）
  - 保留当前 draft `sprint-cleanup-prep.md`，删除其他旧 drafts：
    - `rm -f .omo/drafts/*.md` 排除当前
  - 确认 `run-continuation/` 目录不存在
  - 确认其他旧 drafts 已删除

  **Must NOT do**:
  - 不要删除 `.omo/drafts/sprint-cleanup-prep.md`
  - 不要删除 `.omo/evidence/` 内容
  - 不要删除 `.omo/boulder.json` 或 `.omo/plans/` 文件

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1-3, 5-6)
  - **Blocks**: None
  - **Blocked By**: None

  **References**:
  - `.omo/run-continuation/` — gitignored，直接 rm
  - `.gitignore` line with `.omo/run-continuation/` — 确认

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: run-continuation and old drafts deleted
    Tool: Bash
    Preconditions: .omo/run-continuation/ exists, multiple .omo/drafts/*.md exist
    Steps:
      1. `rm -rf .omo/run-continuation/`
      2. `cd .omo/drafts && ls *.md | grep -v sprint-cleanup-prep | xargs rm -f`
      3. `ls -d .omo/run-continuation/ 2>&1` → "No such file"
      4. `ls .omo/drafts/` → only sprint-cleanup-prep.md remains
    Expected Result: run-continuation deleted, only current draft survives
    Evidence: .omo/evidence/task-4-omo-cleaned.txt
  ```

  **Commit**: NO

- [x] 5. **安装 OpenSpec CLI v1.4.1** ✅

  **What to do**:
  - `npm install -g @fission-ai/openspec@1.4.1`
  - 验证 `openspec --version` 返回 v1.4.1
  - 验证 `.opencode/commands/opsx-*` 描述文件存在

  **Must NOT do**:
  - 不要安装 v1.3.1（原有版本）
  - 不要修改 `openspec/` 目录内容（Task 7 处理）

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1-4, 6)
  - **Blocks**: Task 7 (OpenSpec init)
  - **Blocked By**: None

  **References**:
  - OpenSpec npm: `@fission-ai/openspec`

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: OpenSpec installed
    Tool: Bash
    Preconditions: openspec CLI not installed
    Steps:
      1. `npm install -g @fission-ai/openspec@1.4.1`
      2. `openspec --version` → should start with "1.4.1"
    Expected Result: openspec CLI installed and version 1.4.1
    Evidence: .omo/evidence/task-5-openspec-installed.txt
  ```

  **Commit**: NO

- [x] 6. **清理旧 CodeGraph 索引 + 更新 Boulder 状态** ✅

  **What to do**:
  - `rm -f .codegraph/codegraph.db`（已 gitignored）
  - 确认 `.codegraph/codegraph.db` 不再存在
  - 更新 `.omo/boulder.json`：
    - 查找 `roadmap-documentation` 条目，设置 `status: "completed"` 和 `ended_at` 时间戳
    - 检查是否有其他 active works

  **Must NOT do**:
  - 不要删除 `.codegraph/` 目录本身（保留配置）
  - 不要修改其他 boulder.json 条目

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Tasks 1-5)
  - **Blocks**: Task 8 (CodeGraph rebuild)
  - **Blocked By**: None

  **References**:
  - `.omo/boulder.json` — 当前活跃状态需要更新

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: Old CodeGraph db deleted
    Tool: Bash
    Preconditions: .codegraph/codegraph.db exists
    Steps:
      1. `rm -f .codegraph/codegraph.db`
      2. `test -f .codegraph/codegraph.db && echo EXISTS || echo DELETED` → "DELETED"
    Expected Result: codegraph.db deleted
    Evidence: .omo/evidence/task-6-codegraph-clean.txt

  Scenario: Boulder status updated
    Tool: Bash
    Preconditions: boulder.json has roadmap-documentation as active
    Steps:
      1. Read boulder.json
      2. Set roadmap-documentation status to "completed" and add ended_at
      3. Verify with `grep completed .omo/boulder.json`
    Expected Result: boulder.json updated
    Evidence: .omo/evidence/task-6-boulder-updated.txt
  ```

  **Commit**: NO

---

## TODOs (Continued)

- [x] 7. **初始化 OpenSpec（config.yaml + specs/ + changes/）**

  **What to do**:
  - 备份现有 `openspec/COMPATIBILITY.md` 到临时位置
  - 运行 `openspec init`（在项目根目录）
  - 恢复/合并 `COMPATIBILITY.md` 到新 `openspec/` 结构中
  - 确认 `openspec/config.yaml` 存在
  - 确认 `openspec/specs/` 和 `openspec/changes/` 存在
  - 验证 `/opsx-propose`, `/opsx-explore`, `/opsx-apply` 命令可用

  **Must NOT do**:
  - 不要丢失 `COMPATIBILITY.md` 内容
  - 不要使用 `openspec init --force`（可能破坏现有文件）

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 8-10)
  - **Blocks**: None
  - **Blocked By**: Task 5 (OpenSpec install)

  **References**:
  - `openspec/COMPATIBILITY.md` — 需要备份和恢复

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: OpenSpec initialized
    Tool: Bash
    Preconditions: openspec CLI v1.4.1 installed
    Steps:
      1. `cp openspec/COMPATIBILITY.md /tmp/openspec-backup.md`
      2. `openspec init`
      3. `cp /tmp/openspec-backup.md openspec/COMPATIBILITY.md`
      4. `test -f openspec/config.yaml` → PASS
      5. `test -d openspec/specs` → PASS
      6. `test -d openspec/changes` → PASS
      7. `openspec status` → no errors
    Expected Result: OpenSpec directory structure ready
    Evidence: .omo/evidence/task-7-openspec-init.txt
  ```

  **Commit**: NO

- [x] 8. **重建 CodeGraph 索引**

  **What to do**:
  - 运行 `codegraph index`（在项目根目录）
  - 确认 `.codegraph/codegraph.db` 重新生成
  - 确认文件大小 > 1 MB（表示索引正常）

  **Must NOT do**:
  - 不要删除 `.codegraph/` 配置目录
  - 不要运行 `codegraph index --force` 除非需要

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 7, 9-10)
  - **Blocks**: None
  - **Blocked By**: Task 6 (old CodeGraph db deleted)

  **References**:
  - `codegraph` CLI v0.9.8 — 已安装

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: CodeGraph rebuild
    Tool: Bash
    Preconditions: old codegraph.db deleted, codegraph CLI available
    Steps:
      1. `codegraph index`
      2. `ls -lh .codegraph/codegraph.db` → file exists and > 1 MB
    Expected Result: codegraph.db > 1 MB
    Evidence: .omo/evidence/task-8-codegraph-rebuilt.txt
  ```

  **Commit**: NO

- [x] 9. **构建验证** ✅

  **What to do**:
  - `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug`
  - `cmake --build build`
  - `cd build && ctest --output-on-failure`
  - `python tools/ai-governance/check_text_encoding.py`
  - 确认所有目标编译通过

  **Must NOT do**:
  - 不要跳过任何验证步骤
  - 如果构建失败，查明原因（不应与清理相关）

  **Recommended Agent Profile**:
  - **Category**: `deep`
    - Reason: 构建可能失败，需要诊断能力
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 7-8, 10)
  - **Blocks**: None
  - **Blocked By**: Task 1 (build/ directory deleted)

  **References**:
  - AGENTS.md build commands: `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build && ctest --output-on-failure`

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: Build succeeds
    Tool: Bash
    Preconditions: build/ deleted (Task 1)
    Steps:
      1. `cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug`
      2. `cmake --build build`
      3. `cd build && ctest --output-on-failure`
      4. `python tools/ai-governance/check_text_encoding.py`
    Expected Result: cmake exit 0, ctest all pass, encoding check pass
    Evidence: .omo/evidence/task-9-build-pass.txt

  Scenario: Encoding check
    Tool: Bash
    Steps:
      1. `python tools/ai-governance/check_text_encoding.py`
    Expected Result: exit 0, no encoding issues
    Evidence: .omo/evidence/task-9-encoding-pass.txt
  ```

  **Commit**: YES (Group with Task 3 — git rm runtime_screenshot.png)
  - Message: `chore: cleanup build artifacts, temp files, and project cache`
  - Files: build/ (gitignore), _CPack_Packages/ (gitignore), .codegraph/codegraph.db (gitignore), runtime_screenshot.png (git rm)
  - Pre-commit: `git status` confirm clean

- [x] 10. **最终 git 状态检查**

  **What to do**:
  - `git status` 确认只有预期的更改
  - `git diff --stat` 确认无意外文件修改
  - 验证 `.gitignore` 未意外修改

  **Must NOT do**:
  - 不要提交未确认的更改
  - 不要 `git checkout` 任何文件

  **Recommended Agent Profile**:
  - **Category**: `quick`
  - **Skills**: None needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 7-9)
  - **Blocks**: None
  - **Blocked By**: Tasks 1-4, 6 (all cleanup tasks)

  **References**: None needed

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: Git status clean
    Tool: Bash
    Preconditions: All cleanup tasks complete
    Steps:
      1. `git status`
      2. `git diff --stat`
    Expected Result: Only expected changes (runtime_screenshot.png deletion, boulder.json update, .codegraph/db change)
    Evidence: .omo/evidence/task-10-git-status.txt
  ```

  **Commit**: NO

---

## Final Verification Wave

- [x] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. Verify all "Must Have" and "Must NOT Have" are enforced. Check evidence files exist in `.omo/evidence/`. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [x] F2. **Cleanup Audit** — `writing`
  Verify all cleanup targets are gone: `test -f build/CMakeCache.txt` → should fail, `test -f _CPack_Packages/` → should fail, check `.omo/run-continuation/` gone, verify runtime_screenshot.png shows in `git log --diff-filter=D`.
  Output: `Targets [N/N deleted] | VERDICT`

- [x] F3. **Real Manual QA** — `unspecified-high`
  Re-run every QA scenario from every task. Start from clean project state. Verify OpenSpec CLI works, CodeGraph index exists, encoding passes.
  Output: `Scenarios [N/N pass] | VERDICT`

- [x] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual changes. Verify 1:1 — everything in scope was done and nothing beyond scope was touched. Check `git diff --name-only` against scope boundaries.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | VERDICT`

---

## Commit Strategy

- **1 commit** (Groups Tasks 3, 9):
  - `git add -A && git commit -m "chore: cleanup build artifacts, temp files, and project cache"` (includes runtime_screenshot.png git rm)

---

## Success Criteria

### Verification Commands
```bash
git status  # Expected: clean working tree (or only boulder.json change)
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build build  # Expected: exit 0
cd build && ctest --output-on-failure  # Expected: all pass
python tools/ai-governance/check_text_encoding.py  # Expected: exit 0
openspec --version  # Expected: 1.4.1
ls -lh .codegraph/codegraph.db  # Expected: > 1 MB
```

### Final Checklist
- [ ] All cleanup targets deleted
- [ ] runtime_screenshot.png removed from git tracking
- [ ] OpenSpec v1.4.1 installed and initialized
- [ ] CodeGraph index rebuilt
- [ ] boulder.json updated
- [ ] Build passes (cmake + ctest)
- [ ] Encoding check passes
- [ ] No unintended file modifications
