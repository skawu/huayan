# Fix oh-my-openagent.json Configuration

## TL;DR

> **Quick Summary**: Create a work plan to fix the oh-my-openagent.json configuration file so that /start-work works correctly. The current configuration is empty, causing model resolution failures.
> 
> **Deliverables**: 
> - Fixed oh-my-openagent.json with proper model mappings
> - Verification that /start-work works
> 
> **Estimated Effort**: Quick
> **Parallel Execution**: YES - 2 waves
> **Critical Path**: Wave 1 (config fix) → Wave 2 (verification)

---

## Context

### Original Request
User wants /start-work to work correctly without model errors.

### Interview Summary
**Key Discussions**:
- Current oh-my-openagent.json is empty (`{}`)
- Plugin tries to use `anthropic/claude-sonnet-4-6` which isn't available
- Need to configure proper model mappings for all agent types

**Research Findings**:
- The config file should map all agent types to available models
- `opencode/deepseek-v4-flash-free` is available and should be used
- The file is at `~/.config/opencode/oh-my-openagent.json`

---

## Work Objectives

### Core Objective
Fix the oh-my-openagent.json configuration so that /start-work works correctly.

### Concrete Deliverables
- Fixed oh-my-openagent.json with proper model mappings
- Verified that /start-work works

### Definition of Done
- [ ] oh-my-openagent.json contains proper model mappings
- [ ] /start-work executes without model errors
- [ ] All agent types are properly configured

### Must Have
- Proper model mappings for sisyphus, sisyphus-junior, atlas, prometheus
- Proper category mappings for all 10 categories
- File must be valid JSON

### Must NOT Have (Guardrails)
- Empty configuration file
- Mappings to unavailable models
- Invalid JSON format

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: YES
- **Automated tests**: YES (TDD)
- **Framework**: CTest + Python validation scripts

### QA Policy
Every task MUST include agent-executed QA scenarios.

- **Frontend/UI**: Use Playwright (playwright skill) - Navigate, interact, assert DOM, screenshot
- **TUI/CLI**: Use interactive_bash (tmux) - Run command, send keystrokes, validate output
- **API/Backend**: Use Bash (curl) - Send requests, assert status + response fields
- **Library/Module**: Use Bash (bun/node REPL) - Import, call functions, compare output

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately - foundation + scaffolding):
├── Task 1: Create fixed oh-my-openagent.json [quick]

Wave 2 (After Wave 1 - verification):
├── Task 2: Verify /start-work works [quick]
└── Task 3: Run validation script [quick]

Wave FINAL (After ALL tasks — 4 parallel reviews, then user okay):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality review (unspecified-high)
├── Task F3: Real manual QA (unspecified-high)
└── Task F4: Scope fidelity check (deep)
-> Present results -> Get explicit user okay

