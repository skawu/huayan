# V1.0.0.0 Remaining Work Plan

## TL;DR

> **Quick Summary**: Complete the remaining work for Huayan V1.0.0.0 release across governance backlog cleanup, Phase 2.5 PR merge & gap analysis, and Phase 3 release artifact creation — strictly following `release-gates-v1.md` 9-section checklist.
>
> **Deliverables**:
> - All governance issues in V0.1.0.0 milestone classified and closed (with doc references)
> - All `needs-version-remap` issues triaged and bulk-closed
> - PR #650 merged, PR #621 resolved and merged
> - Phase 3 artifacts: DEPENDENCY_REVIEW.md, validate_v1_0_0.py, user-facing docs in `docs/user/`
> - 6 scenario samples updated with bindings + actions per §3 gate
> - ZIP package built + verified against release gates
> - V1.0.0.0 tagged and released
>
> **Estimated Effort**: Large
> **Parallel Execution**: YES — 4 waves
> **Critical Path**: Gov cleanup → PR merge → Scenario binding update → Release gate verification → Tag

---

## Context

### Original Request
User requested a project-level task replan: **"我不再盯着你做的界面效果，重新从项目的整体进度划分任务"** — macro view, not UI micro-detail.

**Priority confirmed**: ① Governance backlog cleanup → ② PR merge & Phase 2.5 → ③ Release (strictly per release-gates-v1.md)

### Interview Summary
**Key Discussions**:
- **Per-issue governance verification**: Check if doc exists → close with reference → generate if missing → close. Full batch cleanup.
- **PR review**: AI-assisted quick review (user + AI), not fully manual human gate. No blocking dependency on human availability.
- **Release gate**: Strictly follow `release-gates-v1.md` 9-section checklist. All 36 items must pass.

