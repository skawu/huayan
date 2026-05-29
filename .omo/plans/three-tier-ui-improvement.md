# Three-Tier UI Improvement

## TL;DR

> **Quick Summary**: Upgrade Huayan Runtime visualization to competitive parity — sidebar navigation replacing keyboard switching, SVG equipment components replacing rectangle-based components, P&ID process diagrams with generic engine + 6 baseline instances, interactive trend charts, video layout enhancement — all QML-only with QA scenario verification.
>
> **Deliverables**:
> - SVG-based equipment component replacements (HyPump/HyValve/HyTank/HyMotor/HyFan/HyCompressor)
> - Generic P&ID process flow rendering engine + 6 baseline scene instances
> - Sidebar navigation replacing keyboard 1-6 page switching
> - Interactive multi-curve trend chart component
> - Video panel layout enhancement (split switching, status indicators)
> - resources.qrc and qmldir updates
>
> **Estimated Effort**: Large
> **Parallel Execution**: YES - 4 waves + final
> **Critical Path**: SVG components (Wave 1) → P&ID engine (Wave 2) → P&ID instances (Wave 4)

---

## Context

### Original Request & Interview Summary

**Core Objective**: Upgrade Huayan Runtime UI to competitive parity based on 32 competitor screenshots from WinCC/Ignition/宝信/Intouch/龙软

### Key Decisions

| Decision | Choice |
|----------|--------|
| Sidebar navigation | REPLACE keyboard 1-6 page switching |
| SVG components | REPLACE existing rectangle-based HyPump/HyValve/HyTank/HyMotor |
| P&ID diagrams | Generic rendering engine first, then 6 baseline instances |
| Video enhancement | UI layout enhancement only (no RTSP/RTMP, no real video) |
| Trend chart | Full interactive (multi-curve + time range + zoom + legend) |
| Testing | QA scenario verification only, no unit tests |

### Scope

**IN**: Sidebar nav, SVG device components (replacements), P&ID engine + instances, interactive trend, video layout UI, qrc/qmldir updates

**OUT**: Designer integration, C++ backend changes, .hy project file modifications, third-party charting libraries, RTSP/RTMP video streaming, responsive layout, theme switching

### Metis & Oracle Review
- 9 critical questions identified and answered
- 6 documentation gaps fixed (Oracle phase 1 NO-GO → resolved)

---

## Verification Strategy

> **ZERO HUMAN INTERVENTION** — ALL verification via agent-executed QA scenarios.

### Test Decision
- **Infrastructure exists**: NO (no QML test framework)
- **Automated tests**: None
- **Verification**: QA scenario only — launch Runtime, verify component properties, take screenshots

### QA Policy
Every task MUST include agent-executed QA scenarios. Evidence saved to `.omo/evidence/task-{N}-{scenario-slug}.{ext}`.
- **Runtime UI**: Launch SCADARuntime, load specific .hy project, navigate to page, check component renders with mock data
- **Component props**: Verify QML property values (isRunning, currentState, etc.)
- **Visual**: Screenshot comparison for new components

---

## Execution Strategy

### Parallel Waves

```
Wave 1 (Foundation — SVG replacements):
├── Task 1: SVG HyPump replacement (depends: existing HyPump API analysis)
├── Task 2: SVG HyValve replacement (parallel with 1)
├── Task 3: SVG HyTank replacement (parallel with 1)
├── Task 4: SVG HyMotor replacement (parallel with 1)
├── Task 5: SVG HyFan (new component, parallel with 1)
├── Task 6: SVG HyCompressor (new component, parallel with 1)
└── Task 7: Shared SVG pipe/connector components (parallel with 1)

Wave 2 (Core engine — P&ID + Trend + Video):
├── Task 8: P&ID generic rendering engine
│   (Canvas-based — reads node/edge data model, renders device icons + pipes + data overlays)
├── Task 9: P&ID data model definition + test scenes
├── Task 10: Interactive trend chart (multi-curve + time range + zoom + legend)
├── Task 11: HyCamera video layout enhancement (split 1/4/9 + status indicators)

Wave 3 (Navigation — Sidebar):
├── Task 12: Sidebar navigation component
│   (replaces keyboard 1-6 page switching, reads from .hy pages[])
├── Task 13: Integrate sidebar into HyRuntimeScene (remove keyboard bindings)
├── Task 14: Remove old keyboard 1-6 shortcut code from HyRuntimeWindow

Wave 4 (P&ID instances — 6 baselines):
├── Task 15: Conveyor-line P&ID scene
├── Task 16: Pump-station P&ID scene
├── Task 17: Silo-storage P&ID scene
├── Task 18: Video-joint P&ID scene
├── Task 19: Power-environment P&ID scene
├── Task 20: Air-compressor P&ID scene

Wave FINAL (Verification):
├── Task F1: Plan compliance audit (oracle)
├── Task F2: Code quality review (unspecified-high)
├── Task F3: Full QA execution (unspecified-high)
├── Task F4: Scope fidelity check (deep)
```