Critical Path: Task 1 → Task 2 → Task 3 → F1-F4 → user okay
Parallel Speedup: ~100% faster than sequential
Max Concurrent: 1 (Wave 1)
```

### Dependency Matrix

- **1**: - 2, 1
- **2**: 1 - 3, 2
- **3**: 2 - 4, 3

### Agent Dispatch Summary

- **1**: **1** - T1 → `quick`
- **2**: **2** - T2 → `quick`, T3 → `quick`
- **FINAL**: **4** - F1 → `oracle`, F2 → `unspecified-high`, F3 → `unspecified-high`, F4 → `deep`

---

## TODOs

- [ ] 1. Create fixed oh-my-openagent.json

  **What to do**:
  - Write a proper oh-my-openagent.json configuration file
  - Map all agent types to available models
  - Map all categories to available models

  **Must NOT do**:
  - Use unavailable models
  - Leave any agent type unmapped

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick configuration file update
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 1 (with Tasks 1)
  - **Blocks**: Tasks 2-3
  - **Blocked By**: None (can start immediately)

  **References**:
  - `~/.config/opencode/oh-my-openagent.json` - Current config file
  - `docs/05-ai-project-os/ai-development-standard.md` - Project development standards

  **Acceptance Criteria**:
  - [ ] Proper model mappings added for sisyphus, sisyphus-junior, atlas, prometheus
  - [ ] Proper category mappings added for all 10 categories
  - [ ] File is valid JSON

  **QA Scenarios**:
  \`\`\`
  Scenario: Config file validation
    Tool: Bash
    Preconditions: 
      - Config file is written
    Steps:
      1. Validate JSON format
      2. Verify all required fields exist
    Expected Result: Config file is valid JSON
    Failure Indicators: Invalid JSON format
    Evidence: .omo/evidence/task-1-config-validation.png

  Scenario: Model mapping validation
    Tool: Bash
    Preconditions: 
      - Config file is written
    Steps:
      1. Check model mappings
      2. Verify all agent types are mapped
    Expected Result: All agent types are mapped to available models
    Failure Indicators: Missing or incorrect mappings
    Evidence: .omo/evidence/task-1-model-mapping.png
  \`\`\`

- [ ] 2. Verify /start-work works

  **What to do**:
  - Run /start-work to verify it works
  - Check for model errors
  - Verify execution starts correctly

  **Must NOT do**:
  - Modify the codebase in this task
  - Skip verification steps

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick verification
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 2 (with Tasks 2-3)
  - **Blocks**: Task 3
  - **Blocked By**: Task 1

  **References**:
  - `docs/05-ai-project-os/ai-development-standard.md` - Project development standards
  - `docs/07-release/release-gates-v1.md` - Release gates

  **Acceptance Criteria**:
  - [ ] /start-work executes without model errors
  - [ ] Execution starts correctly
  - [ ] No model resolution failures

  **QA Scenarios**:
  \`\`\`
  Scenario: /start-work execution
    Tool: Bash
    Preconditions: 
      - Config file is fixed
    Steps:
      1. Run /start-work
      2. Verify execution
    Expected Result: /start-work executes without errors
    Failure Indicators: Model errors or execution failures
    Evidence: .omo/evidence/task-2-start-work.png

  Scenario: Model resolution validation
    Tool: Bash
    Preconditions: 
      - Config file is fixed
    Steps:
      1. Check model resolution
      2. Verify correct models are used
    Expected Result: Correct models are used
    Failure Indicators: Incorrect model resolution
    Evidence: .omo/evidence/task-2-model-resolution.png
  \`\`\`

- [ ] 3. Run validation script

  **What to do**:
  - Run the validation script to verify all requirements
  - Check for any remaining issues
  - Generate validation report

  **Must NOT do**:
  - Modify the codebase in this task
  - Skip verification steps

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick validation
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 2 (with Tasks 2-3)
  - **Blocks**: F1-F4
  - **Blocked By**: Task 2

  **References**:
  - `tools/validation/validate_v1_0_0.py` - Validation script
  - `docs/05-ai-project-os/ai-development-standard.md` - Project development standards

  **Acceptance Criteria**:
  - [ ] Validation script runs successfully
  - [ ] All requirements are met
  - [ ] Validation report generated

  **QA Scenarios**:
  \`\`\`
  Scenario: Validation script execution
    Tool: Bash
    Preconditions: 
      - Validation script is available
    Steps:
      1. Run validation script
      2. Verify execution
    Expected Result: Validation script runs successfully
    Failure Indicators: Script execution fails
    Evidence: .omo/evidence/task-3-validation-script.png

  Scenario: Requirement validation
    Tool: Bash
    Preconditions: 
      - Validation script is available
    Steps:
      1. Check validation results
      2. Verify all requirements are met
    Expected Result: All requirements are met
    Failure Indicators: Requirements not met
    Evidence: .omo/evidence/task-3-requirement-validation.png
  \`\`\`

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
  Run `tsc --noEmit` + linter + `bun test`. Review all changed files for: `as any`/`@ts-ignore`, empty catches, console.log in prod, commented-out code, unused imports. Check AI slop: excessive comments, over-abstraction, generic names (data/result/item/temp).
  Output: `Build [PASS/FAIL] | Lint [PASS/FAIL] | Tests [N pass/N fail] | Files [N clean/N issues] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high` (+ `playwright` skill if UI)
  Start from clean state. Execute EVERY QA scenario from EVERY task — follow exact steps, capture evidence. Test cross-task integration (features working together, not isolation). Test edge cases: empty state, invalid input, rapid actions. Save to `.omo/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | Edge Cases [N tested] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built (no missing), nothing beyond spec was built (no creep). Check "Must NOT do" compliance. Detect cross-task contamination: Task N touching Task M's files. Flag unaccounted changes.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | Unaccounted [CLEAN/N files] | VERDICT`

---

## Commit Strategy

- **1**: `fix(config): fix oh-my-openagent.json model mappings` - ~/.config/opencode/oh-my-openagent.json

---

## Success Criteria

### Verification Commands
```bash
/start-work
```

### Final Checklist
- [ ] oh-my-openagent.json contains proper model mappings
- [ ] /start-work executes without model errors
- [ ] All validation tests pass
- [ ] Final verification wave approved