# Water Plant Project File Fix Plan

## TL;DR
> **Quick Summary**: Fix water-plant-demo.hy project file structure to match system expectations. The current file is missing required binding models and uses incorrect component type name.
> 
> **Deliverables**: 
> - Fixed water-plant-demo.hy file
> - Verified runtime loading
> - Screencast showing correct interface
> 
> **Estimated Effort**: Short
> **Parallel Execution**: YES - 2 tasks
> **Critical Path**: Task 1 → Task 2

---

## Context

### Original Request
User requested a 1:1 pixel-perfect replication of the water plant automation system reference image.

### Interview Summary
**Key Discussions**:
- Reference image "1.jpeg" shows water plant monitoring system
- User wants strict replication, no custom design
- Previous attempts failed due to incorrect project file structure

**Research Findings**:
- Mining template (mining-deep-template.hy) uses correct structure
- System requires bindingModels and actionModels in items
- Component type must match actual QML component name (HyWaterPlantView)

---

## Work Objectives

### Core Objective
Create a working water plant project file that loads correctly in the runtime and displays the interface matching reference image "1.jpeg".

### Concrete Deliverables
- [ ] Fixed `water-plant-demo.hy` file with correct structure
- [ ] Verified runtime loading with no errors
- [ ] Screencast showing correct interface

### Definition of Done
- [ ] `water-plant-demo.hy` loads successfully in runtime
- [ ] Interface matches reference image "1.jpeg" exactly
- [ ] All data bindings work correctly

### Must Have
- Correct project file structure matching mining template
- Proper binding models for all data points
- Correct component type name (HyWaterPlantView)

### Must NOT Have
- Any custom design elements
- Unnecessary fields in project file
- Incorrect binding model structure

---

## Verification Strategy

### Test Decision
- **Infrastructure exists**: YES (testing framework)
- **Automated tests**: NO (this is a configuration fix)
- **Framework**: None (manual verification)

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.

- **Frontend/UI**: Use Playwright (playwright skill) - Navigate, interact, assert DOM, screenshot
- **TUI/CLI**: Use interactive_bash (tmux) - Run command, send keystrokes, validate output

---

## Execution Strategy

### Parallel Execution Waves

```
Wave 1 (Start Immediately):
├── Task 1: Fix water-plant-demo.hy structure
└── Task 2: Verify runtime loading and capture screencast

Wave FINAL (After ALL tasks - 2 parallel reviews):
├── Task F1: Plan compliance audit (oracle)
└── Task F2: UI verification (visual-engineering)
```

### Dependency Matrix

- **1**: - 2
- **2**: 1

### Agent Dispatch Summary

- **1**: **1** - T1 → `quick`
- **2**: **1** - T2 → `ultrabrain`
- **FINAL**: **2** - F1 → `oracle`, F2 → `visual-engineering`

---

## TODOs

- [ ] 1. Fix water-plant-demo.hy structure

  **What to do**:
  - Update project file to match mining template structure
  - Add required bindingModels for all data points
  - Correct component type to "HyWaterPlantView"
  
  **Must NOT do**:
  - Add any custom design elements
  - Change component implementation
  
  **Recommended Agent Profile**:
  > **Category**: `quick`
  > **Why**: Simple file structure fix
  
  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: Task 2
  - **Blocked By**: None (can start immediately)
  
  **References**:
  - `examples/projects/v1/mining-deep-template.hy`: Correct project file structure
  - `shared/qml/app/HyWaterPlantView.qml`: Correct component name
  
  **Acceptance Criteria**:
  - [ ] File loads without "legacy format" error
  - [ ] Contains all required bindingModels
  
  **QA Scenarios**:
  ```
  Scenario: Project file loads correctly
    Tool: bash
    Preconditions: Runtime is built and ready
    Steps:
      1. Run: build/bin/SCADARuntime --project examples/projects/v1/water-plant-demo.hy
      2. Verify no "legacy format" error in output
    Expected Result: "Loaded runtime project from ..."
    Failure Indicators: "legacy format" or "0 page(s)" in output
    Evidence: .omo/evidence/task-1-load-check.log
  ```

- [ ] 2. Verify runtime loading and capture screencast

  **What to do**:
  - Run runtime with fixed project file
  - Capture screencast showing correct interface
  
  **Must NOT do**:
  - Modify any component implementation
  - Add new features
  
  **Recommended Agent Profile**:
  > **Category**: `ultrabrain`
  > **Why**: Requires visual verification
  
  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Blocks**: None
  - **Blocked By**: Task 1
  
  **References**:
  - `docs/07-release/release-gates-v1.md`: Verification requirements
  
  **Acceptance Criteria**:
  - [ ] Runtime loads without errors
  - [ ] Screencast shows correct interface matching reference
  
  **QA Scenarios**:
  ```
  Scenario: Interface matches reference image
    Tool: bash
    Preconditions: Fixed project file exists
    Steps:
      1. Run: build/bin/SCADARuntime --project examples/projects/v1/water-plant-demo.hy --record v1_water_plant_demo.mp4
      2. Verify video shows correct interface
    Expected Result: Video matches reference image "1.jpeg" exactly
    Failure Indicators: Missing components or incorrect layout
    Evidence: .omo/evidence/task-2-screencast.mp4
  ```

---

## Final Verification Wave

- [ ] F1. **Plan compliance audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file, curl endpoint, run command). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found. Check evidence files exist in .omo/evidence/. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **UI verification** — `visual-engineering`
  Start from clean state. Execute EVERY QA scenario from EVERY task — follow exact steps, capture evidence. Test cross-task integration (features working together, not isolation). Test edge cases: empty state, invalid input, rapid actions. Save to `.omo/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | Edge Cases [N tested] | VERDICT`

---

## Commit Strategy

- **1**: `type(scope): desc` - file.ts, npm test

---

## Success Criteria

### Verification Commands
```bash
command  # Expected: output
```

### Final Checklist
- [ ] All "Must Have" present
- [ ] All "Must NOT Have" absent
- [ ] All tests pass
```