---

## TODOs

- [ ] 1. **SVG HyPump replacement**

  **What to do**:
  - Rewrite `shared/qml/components/equipment/HyPump.qml` using Canvas/SVG-rendered pump graphic instead of Rectangles
  - Maintain exact same public API: `isRunning`, `currentState`, `speed`, `flowRate`, `pressure`
  - Add visual animation: impeller rotation when `isRunning=true`
  - Add visual state mapping: normal=green, offline=gray, alarm=red, warning=orange
  - Follow existing property naming conventions from other equipment components

  **Must NOT do**:
  - Do NOT change file path or component name (this is a replacement)
  - Do NOT add file to Designer palette
  - Do NOT modify .hy project files that reference HyPump

  **Recommended Agent Profile**:
  - Category: `visual-engineering`
  - Skills: `[coding]`

  **Parallelization**: YES - Wave 1, Group A (with Tasks 2-7)

  **References**:
  - `shared/qml/components/equipment/HyPump.qml` — Existing component to replace (keep API)
  - `shared/qml/components/equipment/HyMotor.qml` — Pattern for property declarations
  - `shared/resources/devices/` — Existing SVG assets for reference

  **Acceptance Criteria**:

  **QA Scenarios**:
  ```
  Scenario: Pump renders with mock data in Runtime
    Tool: Bash (launch SCADARuntime)
    Preconditions: Build completed, load conveyor-line baseline
    Steps:
      1. cmake --build build
      2. ./build/bin/SCADARuntime --project examples/projects/v1/scenarios/conveyor-line-monitoring.hy
      3. Navigate to page containing pump
      4. Screenshot .omo/evidence/task-1-pump-render.png
    Expected Result: Pump component shows SVG graphic (not rectangle), displays speed/flowRate
    Evidence: .omo/evidence/task-1-pump-render.png

  Scenario: State transition — pump goes offline
    Tool: Bash (set component property)
    Steps:
      1. Load Runtime with test page containing HyPump
      2. Set currentState=1 (offline)
    Expected Result: Pump color changes to gray, animation stops
    Evidence: .omo/evidence/task-1-pump-state.png
  ```

  **Commit**: YES - Message: `feat(ui): replace HyPump with SVG-based pump component`

- [ ] 2. **SVG HyValve replacement**

  **What to do**:
  - Rewrite `shared/qml/components/equipment/HyValve.qml` with SVG-rendered valve graphic
  - Maintain API: `isOpen`, `currentState`, `position`
  - Add visual state: open=green flow indicator, closed=gray, alarm=red

  **Must NOT do**: Same as Task 1

  **Recommended Agent Profile**:
  - Category: `visual-engineering`
  - Skills: `[coding]`

  **Parallelization**: YES - Wave 1, Group A (with Tasks 1, 3-7)

  **Acceptance Criteria**: Similar to Task 1

  **Commit**: YES - Message: `feat(ui): replace HyValve with SVG-based valve component`

- [ ] 3. **SVG HyTank replacement**

  **What to do**:
  - Rewrite `shared/qml/components/equipment/HyTank.qml` with SVG-rendered tank graphic
  - Maintain API: `level`, `currentState`, `capacity`, `temperature`
  - Add level fill animation (level changes smoothly)
  - Add overflow/underflow visual indication

  **Parallelization**: YES - Wave 1, Group A

  **Commit**: YES - Message: `feat(ui): replace HyTank with SVG-based tank component`

- [ ] 4. **SVG HyMotor replacement**

  **What to do**:
  - Rewrite `shared/qml/components/equipment/HyMotor.qml` with SVG-rendered motor graphic
  - Maintain API: `speed`, `power`, `currentState`, `temperature`, `vibration`
  - Add rotation animation, heat glow effect when hot

  **Parallelization**: YES - Wave 1, Group A

  **Commit**: YES - Message: `feat(ui): replace HyMotor with SVG-based motor component`

