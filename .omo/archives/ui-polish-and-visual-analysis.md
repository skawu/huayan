# UI Polish and Visual Analysis Plan

## TL;DR

> **Quick Summary**: Create a comprehensive plan to polish the SCADA UI based on reference image "1.jpeg" and use Qwen3-VL for visual analysis. Focus on implementing process graphics (pipes, pumps, tanks) with data bindings, matching the reference water plant interface.
> 
> **Deliverables**: 
> - Enhanced HyWaterPlantView.qml with process graphics
> - Updated water-plant-demo.hy with proper component positions
> - Visual analysis report comparing current UI with reference
> - Validation scripts for the new UI elements
> 
> **Estimated Effort**: Medium
> **Parallel Execution**: YES - 3 waves
> **Critical Path**: Wave 1 (canvas setup) → Wave 2 (component integration) → Wave 3 (validation)

---

## Context

### Original Request
User wants to polish the UI to match the reference water plant SCADA interface (1.jpeg) and use Qwen3-VL for visual analysis.

### Interview Summary
**Key Discussions**:
- Reference image "1.jpeg" shows a water plant automation system with process graphics (pipes, pumps, tanks)
- Current UI uses generic dashboard cards (HyMetricCard, HyStatusCard) which don't match the reference
- User has switched to Qwen3-VL model for visual analysis
- Water-plant-demo.hy file has been fixed structurally but visual appearance still needs work

**Research Findings**:
- Reference image contains process flow elements, animated pipes, and specific color schemes
- Current shared components are generic cards without process graphics
- Qwen3-VL model is available for visual analysis
- Need to create a Canvas-based process view component

---

## Work Objectives

### Core Objective
Create a visually accurate water plant SCADA interface that matches the reference image "1.jpeg" using process graphics with data bindings.

### Concrete Deliverables
- HyWaterPlantView.qml: Canvas-based component for process graphics
- Enhanced water-plant-demo.hy: Proper positioning of components for water plant layout
- Visual analysis report: Comparison between current UI and reference image
- Validation scripts: For the new UI elements

### Definition of Done
- [ ] Reference image "1.jpeg" is visually matched
- [ ] All process elements (pipes, pumps, tanks) have data bindings
- [ ] Animated flow effects are working
- [ ] Qwen3-VL analysis confirms UI matches reference

### Must Have
- Process graphics (pipes, pumps, tanks) with data bindings
- Animated flow effects
- Color scheme matching reference image
- Proper component positioning

### Must NOT Have (Guardrails)
- Generic dashboard cards without process graphics
- Hardcoded values instead of data bindings
- Inconsistent color scheme with reference
- Unnecessary visual complexity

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
├── Task 1: Create HyWaterPlantView.qml canvas component [deep]
├── Task 2: Define process elements (pipes, pumps, tanks) [deep]
├── Task 3: Implement data binding for process elements [deep]
└── Task 4: Add animated flow effects [deep]

Wave 2 (After Wave 1 - component integration):
├── Task 5: Update water-plant-demo.hy with proper component positions [quick]
├── Task 6: Integrate HyWaterPlantView into runtime [deep]
├── Task 7: Add color scheme matching reference image [quick]
└── Task 8: Implement user interaction for process elements [deep]

Wave 3 (After Wave 2 - validation + refinement):
├── Task 9: Create visual analysis report using Qwen3-VL [quick]
├── Task 10: Run validation scripts [quick]
├── Task 11: Refine UI based on analysis results [deep]
└── Task 12: Final verification against reference image [quick]

Wave FINAL (After ALL tasks — 4 parallel reviews, then user okay):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality review (unspecified-high)
├── Task F3: Real manual QA (unspecified-high)
└── Task F4: Scope fidelity check (deep)
-> Present results -> Get explicit user okay