**Research Findings**:
- **Phase 1/2 issues (#607-#610)**: ALL CLOSED ✓ — ProjectValidator, Runtime Diagnostics, Designer Export, Mining Template all done
- **Phase 2.5 Frontend**: PR #650 open (1197 additions, MERGEABLE). Contains HyTrend/HyGauge, HyPIDCanvas, TagDataSimulator, water-plant + mining demos, IndustrialActionEntry
- **Phase 2.5 Backend**: ALL 5 items exist ✓ — ProtocolAdapter interface (iprotocoladapter.h), DataSourceNode, DataSourceManager, ModbusAdapter, --datasource CLI
- **Governance backlog**: ~25 open P0/P1 issues in V0.1.0.0 milestone + ~20 `needs-version-remap` issues. 30 docs already exist in `docs/05-ai-project-os/`.
- **Scenario samples**: 6 in `examples/projects/v1/scenarios/`. All have ≥5 components (✓) but 0 bindings + 0 actions (✗ — fails §3 gate)
- **PowerShell scripts**: ALL exist ✓ — Invoke-V1SampleProjects.ps1, Invoke-VisualStartupCheck.ps1, Invoke-WindowsDeployLayoutCheck.ps1
- **Security docs**: SECURITY.md ✓, THIRD-PARTY-NOTICES.md ✓, DEPENDENCY_REVIEW.md ✗
- **User-facing docs**: quick-start-from-package-v1.md and sample-projects-v1.md exist in `archive/user/` but `docs/user/` is empty
- **ZIP packaging**: CMake install + ZIP pipeline exists per Phase 2. Need verification against §5

### Metis Review
**Identified Gaps** (addressed):
- **Gap: Phase 3 artifacts assumed missing but partially exist**: PowerShell scripts and most security docs already exist. Real gaps are DEPENDENCY_REVIEW.md, validate_v1_0_0.py, scenario bindings/actions, and docs/user/ population.
- **Gap: Phase 2.5 backend underestimated**: Actually all 5 backend items exist. No additional backend work needed.
- **Gap: Scenario sample bindings/actions**: CRITICAL — all 6 scenarios have 0 bindings + 0 actions, failing §3 gate. Must be added before release.
- **Gap: PR #621 has conflicts**: Cannot merge without resolution. Must be addressed in plan.

---

## Work Objectives

### Core Objective
Complete all remaining work for Huayan V1.0.0.0 release: governance backlog → PR merge → Phase 3 release artifacts → gate verification → tag.

### Concrete Deliverables
- Governance issue backlog: 0 open in V0.1.0.0 milestone (all closed with references)
- `needs-version-remap` issues: bulk-triaged and closed
- PR #650: merged into main, source branch deleted
- PR #621: conflicts resolved, merged into main, source branch deleted
- `DEPENDENCY_REVIEW.md`: created at project root
- `docs/user/quick-start-from-package-v1.md`: populated (moved from archive/)
- `docs/user/sample-projects-v1.md`: populated (moved from archive/)
- 6 scenario samples in `examples/projects/v1/scenarios/`: each with ≥3 bindings + ≥1 action
- `tools/validation/validate_v1_0_0.py`: created covering all 9 release gate sections
- ZIP package: generated and verified against §5 gate
- V1.0.0.0: tagged and released

### Definition of Done
- [ ] `gh issue list --milestone "V0.1.0.0" --state open` returns 0 issues
- [ ] `gh pr list --state open` returns 0 PRs from feature/phase2-5* and docs/* branches
- [ ] All 6 scenario samples pass: each has ≥3 bindings + ≥1 action (verified by validation script)
- [ ] `test -f DEPENDENCY_REVIEW.md && test -f docs/user/quick-start-from-package-v1.md && test -f docs/user/sample-projects-v1.md`
- [ ] `tools/validation/validate_v1_0_0.py` passes all checks
- [ ] ZIP package contents verified against release-gates-v1.md §5

### Must Have
- All governance issues closed with document references (no silent deletion)
- All 9 sections of release-gates-v1.md verified before tag
- Branch cleanup: source branches deleted after merge
- Evidence for each scenario sample's binding/action count

### Must NOT Have (Guardrails)
- **No new feature development**: This plan is for completion only. No new widgets, protocols, or demos beyond what's needed for gate compliance.
- **No bilingual doc sync**: EN version drift is explicitly deferred post-V1.0.0.0.
- **No duplicate governance documents**: Check existing docs before creating new ones.
- **No bulk-closing governance issues without triage**: Each needs-version-remap issue gets a 1-line triage.
- **No auto-merge PRs**: PRs must pass AI review + user approval.

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — ALL verification is agent-executed. No exceptions.

### Test Decision
- **Infrastructure exists**: YES (CMake/ctest, Python, gh CLI)
- **Automated tests**: Tests-after (verification scripts are part of Phase 3 deliverable)
- **Framework**: ctest + Python validation scripts

### QA Policy
Every task MUST include agent-executed QA scenarios.

- **Governance closure**: Use `gh issue close` + `gh issue comment` for batch operations
- **PR verification**: `gh pr diff`, `gh pr review`, `gh pr merge` after user approval
- **Scenario validation**: Python script parsing `.hy` JSON to count bindings/actions
- **File existence**: Bash `test -f` for each required deliverable
- **ZIP verification**: Bash `unzip -l` to check contents against release gates

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately — governance + PR prep, MAX PARALLEL):
├── Task 1: Scan V0.1.0.0 milestone issues — classify & close (25 issues)
├── Task 2: Triage needs-version-remap issues — bulk close (~20 issues)
├── Task 3: Review and merge PR #650 (Phase 2.5 frontend)
├── Task 4: Review and merge PR #621 (docs: AI OS Core Profile)
├── Task 5: Create DEPENDENCY_REVIEW.md at project root
├── Task 6: Create validate_v1_0_0.py for release gate verification
└── Task 7: Populate docs/user/ with quick-start and sample-projects docs

Wave 2 (After Wave 1 — scenario binding work + release prep):
├── Task 8: Update 6 scenario samples with bindings + actions (§3 gate)
├── Task 9: Verify ZIP packaging pipeline (§5 gate)
├── Task 10: Update release-assets-v1.md with final checklist
└── Task 11: Run validate_v1_0_0.py — fix any failures

Wave FINAL (After ALL tasks — 4 parallel reviews, then user okay):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality review (unspecified-high)
├── Task F3: Real manual QA (unspecified-high)
└── Task F4: Scope fidelity check (deep)
-> Present results -> Get explicit user okay -> Tag v1.0.0.0

Critical Path: T1 → T8 → T11 → F1-F4 → user okay → Tag
```

### Dependency Matrix
- **1**: - - 2-7, 8-11
- **3**: - (independent) - 8, 9, 10, 11, F
- **7**: - (independent) - 8, 9, 10, F
- **8**: 1-7 - 11, F
- **9**: 3,4 - 11, F
- **11**: 8,9,10 - F

---

## TODOs

- [ ] 1. **Scan V0.1.0.0 milestone issues — classify & close (25 issues)**

  **What to do**:
  - Fetch all open issues in V0.1.0.0 milestone: `gh issue list --milestone "V0.1.0.0" --state open --json number,title,labels`
  - For each issue, classify as:
    - `CLOSE-EXISTS`: Document already exists in `docs/05-ai-project-os/` — close with comment linking to doc
    - `CLOSE-SUPERSEDED`: Superseded by newer version or PR — close with reference
    - `GENERATE`: Artifact genuinely missing — note for Task 5/7
    - `TRIAGE`: Needs individual review before closing
  - For CLOSE-EXISTS and CLOSE-SUPERSEDED: `gh issue comment <num> --body "Closed: addressed by <doc/path>" && gh issue close <num>`
  - For GENERATE and TRIAGE: track in a summary list

  **Must NOT do**:
  - Do NOT close without a document reference comment
  - Do NOT create new documents that duplicate existing ones

  **Recommended Agent Profile**:
  - **Category**: `quick` — batch script processing
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES (independent of other Wave 1 tasks)
  - **Parallel Group**: Wave 1
  - **Blocks**: Task 8 (scenario work needs clean milestone)
  - **Blocked By**: None

  **References**:
  - `docs/05-ai-project-os/` (30 files) — existing governance docs to reference
  - `AGENTS.md` — governance rules and issue closing conventions
  - `.agents/rules/` — domain-specific rule files

  **Acceptance Criteria**:
  - [ ] `gh issue list --milestone "V0.1.0.0" --state open` returns ≤3 issues (only genuine follow-ups)
  - [ ] Each closed issue has a comment with reference to superseding document or PR
  - [ ] Summary list of GENERATE/TRIAGE issues produced

  **QA Scenarios**:
  ```
  Scenario: Verify governance issues closed
    Tool: Bash (gh CLI)
    Steps:
      1. Run `gh issue list --milestone "V0.1.0.0" --state open --json number,title | jq length`
      2. Assert ≤3 remaining (allow for genuine follow-ups)
      3. For each closed issue, run `gh issue view <num> --json body,comments | jq '.comments[0].body'` to verify reference exists
    Expected Result: ≤3 open issues, each closed issue has reference comment
    Evidence: .omo/evidence/task-1-governance-closed.json

  Scenario: Verify no silent closures
    Tool: Bash (gh CLI)
    Steps:
      1. Run `gh issue list --milestone "V0.1.0.0" --state closed --json number,comments --limit 30 | jq 'length'`
      2. Assert length = number expected (all 25+ should have closed status)
      3. Check that no issue was closed without a comment
    Expected Result: All issues closed with comments
    Evidence: .omo/evidence/task-1-no-silent-closure.json
  ```

  **Evidence to Capture**:
  - [ ] List of closed issues with references
  - [ ] Summary of GENERATE/TRIAGE issues

  **Commit**: YES
  - Message: `docs(governance): close N V0.1.0.0 milestone issues with document references`
  - Pre-commit: `gh issue list --milestone "V0.1.0.0" --state open | grep -c .`

- [ ] 2. **Triage needs-version-remap issues — bulk close (~20 issues)**

  **What to do**:
  - Fetch all open issues with `needs-version-remap` label
  - For each issue, provide a 1-line triage: check if it's
    - `DONE`: Already implemented in current codebase — close with reference
    - `SUPERSEDED`: Superseded by newer issue or doc — close with reference
    - `STILL-VALID`: Genuine unfinished work — remap to V1.0.0.0 or later version
  - For DONE and SUPERSEDED: close with `gh issue close <num> --comment "Triage: <status>. Referenced by <doc/PR>"`
  - For STILL-VALID: `gh issue edit <num> --remove-label "needs-version-remap,target:V0.0.0.1" --add-label "target:V1.0.0.0"` (or appropriate)

  **Must NOT do**:
  - Do NOT bulk-close without per-issue triage
  - Do NOT label-bump issues that should be closed

  **Recommended Agent Profile**:
  - **Category**: `quick` — batch triage with scripted checks
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1 (with Task 1)
  - **Blocks**: None directly (but helps clean issue tracker)
  - **Blocked By**: None

  **References**:
  - `#143` — Version remapping policy (cited in label description)
  - `docs/02-roadmap/` — Current version roadmap for remapping target

  **Acceptance Criteria**:
  - [ ] Each needs-version-remap issue has a triage comment
  - [ ] DONE/SUPERSEDED issues closed with references
  - [ ] STILL-VALID issues remapped to correct version target

  **QA Scenarios**:
  ```
  Scenario: Verify needs-version-remap issues triaged
    Tool: Bash (gh CLI)
    Steps:
      1. Run `gh issue list --label "needs-version-remap" --state open --json number`
      2. Assert 0 remaining open with this label
    Expected Result: No open needs-version-remap issues
    Evidence: .omo/evidence/task-2-remap-closed.json
  ```

  **Evidence to Capture**:
  - [ ] Triage log per issue (1 line each)
  - [ ] Final count: DONE + SUPERSEDED + STILL-VALID

  **Commit**: YES (groups with Task 1)
  - Message: `docs(governance): close M needs-version-remap issues with per-issue triage`

- [ ] 3. **Review and merge PR #650 (Phase 2.5 frontend integration)**

  **What to do**:
  - Fetch PR #650 diff: `gh pr diff 650`
  - Review 19 files, 1197 additions for:
    - Code quality: C++20/QML conventions, error handling, no AI slop
    - Scope alignment: Does it match Phase 2.5 roadmap (HyTrend/HyGauge, HyPIDCanvas, TagDataSimulator, demos)?
    - Regression risk: Any changes to core engine files outside expected scope?
  - If clean: present summary to user for final approval, then merge
  - If issues: document findings, fix, re-review
  - After merge: delete source branch

  **Must NOT do**:
  - Do NOT auto-merge without user approval
  - Do NOT merge if there are conflicts or failing checks

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high` — careful code review of 1197 additions
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES (independent governance work)
  - **Parallel Group**: Wave 1
  - **Blocks**: Task 8 (scenario work benefits from merged demos), Task 9 (ZIP pipeline)
  - **Blocked By**: None (can start immediately)

  **References**:
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` — Phase 2.5 scope: HyTrend/HyGauge, HyPIDCanvas, TagDataSimulator, demos
  - `shared/core/services/tagquality.h` — Alarm/status patterns
  - `examples/projects/industry/water/water-treatment/` — Water plant demo convention
  - `AGENTS.md` — PR merge rules (no auto-merge, source branch deletion)

  **Acceptance Criteria**:
  - [ ] PR #650 merged into main
  - [ ] Source branch `feature/phase2-5-demo-integration` deleted
  - [ ] User approval received before merge

  **QA Scenarios**:
  ```
  Scenario: Verify PR merged
    Tool: Bash (gh CLI)
    Steps:
      1. Run `gh pr view 650 --json state,mergedBy,mergeCommit`
      2. Assert state=MERGED, mergeCommit is non-null
    Expected Result: PR #650 merged with commit SHA
    Evidence: .omo/evidence/task-3-pr650-merged.json

  Scenario: Verify source branch deleted
    Tool: Bash
    Steps:
      1. Run `git branch -r | grep phase2-5-demo-integration`
      2. Assert empty (branch deleted on remote)
    Expected Result: Source branch no longer exists
    Evidence: .omo/evidence/task-3-branch-deleted.json
  ```

  **Evidence to Capture**:
  - [ ] PR review summary
  - [ ] Merge commit SHA
  - [ ] Branch deletion confirmation

  **Commit**: NO (merge commits handled by gh pr merge)

- [ ] 4. **Review and merge PR #621 (docs: AI OS Core Profile)**

  **What to do**:
  - Fetch PR #621 diff: `gh pr diff 621`
  - PR has conflicts — resolve first: `gh pr merge 621 --rebase` or manual conflict resolution
  - Review docs changes for:
    - Consistency with existing `docs/05-ai-project-os/` documents
    - No contradiction with established governance rules
    - Proper cross-references between documents
  - If clean: present to user for final approval, then merge
  - After merge: delete source branch

  **Must NOT do**:
  - Do NOT merge without resolving conflicts
  - Do NOT merge without user approval

  **Recommended Agent Profile**:
  - **Category**: `unspecified-low` — docs review, conflict resolution
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Release gate tasks (needs docs in main)
  - **Blocked By**: Conflict resolution may require user input

  **References**:
  - `docs/05-ai-project-os/ai-project-os-core.md` — Core document being profiled
  - `docs/05-ai-project-os/huayan-implementation-profile.md` — Existing profile

  **Acceptance Criteria**:
  - [ ] PR #621 merged into main
  - [ ] Source branch `docs/ai-os-core-profile-619` deleted
  - [ ] Conflicts resolved

  **QA Scenarios**:
  ```
  Scenario: Verify PR merged
    Tool: Bash (gh CLI)
    Steps:
      1. Run `gh pr view 621 --json state,mergedBy`
      2. Assert state=MERGED
    Expected Result: PR #621 merged
    Evidence: .omo/evidence/task-4-pr621-merged.json
  ```

  **Evidence to Capture**:
  - [ ] Conflict resolution approach
  - [ ] Merge commit SHA

  **Commit**: NO (merge commits handled by gh pr merge)

- [ ] 5. **Create DEPENDENCY_REVIEW.md at project root**

  **What to do**:
  - Create `DEPENDENCY_REVIEW.md` at project root
  - Contents should include:
    - List of all third-party dependencies (Qt 6.8.3, libmodbus, etc.)
    - License compatibility matrix (LGPL, MIT, BSD, Apache 2.0 — no GPL-only)
    - Version constraints and rationale
    - Security maintenance status for each dependency
  - Follow existing patterns from `THIRD-PARTY-NOTICES.md` and `SECURITY.md`

  **Must NOT do**:
  - Do NOT introduce GPL-only or commercial-only dependencies
  - Do NOT duplicate content from THIRD-PARTY-NOTICES.md

  **Recommended Agent Profile**:
  - **Category**: `writing` — security/license documentation
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Task 11 (validate_v1_0_0.py needs to check this)
  - **Blocked By**: None

  **References**:
  - `THIRD-PARTY-NOTICES.md` — existing dependency notice for pattern
  - `SECURITY.md` — existing security doc for format reference
  - `AGENTS.md` — "No GPL-only or commercial-only dependency" rule

  **Acceptance Criteria**:
  - [ ] `test -f DEPENDENCY_REVIEW.md` passes
  - [ ] Document lists all dependencies with licenses
  - [ ] No GPL-only dependencies allowed

  **QA Scenarios**:
  ```
  Scenario: Verify DEPENDENCY_REVIEW.md exists and is valid
    Tool: Bash
    Steps:
      1. `test -f DEPENDENCY_REVIEW.md && echo "exists" || echo "missing"`
      2. `head -20 DEPENDENCY_REVIEW.md` — verify content quality
      3. `grep -c "Qt" DEPENDENCY_REVIEW.md` — verify Qt is listed
      4. `grep -ci "gpl" DEPENDENCY_REVIEW.md` — flag any GPL entries
    Expected Result: File exists, lists Qt and other dependencies, no GPL-only entries
    Evidence: .omo/evidence/task-5-dependency-review-exists.json
  ```

  **Evidence to Capture**:
  - [ ] File existence and content sample

  **Commit**: YES
  - Message: `docs(security): add DEPENDENCY_REVIEW.md`
  - Files: `DEPENDENCY_REVIEW.md`

- [ ] 6. **Create validate_v1_0_0.py for release gate verification**

  **What to do**:
  - Create `tools/validation/validate_v1_0_0.py`
  - The script must verify ALL 9 sections of `release-gates-v1.md`:
    1. Feature alignment with `product-rebaseline.md`
    2. Build/install/smoke (Designer + Runtime)
    3. Scenario sample verification (≥5 samples, each ≥5 comps/≥3 binds/≥1 action)
    4. Visual startup check (MainWindowHandle non-zero)
    5. ZIP package contents
    6. Installer decision (ZIP required, NSIS optional)
    7. Screenshot asset compliance
    8. Qt DLL deployment check
    9. Blocker detection
  - Each check produces PASS/FAIL with clear evidence
  - Exit code 0 = all pass, 1 = any fail
  - Follow existing pattern from `Invoke-MvpRegression.ps1`

  **Must NOT do**:
  - Do NOT require human intervention to run
  - Do NOT check Qt DLLs on Linux (skipped or N/A)

  **Recommended Agent Profile**:
  - **Category**: `deep` — substantial Python script creation
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Task 11 (this script must exist before we can run it)
  - **Blocked By**: None (can be written against release-gates-v1.md)

  **References**:
  - `docs/07-release/release-gates-v1.md` — Full 9-section checklist
  - `tools/validation/Invoke-MvpRegression.ps1` — Existing validation pattern
  - `examples/projects/v1/scenarios/` — Scenario samples to validate
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` — Phase 3 deliverable definition

  **Acceptance Criteria**:
  - [ ] `test -f tools/validation/validate_v1_0_0.py` passes
  - [ ] `python3 tools/validation/validate_v1_0_0.py --help` runs
  - [ ] Script produces PASS/FAIL per section

  **QA Scenarios**:
  ```
  Scenario: Verify validation script runs
    Tool: Bash
    Steps:
      1. `test -f tools/validation/validate_v1_0_0.py && echo "exists" || echo "missing"`
      2. `python3 tools/validation/validate_v1_0_0.py --help 2>&1 | grep -q "usage:" && echo "has help" || echo "no help"`
      3. `python3 tools/validation/validate_v1_0_0.py --list-checks 2>&1 | grep -c "Section"` — verify 9 sections
    Expected Result: Script exists, has help output, lists 9 sections
    Evidence: .omo/evidence/task-6-validate-script.json
  ```

  **Evidence to Capture**:
  - [ ] Script exists and runs
  - [ ] All 9 sections listed

  **Commit**: YES
  - Message: `feat(validation): add validate_v1_0_0.py for release gate verification`
  - Files: `tools/validation/validate_v1_0_0.py`

- [ ] 7. **Populate docs/user/ with quick-start and sample-projects docs**

  **What to do**:
  - Verify `docs/user/` directory exists; create if not
  - Review existing docs in `archive/user/`:
    - `archive/user/quick-start-from-package-v1.md`
    - `archive/user/sample-projects-v1.md`
  - Update these docs to be current (fix any stale references, update version numbers)
  - Place current versions in `docs/user/`:
    - `docs/user/quick-start-from-package-v1.md`
    - `docs/user/sample-projects-v1.md`
  - Leave originals in `archive/` for historical reference

  **Must NOT do**:
  - Do NOT delete archive copies (they're historical records)
  - Do NOT write new docs from scratch if archive versions are mostly correct

  **Recommended Agent Profile**:
  - **Category**: `writing` — user-facing documentation
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 1
  - **Blocks**: Task 11 (needs docs/user/ populated for ZIP verification)
  - **Blocked By**: None

  **References**:
  - `archive/user/quick-start-from-package-v1.md` — Source doc
  - `archive/user/sample-projects-v1.md` — Source doc
  - `docs/07-release/release-gates-v1.md` §5 — ZIP contents requirement

  **Acceptance Criteria**:
  - [ ] `test -f docs/user/quick-start-from-package-v1.md` passes
  - [ ] `test -f docs/user/sample-projects-v1.md` passes
  - [ ] Both docs reference correct version (V1.0.0.0)

  **QA Scenarios**:
  ```
  Scenario: Verify docs/user/ populated
    Tool: Bash
    Steps:
      1. `test -f docs/user/quick-start-from-package-v1.md && echo "exists" || echo "missing"`
      2. `test -f docs/user/sample-projects-v1.md && echo "exists" || echo "missing"`
      3. `grep -c "V1.0.0.0" docs/user/quick-start-from-package-v1.md` — verify version correct
    Expected Result: Both files exist, reference V1.0.0.0
    Evidence: .omo/evidence/task-7-docs-populated.json
  ```

  **Evidence to Capture**:
  - [ ] File existence check
  - [ ] Version reference check

  **Commit**: YES
  - Message: `docs(user): populate docs/user/ with quick-start and sample-projects`
  - Files: `docs/user/quick-start-from-package-v1.md`, `docs/user/sample-projects-v1.md`

- [ ] 8. **Add bindings+actions to 6 V1 scenario samples**

  **What to do**:
  - For each of the 6 scenario samples in `examples/projects/v1/scenarios/`, update the `.hy` JSON to include:
    - At least 3 bindings per sample (tag value → UI component binding)
    - At least 1 action per sample (UI event → action execution)
  - The 6 scenarios are: `water-tank`, `mining-shaft`, `thermal-power`, `wind-power`, `chemical-reactor`, `water-treatment`
  - Bindings must reference existing tags in the project's tag model
  - Actions must reference existing components
  - Do NOT change the component/page/tag structure — only add bindings and actions

  **Must NOT do**:
  - Do NOT add new tags, components, or pages — only bindings and actions
  - Do NOT break existing structure
  - Do NOT add duplicate bindings

  **Recommended Agent Profile**:
  - **Category**: `deep` — need to parse JSON structure, understand tag/component model, add bindings per schema
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2
  - **Blocks**: Task 11 (validation script checks bindings/actions count)
  - **Blocked By**: Task 1 (governance) — but can proceed in Wave 2 regardless

  **References**:
  - `examples/projects/v1/scenarios/water-treatment.hy` — Existing structure, examine binding/action schema
  - `docs/07-release/release-gates-v1.md` §3 — Requires ≥5 samples, each ≥5 comps/≥3 binds/≥1 action
  - `examples/projects/v1/scenarios/` — All 6 scenario directories

  **Acceptance Criteria**:
  - [ ] Each of 6 scenarios has ≥3 bindings
  - [ ] Each of 6 scenarios has ≥1 action
  - [ ] All 6 scenarios still loadable by Runtime
  - [ ] Verification script passes binding/action check

  **QA Scenarios**:
  ```
  Scenario: Verify all scenarios have sufficient bindings+actions
    Tool: Bash
    Steps:
      1. `python3 -c "
         import json, glob
         for f in sorted(glob.glob('examples/projects/v1/scenarios/*.hy')):
             d = json.load(open(f))
             p = d.get('project',{})
             comps = len(p.get('components',[]))
             binds = len(p.get('bindings',[]))
             acts = len(p.get('actions',[]))
             ok = comps >= 5 and binds >= 3 and acts >= 1
             print(f'{'OK' if ok else 'FAIL'} {f.split('/')[-1]}: {comps} comps, {binds} binds, {acts} acts')
         "`
      2. Count OK entries vs total
    Expected Result: All 6 scenarios show OK with ≥5 comps, ≥3 binds, ≥1 action
    Evidence: .omo/evidence/task-8-scenario-bindings.json
  ```

  **Evidence to Capture**:
  - [ ] Per-scenario binding/action counts
  - [ ] All 6 pass threshold

  **Commit**: YES
  - Message: `feat(examples): add bindings+actions to 6 V1 scenario samples`
  - Files: `examples/projects/v1/scenarios/*.hy`

- [ ] 9. **Verify ZIP package contents per §5 release gate**

  **What to do**:
  - Verify that a ZIP package exists (either from CI or manually built)
  - Check contents against `docs/07-release/release-gates-v1.md` §5:
    - Runtime binary and Qt DLLs (Windows) / libs (Linux)
    - Examples and scenario projects
    - Key documentation files
    - DEPENDENCY_REVIEW.md included
    - docs/user/ docs included
    - No accidental inclusion of build intermediates or .git/
  - Document findings as evidence
  - If no ZIP exists, document the expected contents and create placeholder entry

  **Must NOT do**:
  - Do NOT build the ZIP here — only verify/catalog
  - Do NOT ship build artifacts

  **Recommended Agent Profile**:
  - **Category**: `unspecified-high` — verification and cataloging
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2
  - **Blocks**: Task 10 (release assets)
  - **Blocked By**: Task 5 (DEPENDENCY_REVIEW.md needed in ZIP), Task 7 (docs/user/ needed in ZIP)

  **References**:
  - `docs/07-release/release-gates-v1.md` §5 — ZIP gate requirements
  - `.github/workflows/` — Check CI for ZIP build job

  **Acceptance Criteria**:
  - [ ] ZIP content verified against §5 checklist
  - [ ] All required files present
  - [ ] No forbidden artifacts present

  **QA Scenarios**:
  ```
  Scenario: Verify ZIP contents
    Tool: Bash
    Steps:
      1. `ls -la build/dist/*.zip 2>/dev/null || echo "No ZIP found"`
      2. If ZIP exists: `unzip -l build/dist/huayan-*.zip | head -50`
      3. Check for: runtime binary, DEPENDENCY_REVIEW.md, docs/user/*, examples/*
      4. Check absences: no .git/, no build/ dirs
    Expected Result: ZIP matches §5 requirements
    Evidence: .omo/evidence/task-9-zip-contents.json
  ```

  **Evidence to Capture**:
  - [ ] ZIP listing
  - [ ] §5 compliance check

  **Commit**: NO (verification only, no code changes)

- [ ] 10. **Prepare release assets (release notes + tag)**

  **What to do**:
  - Create release notes draft based on:
    - Phase 1/2 achievements
    - Phase 2.5 additions
    - Phase 3 documentation deliverables
    - Key features merged since V0.1.0.0
    - Known limitations
  - Structure release notes in CHANGELOG-style format: Added / Changed / Fixed / Known Issues
  - Prepare git tag command: `git tag -a v1.0.0.0 -m "Huayan V1.0.0.0"`
  - Do NOT actually tag until Final Verification Wave approves

  **Must NOT do**:
  - Do NOT create the tag yet (tagging is last step after verification)
  - Do NOT create a GitHub Release — only prepare assets

  **Recommended Agent Profile**:
  - **Category**: `writing` — release documentation
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2
  - **Blocks**: Nothing (tagging deferred to Final Wave)
  - **Blocked By**: Task 4 (PR #621 merge log used for release notes)

  **References**:
  - `docs/07-release/release-gates-v1.md` — Full gate checklist
  - `CHANGELOG.md` or similar — If exists, follow format
  - `git log --oneline v0.1.0.0..HEAD` — Changes since V0.1

  **Acceptance Criteria**:
  - [ ] Release notes draft written
  - [ ] Covers: Added, Changed, Fixed, Known Issues
  - [ ] Tag command ready

  **QA Scenarios**:
  ```
  Scenario: Verify release notes draft
    Tool: Bash
    Steps:
      1. `test -f docs/CHANGELOG.md && head -30 docs/CHANGELOG.md || echo "CHANGELOG.md missing"`
      2. `grep -q "v1.0.0.0" docs/CHANGELOG.md || echo "V1.0.0.0 entry not yet in CHANGELOG"`
    Expected Result: Release notes exist, reference V1.0.0.0
    Evidence: .omo/evidence/task-10-release-assets.json
  ```

  **Evidence to Capture**:
  - [ ] Release notes entry
  - [ ] Tag command

  **Commit**: YES
  - Message: `chore(release): add V1.0.0.0 release notes`
  - Files: `docs/CHANGELOG.md`

- [ ] 11. **Run full validation with validate_v1_0_0.py**

  **What to do**:
  - Ensure all prerequisite tasks are complete (governance closed, PRs merged, DEPENDENCY_REVIEW.md exists, docs/user/ populated, scenarios updated)
  - Ensure build is current: `cmake --build build --parallel`
  - Run: `python3 tools/validation/validate_v1_0_0.py --build-dir build`
  - For each FAIL, capture the specific error and determine if it's:
    - A real blocker (must fix)
    - A configuration issue (fix path/flag)
    - A known limitation (document with justification)
  - Collate all results into evidence file
  - If all passes, the plan is ready for Final Verification Wave

  **Must NOT do**:
  - Do NOT skip failures — each must be investigated
  - Do NOT modify the validation script to make tests pass

  **Recommended Agent Profile**:
  - **Category**: `deep` — investigation-heavy, needs to interpret failures
  - **Skills**: none needed

  **Parallelization**:
  - **Can Run In Parallel**: NO (sequential — requires all Wave 1+2 tasks done)
  - **Parallel Group**: Wave 2
  - **Blocks**: Nothing (but Final Wave depends on this)
  - **Blocked By**: Task 5 (DEPENDENCY_REVIEW.md), Task 6 (validate_v1_0_0.py), Task 7 (docs/user/), Task 8 (scenario bindings), Task 9 (ZIP verify)

  **References**:
  - `tools/validation/validate_v1_0_0.py` — The validation script
  - `docs/07-release/release-gates-v1.md` — Source of truth for gates
  - `tools/validation/Invoke-MvpRegression.ps1` — Reference validation pattern

  **Acceptance Criteria**:
  - [ ] `python3 tools/validation/validate_v1_0_0.py --build-dir build` exits 0
  - [ ] All 9 sections report PASS
  - [ ] All failures (if any) documented with root cause

  **QA Scenarios**:
  ```
  Scenario: Run full validation
    Tool: Bash
    Steps:
      1. `python3 tools/validation/validate_v1_0_0.py --build-dir build 2>&1`
      2. Exit code must be 0
      3. Output must show PASS for all 9 sections
    Expected Result: All 9 sections PASS, exit code 0
    Evidence: .omo/evidence/task-11-validation-results.json
  ```

  **Evidence to Capture**:
  - [ ] Script output
  - [ ] Per-section PASS/FAIL

---

## Commit Strategy

> Tasks 3 (merge PR #650) and 4 (merge PR #621) use `gh pr merge` — merge commits handled automatically.
> Task 9 is verification-only (no code changes) — no manual commit needed.

- **1-2**: `docs(governance): close N governance issues with document references`
- **5**: `docs(security): add DEPENDENCY_REVIEW.md`
- **6**: `feat(validation): add validate_v1_0_0.py for release gate verification`
- **7**: `docs(user): populate docs/user/ with quick-start and sample-projects`
- **8**: `feat(examples): add bindings+actions to 6 V1 scenario samples`
- **10**: `chore(release): add V1.0.0.0 release notes`
- **11**: `chore(release): run full validation`
- **Tag**: `git tag -a v1.0.0.0 -m "Huayan V1.0.0.0"` (after Final Wave approval)

---

## Final Verification Wave

> 4 review agents run in PARALLEL. ALL must APPROVE. Present consolidated results to user and get explicit "okay" before completing.
>
> **Do NOT auto-proceed after verification. Wait for user's explicit approval before marking work complete.**
> **Never mark F1-F4 as checked before getting user's okay.** Rejection or user feedback -> fix -> re-run -> present again -> wait for okay.

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file, curl endpoint, run command). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found. Check evidence files exist in .omo/evidence/. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality Review** — `unspecified-high`
  Run `cmake --build build --parallel` + `ctest --test-dir build --output-on-failure`. Review all changed files for: `auto`/casts that suppress type safety, empty catch blocks, dead code / commented-out code, AI slop (over-abstraction, generic names like `data`/`result`/`item`/`temp`), and unused includes/imports.
  Output: `Build [PASS/FAIL] | Tests [N pass/N fail] | Encoding [PASS/FAIL] | Files [N clean/N issues] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high` (+ `qt-cmake-qml-debug` skill if Runtime/Designer interaction needed)
  Start from clean state. Execute EVERY QA scenario from EVERY task — follow exact steps, capture evidence. Test cross-task integration (features working together, not isolation). Test edge cases: empty state, invalid input, rapid actions. Save to `.omo/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | Edge Cases [N tested] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built (no missing), nothing beyond spec was built (no creep). Check "Must NOT do" compliance. Detect cross-task contamination: Task N touching Task M's files. Flag unaccounted changes.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | Unaccounted [CLEAN/N files] | VERDICT`

---

## Success Criteria

### Verification Commands
```bash
gh issue list --milestone "V0.1.0.0" --state open  # Expected: 0 issues
gh pr list --state open                              # Expected: empty list (or only unrelated)
python3 -c "
import json, glob
for f in glob.glob('examples/projects/v1/scenarios/*.hy'):
    d = json.load(open(f))
    p = d.get('project',{})
    binds = len(p.get('bindings',[]))
    acts = len(p.get('actions',[]))
    assert binds >= 3, f'{f}: {binds} bindings < 3'
    assert acts >= 1, f'{f}: {acts} actions < 1'
    print(f'{f}: OK ({binds} bindings, {acts} actions)')
"
test -f DEPENDENCY_REVIEW.md && test -f docs/user/quick-start-from-package-v1.md && test -f docs/user/sample-projects-v1.md
python3 tools/validation/validate_v1_0_0.py --build-dir build  # Expected: all checks pass
```

### Final Checklist
- [ ] All governance issues closed with references
- [ ] All `needs-version-remap` issues triaged and closed
- [ ] PR #650 merged, source branch deleted
- [ ] PR #621 merged, source branch deleted
- [ ] DEPENDENCY_REVIEW.md exists
- [ ] docs/user/ populated
- [ ] validate_v1_0_0.py exists and passes
- [ ] 6 scenario samples each have ≥3 bindings + ≥1 action
- [ ] ZIP package verified against §5 gate
- [ ] V1.0.0.0 tagged