- [ ] 5. **SVG HyFan (new component)**

  **What to do**:
  - Create `shared/qml/components/equipment/HyFan.qml` with SVG fan graphic
  - Properties: `speed`, `isRunning`, `currentState`
  - Fan blade rotation animation proportional to speed
  - Follow same API pattern as HyMotor/HyPump

  **Parallelization**: YES - Wave 1, Group A

  **Commit**: YES - Message: `feat(ui): add HyFan SVG component`

- [ ] 6. **SVG HyCompressor (new component)**

  **What to do**:
  - Create `shared/qml/components/equipment/HyCompressor.qml` with SVG compressor graphic
  - Properties: `pressure`, `flowRate`, `currentState`, `isRunning`
  - Piston animation when running

  **Parallelization**: YES - Wave 1, Group A

  **Commit**: YES - Message: `feat(ui): add HyCompressor SVG component`

- [ ] 7. **Shared SVG pipe/connector components**

  **What to do**:
  - Create/update pipe rendering utilities in `shared/qml/components/equipment/`
  - `HyPipeConnector.qml` — connects two device points with animated flow
  - `HyPipeSegment.qml` — straight/elbow pipe segment with flow direction
  - Color-coded by medium: water=blue, air=cyan, oil=yellow, material=brown
  - Flow animation: directional dots moving along pipe

  **Must NOT do**:
  - Do NOT replace existing HyPipeAnimation without confirmation

  **Parallelization**: YES - Wave 1, Group A

  **Commit**: YES - Message: `feat(ui): add SVG pipe connector components`

- [ ] 8. **P&ID generic rendering engine**

  **What to do**:
  - Create `shared/qml/components/process/HyPIDCanvas.qml` — generic P&ID renderer
  - Data model input as JSON node-edge model: nodes (type, position, label, data fields) and edges (from, to, medium, label)
  - Canvas renders device SVG icons at node positions, pipe lines with directional flow animation, data overlay labels
  - Color coding: node state colors (green/gray/red/orange), pipe medium colors (water=blue, air=cyan, oil=yellow, material=brown)

  **Must NOT do**: No drag-drop editing (read-only), no zoom/pan

  **Parallelization**: YES - Wave 2

  **QA Scenarios**:
  ```
  Scenario: P&ID renders 5-node conveyor line with pipe edges
    Steps:
      1. cmake --build build
      2. Create test QML with HyPIDCanvas loaded
      3. Test data: 5 nodes (crusher, belt, mill, pump, tank) with 4 pipe edges
      4. Screenshot
    Expected: All 5 nodes visible with device graphics, pipe edges have flow animation
    Evidence: .omo/evidence/task-8-pid-render.png

  Scenario: Node state changes color
    Steps: Set node.currentState=2, observe color
    Expected: Node turns red (alarm state)
  ```

  **Commit**: YES - `feat(ui): add P&ID generic rendering engine`

- [ ] 9. **P&ID data model definitions (6 baselines)**

  **What to do**: Create JSON files for each baseline: `conveyor-line.json`, `pump-station.json`, `silo-storage.json`, `video-joint.json`, `power-environment.json`, `air-compressor.json`

  **Parallelization**: YES - Wave 2 (parallel with Task 8)

  **QA**: Verify each JSON loads in HyPIDCanvas without errors
  **Evidence**: .omo/evidence/task-9-data-load.png

  **Commit**: YES - `feat(ui): add P&ID data models for 6 baselines`

- [ ] 10. **Interactive multi-curve trend chart**

  **What to do**: Enhance HyTrend.qml with multi-curve overlay (up to 6), time range selector (1h/8h/24h/7d), mouse drag zoom, legend with current values, auto-scaling axes. QML Canvas-only.

  **Must NOT do**: No CSV export, no statistics, no annotations

  **Parallelization**: YES - Wave 2

  **QA Scenarios**:
  ```
  Scenario: 3 curves overlay
    Steps: Load HyTrend with 3 x 100-data-point curves
    Expected: 3 distinct colored curves visible, legend shows names + current values
    Evidence: .omo/evidence/task-10-trend-3curves.png

  Scenario: Time range switch
    Steps: Click "24h" button
    Expected: X-axis labels update to 24-hour format, curves re-scale
    Evidence: .omo/evidence/task-10-timerange.png
  ```

  **Commit**: YES - `feat(ui): enhance HyTrend with multi-curve + time range`