Critical Path: Task 1 → Task 2 → Task 3 → Task 4 → Task 5 → Task 6 → Task 7 → Task 8 → Task 9 → Task 10 → Task 11 → Task 12 → F1-F4 → user okay
Parallel Speedup: ~50% faster than sequential
Max Concurrent: 4 (Waves 1 & 2)
```

### Dependency Matrix

- **1-4**: - 5-8, 1
- **5-8**: 1-4 - 9-12, 2
- **9-12**: 5-8 - 13-16, 3
- **13-16**: 9-12 - 17-19, 4

### Agent Dispatch Summary

- **1**: **4** - T1 → `deep`, T2 → `deep`, T3 → `deep`, T4 → `deep`
- **2**: **4** - T5 → `quick`, T6 → `deep`, T7 → `quick`, T8 → `deep`
- **3**: **4** - T9 → `quick`, T10 → `quick`, T11 → `deep`, T12 → `quick`
- **4**: **4** - T13 → `deep`, T14 → `unspecified-high`, T15 → `deep`, T16 → `git`
- **FINAL**: **4** - F1 → `oracle`, F2 → `unspecified-high`, F3 → `unspecified-high`, F4 → `deep`

---

## TODOs

- [ ] 1. Create HyWaterPlantView.qml canvas component

  **What to do**:
  - Create a new QML component using Canvas for process graphics
  - Implement basic shapes for pipes, pumps, and tanks
  - Set up the basic structure for data binding

  **Must NOT do**:
  - Implement complex animations in this task
  - Use hardcoded values instead of data bindings

  **Recommended Agent Profile**:
  > **Category**: `visual-engineering`
    - Reason: This task requires visual design and QML implementation
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 1 (with Tasks 1-4)
  - **Blocks**: Tasks 5-8
  - **Blocked By**: None (can start immediately)

  **References**:
  - `shared/qml/components/` - Current shared components for reference
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project

  **Acceptance Criteria**:
  - [ ] Component created: `shared/qml/components/process/HyWaterPlantView.qml`
  - [ ] Basic canvas structure implemented
  - [ ] Basic shapes for pipes, pumps, and tanks defined

  **QA Scenarios**:
  \`\`\`
  Scenario: Basic component rendering
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
    Steps:
      1. Navigate to the water plant page
      2. Verify the component renders
    Expected Result: Component renders without errors
    Failure Indicators: Component not visible or error message in console
    Evidence: .omo/evidence/task-1-basic-rendering.png

  Scenario: Basic structure validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
    Steps:
      1. Inspect the component structure
      2. Verify basic shapes are present
    Expected Result: Basic shapes for pipes, pumps, and tanks are visible
    Failure Indicators: Missing shapes or incorrect structure
    Evidence: .omo/evidence/task-1-structure-validation.png
  \`\`\`

- [ ] 2. Define process elements (pipes, pumps, tanks)

  **What to do**:
  - Define the specific process elements needed for the water plant
  - Create data models for each element
  - Set up the visual properties for each element

  **Must NOT do**:
  - Connect data bindings in this task
  - Implement complex animations

  **Recommended Agent Profile**:
  > **Category**: `visual-engineering`
    - Reason: This task requires visual design and QML implementation
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 1 (with Tasks 1-4)
  - **Blocks**: Tasks 5-8
  - **Blocked By**: Task 1

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project

  **Acceptance Criteria**:
  - [ ] Process elements defined: pipes, pumps, tanks
  - [ ] Data models created for each element
  - [ ] Visual properties set for each element

  **QA Scenarios**:
  \`\`\`
  Scenario: Element definition validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
    Steps:
      1. Inspect the component structure
      2. Verify process elements are defined
    Expected Result: All process elements (pipes, pumps, tanks) are defined
    Failure Indicators: Missing process elements
    Evidence: .omo/evidence/task-2-element-validation.png

  Scenario: Visual properties validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
    Steps:
      1. Inspect the component visual properties
      2. Verify visual properties match reference
    Expected Result: Visual properties match reference image
    Failure Indicators: Incorrect visual properties
    Evidence: .omo/evidence/task-2-visual-properties.png
  \`\`\`

- [ ] 3. Implement data binding for process elements

  **What to do**:
  - Connect the process elements to data sources
  - Implement data binding for each element
  - Set up the data model for the water plant

  **Must NOT do**:
  - Implement complex animations in this task
  - Hardcode values instead of using data bindings

  **Recommended Agent Profile**:
  > **Category**: `deep`
    - Reason: This task requires complex data binding implementation
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 1 (with Tasks 1-4)
  - **Blocks**: Tasks 5-8
  - **Blocked By**: Task 2

  **References**:
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `shared/qml/theme/ThemeTokens.qml` - Current theme tokens for reference

  **Acceptance Criteria**:
  - [ ] Data binding implemented for all process elements
  - [ ] Data model set up for water plant
  - [ ] Data binding verified to work

  **QA Scenarios**:
  \`\`\`
  Scenario: Data binding validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
      - Data source is active
    Steps:
      1. Change data values
      2. Verify process elements update
    Expected Result: Process elements update when data changes
    Failure Indicators: Elements don't update when data changes
    Evidence: .omo/evidence/task-3-data-binding.png

  Scenario: Data model validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
    Steps:
      1. Inspect the data model
      2. Verify data model matches requirements
    Expected Result: Data model matches requirements
    Failure Indicators: Incorrect data model
    Evidence: .omo/evidence/task-3-data-model.png
  \`\`\`

- [ ] 4. Add animated flow effects

  **What to do**:
  - Implement animated flow effects for pipes
  - Add visual indicators for flow direction
  - Set up the animation parameters

  **Must NOT do**:
  - Implement complex interactions in this task
  - Hardcode animation parameters

  **Recommended Agent Profile**:
  > **Category**: `visual-engineering`
    - Reason: This task requires visual design and QML animation implementation
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 1 (with Tasks 1-4)
  - **Blocks**: Tasks 5-8
  - **Blocked By**: Task 3

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `shared/qml/components/` - Current shared components for reference

  **Acceptance Criteria**:
  - [ ] Animated flow effects implemented
  - [ ] Flow direction indicators added
  - [ ] Animation parameters set up

  **QA Scenarios**:
  \`\`\`
  Scenario: Animation validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
    Steps:
      1. Start the animation
      2. Verify flow effects
    Expected Result: Animated flow effects work as expected
    Failure Indicators: Animation not working or incorrect
    Evidence: .omo/evidence/task-4-animation.png

  Scenario: Flow direction validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
      - HyWaterPlantView component is included in the project
    Steps:
      1. Inspect the flow direction
      2. Verify direction matches reference
    Expected Result: Flow direction matches reference image
    Failure Indicators: Incorrect flow direction
    Evidence: .omo/evidence/task-4-flow-direction.png
  \`\`\`

- [ ] 5. Update water-plant-demo.hy with proper component positions

  **What to do**:
  - Update the water-plant-demo.hy file with proper component positions
  - Set up the layout for the water plant interface
  - Position components to match the reference image

  **Must NOT do**:
  - Change the component types in this task
  - Add new components

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick updates to a JSON file
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 5-8)
  - **Blocks**: Tasks 9-12
  - **Blocked By**: Task 4

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements

  **Acceptance Criteria**:
  - [ ] Component positions updated
  - [ ] Layout matches reference image
  - [ ] Project file validated

  **QA Scenarios**:
  \`\`\`
  Scenario: Component position validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Inspect the component positions
      2. Verify positions match reference
    Expected Result: Component positions match reference image
    Failure Indicators: Incorrect component positions
    Evidence: .omo/evidence/task-5-component-positions.png

  Scenario: Layout validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Inspect the layout
      2. Verify layout matches reference
    Expected Result: Layout matches reference image
    Failure Indicators: Incorrect layout
    Evidence: .omo/evidence/task-5-layout.png
  \`\`\`

- [ ] 6. Integrate HyWaterPlantView into runtime

  **What to do**:
  - Integrate the HyWaterPlantView component into the runtime
  - Update the runtime to use the new component
  - Set up the component for the water plant page

  **Must NOT do**:
  - Change the runtime architecture in this task
  - Add new features to the runtime

  **Recommended Agent Profile**:
  > **Category**: `deep`
    - Reason: This task requires deep integration into the runtime
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 2 (with Tasks 5-8)
  - **Blocks**: Tasks 9-12
  - **Blocked By**: Task 5

  **References**:
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project
  - `src/runtime/` - Runtime source code for reference
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements

  **Acceptance Criteria**:
  - [ ] HyWaterPlantView integrated into runtime
  - [ ] Component set up for water plant page
  - [ ] Integration verified

  **QA Scenarios**:
  \`\`\`
  Scenario: Component integration validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Navigate to the water plant page
      2. Verify HyWaterPlantView is present
    Expected Result: HyWaterPlantView is present and working
    Failure Indicators: Component not present or not working
    Evidence: .omo/evidence/task-6-integration.png

  Scenario: Page setup validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Inspect the page setup
      2. Verify setup matches requirements
    Expected Result: Page setup matches requirements
    Failure Indicators: Incorrect page setup
    Evidence: .omo/evidence/task-6-page-setup.png
  \`\`\`

- [ ] 7. Add color scheme matching reference image

  **What to do**:
  - Update the color scheme to match the reference image
  - Set up the color tokens for the water plant interface
  - Apply the color scheme to the process elements

  **Must NOT do**:
  - Change the color scheme for other interfaces
  - Hardcode colors instead of using tokens

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick updates to color tokens
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 2 (with Tasks 5-8)
  - **Blocks**: Tasks 9-12
  - **Blocked By**: Task 6

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `shared/qml/theme/ThemeTokens.qml` - Current theme tokens for reference
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements

  **Acceptance Criteria**:
  - [ ] Color scheme updated to match reference
  - [ ] Color tokens set up
  - [ ] Color scheme applied to process elements

  **QA Scenarios**:
  \`\`\`
  Scenario: Color scheme validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Inspect the color scheme
      2. Verify colors match reference
    Expected Result: Color scheme matches reference image
    Failure Indicators: Incorrect color scheme
    Evidence: .omo/evidence/task-7-color-scheme.png

  Scenario: Color token validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Inspect the color tokens
      2. Verify tokens are set up correctly
    Expected Result: Color tokens are set up correctly
    Failure Indicators: Incorrect color tokens
    Evidence: .omo/evidence/task-7-color-tokens.png
  \`\`\`

- [ ] 8. Implement user interaction for process elements

  **What to do**:
  - Implement user interaction for process elements
  - Add click/tap handlers for process elements
  - Set up the interaction feedback

  **Must NOT do**:
  - Implement complex interactions in this task
  - Hardcode interaction behavior

  **Recommended Agent Profile**:
  > **Category**: `deep`
    - Reason: This task requires deep implementation of user interactions
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 2 (with Tasks 5-8)
  - **Blocks**: Tasks 9-12
  - **Blocked By**: Task 7

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `shared/qml/components/` - Current shared components for reference

  **Acceptance Criteria**:
  - [ ] User interaction implemented for process elements
  - [ ] Click/tap handlers added
  - [ ] Interaction feedback set up

  **QA Scenarios**:
  \`\`\`
  Scenario: Interaction validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Interact with process elements
      2. Verify interaction feedback
    Expected Result: Interaction feedback works as expected
    Failure Indicators: No interaction feedback
    Evidence: .omo/evidence/task-8-interaction.png

  Scenario: Handler validation
    Tool: Playwright
    Preconditions: 
      - Runtime started with water-plant-demo.hy project
    Steps:
      1. Inspect the interaction handlers
      2. Verify handlers work correctly
    Expected Result: Interaction handlers work correctly
    Failure Indicators: Incorrect interaction handlers
    Evidence: .omo/evidence/task-8-handlers.png
  \`\`\`

- [ ] 9. Create visual analysis report using Qwen3-VL

  **What to do**:
  - Use Qwen3-VL to analyze the current UI against the reference
  - Generate a detailed visual analysis report
  - Identify gaps between current UI and reference

  **Must NOT do**:
  - Make changes to the UI in this task
  - Hardcode analysis results

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick analysis using Qwen3-VL
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3 (with Tasks 9-12)
  - **Blocks**: Tasks 11-12
  - **Blocked By**: Task 8

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project

  **Acceptance Criteria**:
  - [ ] Visual analysis report created
  - [ ] Gaps between current UI and reference identified
  - [ ] Report validated

  **QA Scenarios**:
  \`\`\`
  Scenario: Analysis report validation
    Tool: Playwright
    Preconditions: 
      - Qwen3-VL model is available
    Steps:
      1. Generate the visual analysis report
      2. Verify report contents
    Expected Result: Visual analysis report is accurate
    Failure Indicators: Inaccurate analysis report
    Evidence: .omo/evidence/task-9-analysis-report.png

  Scenario: Gap identification validation
    Tool: Playwright
    Preconditions: 
      - Qwen3-VL model is available
    Steps:
      1. Inspect the gap identification
      2. Verify gaps are correctly identified
    Expected Result: Gaps are correctly identified
    Failure Indicators: Incorrect gap identification
    Evidence: .omo/evidence/task-9-gap-identification.png
  \`\`\`

- [ ] 10. Run validation scripts

  **What to do**:
  - Run the validation scripts for the new UI elements
  - Verify all acceptance criteria are met
  - Generate validation report

  **Must NOT do**:
  - Make changes to the UI in this task
  - Hardcode validation results

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick validation using existing scripts
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: YES
  - **Parallel Group**: Wave 3 (with Tasks 9-12)
  - **Blocks**: Tasks 11-12
  - **Blocked By**: Task 9

  **References**:
  - `tools/validation/validate_v1_0_0.py` - Existing validation scripts
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project

  **Acceptance Criteria**:
  - [ ] Validation scripts run successfully
  - [ ] All acceptance criteria met
  - [ ] Validation report generated

  **QA Scenarios**:
  \`\`\`
  Scenario: Script execution validation
    Tool: Playwright
    Preconditions: 
      - Validation scripts are available
    Steps:
      1. Run the validation scripts
      2. Verify script execution
    Expected Result: Validation scripts run successfully
    Failure Indicators: Script execution fails
    Evidence: .omo/evidence/task-10-script-execution.png

  Scenario: Criteria validation
    Tool: Playwright
    Preconditions: 
      - Validation scripts are available
    Steps:
      1. Inspect the validation results
      2. Verify all criteria are met
    Expected Result: All criteria are met
    Failure Indicators: Criteria not met
    Evidence: .omo/evidence/task-10-criteria.png
  \`\`\`

- [ ] 11. Refine UI based on analysis results

  **What to do**:
  - Refine the UI based on the visual analysis results
  - Address the identified gaps
  - Improve the visual appearance

  **Must NOT do**:
  - Make changes beyond the identified gaps
  - Hardcode changes without analysis

  **Recommended Agent Profile**:
  > **Category**: `deep`
    - Reason: This task requires deep refinement based on analysis
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 3 (with Tasks 9-12)
  - **Blocks**: Task 12
  - **Blocked By**: Task 10

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project

  **Acceptance Criteria**:
  - [ ] UI refined based on analysis results
  - [ ] Identified gaps addressed
  - [ ] Visual appearance improved

  **QA Scenarios**:
  \`\`\`
  Scenario: Gap resolution validation
    Tool: Playwright
    Preconditions: 
      - Visual analysis report is available
    Steps:
      1. Inspect the gap resolution
      2. Verify gaps are addressed
    Expected Result: Gaps are addressed
    Failure Indicators: Gaps not addressed
    Evidence: .omo/evidence/task-11-gap-resolution.png

  Scenario: Visual improvement validation
    Tool: Playwright
    Preconditions: 
      - Visual analysis report is available
    Steps:
      1. Inspect the visual improvements
      2. Verify improvements match reference
    Expected Result: Visual improvements match reference
    Failure Indicators: Improvements don't match reference
    Evidence: .omo/evidence/task-11-visual-improvement.png
  \`\`\`

- [ ] 12. Final verification against reference image

  **What to do**:
  - Final verification of the UI against the reference image
  - Ensure all requirements are met
  - Generate final verification report

  **Must NOT do**:
  - Make changes to the UI in this task
  - Hardcode verification results

  **Recommended Agent Profile**:
  > **Category**: `quick`
    - Reason: This task requires quick final verification
  > **Skills**: [`frontend-design`, `ui-ux-pro-max`]
    - `frontend-design`: For visual design principles and implementation guidance
    - `ui-ux-pro-max`: For industrial SCADA design patterns and best practices

  **Parallelization**:
  - **Can Run In Parallel**: NO
  - **Parallel Group**: Wave 3 (with Tasks 9-12)
  - **Blocks**: F1-F4
  - **Blocked By**: Task 11

  **References**:
  - `1.jpeg` - Reference water plant SCADA interface
  - `docs/02-roadmap/v1.0.0.0-roadmap.md` - Project roadmap for UI requirements
  - `examples/projects/v1/water-plant-demo.hy` - Current water plant demo project

  **Acceptance Criteria**:
  - [ ] Final verification against reference image
  - [ ] All requirements met
  - [ ] Final verification report generated

  **QA Scenarios**:
  \`\`\`
  Scenario: Reference verification
    Tool: Playwright
    Preconditions: 
      - Reference image is available
    Steps:
      1. Compare UI with reference image
      2. Verify match
    Expected Result: UI matches reference image
    Failure Indicators: UI doesn't match reference
    Evidence: .omo/evidence/task-12-reference-verification.png

  Scenario: Requirement validation
    Tool: Playwright
    Preconditions: 
      - Requirements are available
    Steps:
      1. Inspect the requirements
      2. Verify all requirements are met
    Expected Result: All requirements are met
    Failure Indicators: Requirements not met
    Evidence: .omo/evidence/task-12-requirement-validation.png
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

- **1**: `feat(ui): polish water plant SCADA interface` - shared/qml/components/process/HyWaterPlantView.qml, examples/projects/v1/water-plant-demo.hy

---

## Success Criteria

### Verification Commands
```bash
python tools/validation/validate_v1_0_0.py --build-dir build
```

### Final Checklist
- [ ] All "Must Have" present
- [ ] All "Must NOT Have" absent
- [ ] All validation scripts pass
- [ ] Visual analysis report confirms UI matches reference
- [ ] Final verification wave approved