- [ ] 11. **HyCamera video layout enhancement**

  **What to do**: Enhance HyCamera.qml with split layout buttons (1/4/9), status indicator, "无视频信号" placeholder. QML-only.

  **Must NOT do**: No RTSP streaming, no AI detection, no C++ changes

  **Parallelization**: YES - Wave 2

  **QA Scenarios**:
  ```
  Scenario: Switch layout 1→4→9
    Steps: Click "4" button, then "9", then "1"
    Expected: Grid changes 1→2×2→3×3→1
    Evidence: .omo/evidence/task-11-layout-4.png

  Scenario: Status indicator
    Steps: Set panel.status="error"
    Expected: Red indicator shows on panel
  ```

  **Commit**: YES - `feat(ui): enhance HyCamera with split layout`

- [ ] 12. **Sidebar navigation component**

  **What to do**: Create HySidebar.qml — dark sidebar, hierarchical groups, accent highlight, pageSelected signal. Reads from .hy projectDocument.pages[].

  **Parallelization**: YES - Wave 3

  **QA Scenarios**:
  ```
  Scenario: Click item switches page
    Steps: Click "破碎系统" sidebar item
    Expected: pageSelected fires with correct pageId
    Evidence: .omo/evidence/task-12-sidebar-click.png
  ```

  **Commit**: YES - `feat(ui): add sidebar navigation component`

- [ ] 13. **Integrate sidebar into HyRuntimeScene**

  **What to do**: Add sidebar to HyRuntimeScene.qml, connect pageSelected → selectPage()

  **Parallelization**: YES - Wave 3 (depends: 12)

  **QA**: Load Runtime, click sidebar item, verify scene switches page
  **Evidence**: .omo/evidence/task-13-sidebar-runtime.png

  **Commit**: YES - `feat(ui): integrate sidebar into Runtime scene`

- [ ] 14. **Remove legacy keyboard 1-6 shortcuts**

  **What to do**: Remove keys 1-6 bindings and numbered preview buttons from HyRuntimeWindow.qml

  **Parallelization**: YES - Wave 3 (depends: 13)

  **QA**: Press keys 1-6 — verify NO page switching occurs
  **Evidence**: .omo/evidence/task-14-no-keyboard.png

  **Commit**: YES - `chore(ui): remove legacy keyboard 1-6 switching`

- [ ] 15. **P&ID instance: Conveyor-line scene**
- [ ] 16. **P&ID instance: Pump-station scene**
- [ ] 17. **P&ID instance: Silo-storage scene**
- [ ] 18. **P&ID instance: Video-joint scene**
- [ ] 19. **P&ID instance: Power-environment scene**
- [ ] 20. **P&ID instance: Air-compressor scene**

  **All for Wave 4**: Create PID scene QML files loading HyPIDCanvas + respective JSON. Each: verify scene loads in Runtime, screenshot saved.
  **Evidence per task**: .omo/evidence/task-{N}-{scene-name}.png

---

## Final Verification Wave

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Verify all deliverables exist, no forbidden patterns
- [ ] F2. **Code Quality Review** — `unspecified-high`
  QML quality, qrc registrations, qmldir updates
- [ ] F3. **Full QA Execution** — `unspecified-high`
  Execute ALL QA scenarios, save evidence
- [ ] F4. **Scope Fidelity Check** — `deep`
  No creep, no missed items

---

## Commit Strategy

- **W1**: `feat(ui): replace equipment components with SVG (HyPump/HyValve/HyTank/HyMotor)`
- **W1**: `feat(ui): add HyFan/HyCompressor SVG + pipe connectors`
- **W2**: `feat(ui): add P&ID engine + trend + camera enhancement`
- **W3**: `feat(ui): add sidebar nav, remove keyboard switching`
- **W4**: `feat(ui): add 6 P&ID baseline scene instances`

---

## Success Criteria

### Verification Commands
```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
./build/bin/SCADARuntime --project examples/projects/v1/conveyor-line/conveyor-line.hy
```

### Final Checklist
- [ ] All SVG components render with graphics (not rectangles)
- [ ] P&ID renders all 6 baseline process flows
- [ ] Sidebar switches pages (no keyboard 1-6)
- [ ] Trend shows multi-curve + time range
- [ ] Camera supports 1/4/9 split layouts
- [ ] resources.qrc includes all new QML files
- [ ] All existing .hy baselines load without errors
- [ ] No Designer palette changes
- [ ] No C++ backend changes
- [ ] All QA evidence files present in .omo/evidence/

---
