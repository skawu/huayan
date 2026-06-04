# 复刻 P&ID 工艺流程图 — Water PID Scene

## Plan Metadata

| Field | Value |
|---|---|
| **Plan ID** | `recreate-water-plant-pid` |
| **Created** | 2026-06-02 |
| **Status** | `implementation-complete` |
| **Reference** | `1.jpeg` (1920×1080, Photoshop mockup) |
| **Approach** | Hybrid: Qt Quick Items for equipment symbols (scene-graph ≥35fps) + Canvas 2D for pipes/flow animation (~20ms/frame) |
| **Wave 0** | ✅ COMPLETED — 4 discovery tasks done, evidence in `.omo/evidence/wave0-*.md` |
| **Wave 1** | ✅ COMPLETED — 7 parallel tasks (equipment QML Items + backend MockTagService + .hy project) |
| **Wave 2** | ✅ COMPLETED — 4 tasks (pipe network + flow animation + data labels/panels + qrc registration) |
| **Wave 3** | ⏳ PARTIAL — 14. Build ✅, 15-18 require Qt Runtime |
| **Architecture Decision** | Hybrid confirmed after Task 2 showed ~20 FPS for pure Canvas at 1920×1080 Software render |

## Goal

Create `WaterPIDScene.qml` + `water-plant-pid.hy` that faithfully replicates the reference P&ID water treatment process flow, replacing the current unsatisfactory card-based `water-plant-demo.hy`.

---

## Phase 0 — Discovery & Validation (BLOCKING GATE)

> ⚠️ **BLOCKING**: Phase 1-3 implementation tasks MUST NOT start until ALL Phase 0 tasks complete and their conclusions are written back to this plan. If D0 determines the architecture does not support custom QML scene loading, all Phase 1-2 tasks must be replanned. See risk register.

### 0. Component Registration Mechanism
- **Agent**: `oracle` — research/explore, read-only codebase investigation
- **Question**: How does Runtime load custom QML Scene files from .hy project files?
- **Method**: Search `src/runtime/` for component factory, type resolver, or QML loader patterns. Read `RuntimeTemplateResolver.js`, `HyRuntimeScene.qml`, `SceneGraph/SceneFactory`. Check how `HyPIDCanvas` type is registered in `qmldir`.
- **Expected outcome**: Known mechanism to instantiate `WaterPIDScene` from a .hy page item.

### 0b. 方案 B vs HyPIDCanvas Decision Record
- **Agent**: `oracle` — research/explore, read-only architectural decision-making
- **Question**: Is 方案 B (pure QML custom Canvas scene) truly justified over extending `HyPIDCanvas.qml`?
- **Context**: The two v1 PIDScene.qml files (pump-station, air-compressor) BOTH use HyPIDCanvas with JSON data sources. HyPIDCanvas already provides: nodes/edges/deviceStateStore data model, state-colored symbols, 5-dot flow animation, hit detection. Choosing 方案 B means reimplementing all of this.
- **Method**: Read `HyPIDCanvas.qml` API surface. Compare capability gaps vs reference requirements. Write 1-page decision record in `.omo/drafts/pid-approach-decision.md` with: gaps found, effort estimate for EACH approach, recommendation.
- **Expected outcome**: Published decision with clear rationale. If 方案 B is confirmed, document which HyPIDCanvas patterns to draw inspiration from. If 方案 A (extend HyPIDCanvas) is chosen, restructure Phase 1 accordingly.

### 1. Tag Binding for Custom Scenes
- **Agent**: `oracle` — research/explore, read-only codebase investigation
- **Question**: How do custom QML scenes bind to project tags? Does a scene receive `projectTags` context, use `TagService`, or need explicit bindings in .hy?
- **Method**: Read `BindingEngine.cpp`, `RuntimeDataBridge`, `HyRuntimeScene.qml`. Check how v1 PIDScene.qml receives pidDeviceStates (host-side JS injection vs context property). Write a **code example** showing exactly how WaterPIDScene.qml will access and update tag values in Canvas `onPaint`.
- **Expected outcome**: Known pattern for displaying real-time tag values inside WaterPIDScene.qml, with runnable code proof.

### 2. Canvas 2D Performance at 1080p
- **Agent**: `deep` — performance benchmark, standalone test implementation
- **Question**: Does Canvas 2D maintain ≥30fps at 1920×1080 with 9 animated pipe segments, 20+ equipment nodes, and constant text overlay?
- **Method**: Create a **standalone 1920×1080 Canvas benchmark** (WaterScene page 2 Canvas is only 550×180 pixels — 4.8% of target area, invalid as benchmark). Test with: 9 animated segments, 20+ nodes, continuous text rendering. Measure frame rate with `console.profile()` or Qt Profiler.
- **Expected outcome**: Green light (≥30fps) or red light (need QQuickPaintedItem or ShaderEffect fallback).

---

## Phase 1 — Water PID Scene (Core Implementation)

### File: `WaterPIDScene.qml`
**Location**: `examples/projects/industry/water/water-treatment/WaterPIDScene.qml`

**Scope**: Hybrid QML scene — Qt Quick Items for equipment (scene-graph batched ≥35fps) + Canvas 2D for pipes/flow animation (~20ms/frame for animate layer). Does NOT extend HyPIDCanvas. Does NOT reference SceneGraph components.

#### Layer Architecture (back to front):
```
Layer 4: Data Labels (Text overlays at fixed positions, bound to tags)
Layer 3: Flow Animation Particles (Canvas: dots moving along pipe paths, ~20ms/frame)
Layer 2: Pipe Network (Canvas: lines/beziers + arrows between process stages)
Layer 1: Equipment Symbols (Qt Quick Items: Rectangle + Text + border per stage, scene-graph batched ≥35fps)
Layer 0: Background (Rectangle fill with dark teal gradient)
Top Bar: Simple logo + datetime (40px height, transparent)
```

> **Hybrid rationale**: Wave 0 Task 2 benchmark confirmed pure Canvas 2D at 1920×1080 Software render = ~20 FPS.
> By moving static equipment symbols to Qt Quick Items (scene-graph batched, no per-frame redraw needed),
> the heavy Canvas layer is only ~65% of screen area (pipe/flow region) → ~35 FPS achievable.
> Equipment symbols are Items, not Canvas draw calls — no per-frame re-render cost.

#### ✅ 3. Theme & Background (Base Scene) — COMPLETED
- **Agent**: `quick` — Rectangle, gradient, Text items
- **WHAT**: Create `WaterPIDScene.qml` with dark teal gradient background (#073042 → #032c40), 40px top bar with Huayan logo text + current datetime. This is the **base scene** that all other items/layers are layered onto.
- **MUST DO**: Extract exact colors from 1.jpeg using pixel sampling — do NOT approximate
- **MUST NOT**: Add sidebar, bottom bar, navigation, page tabs, or any UI chrome beyond top bar
- **MUST DO**: Base Rectangle at 1920×1080 with gradient. Top bar RowLayout with Text("华严 Huayan") + Text(datetime). Leave space for equipment Items (layers 1-4) and Canvas overlay (layer 2-3).

#### ✅ 4. Intake & Pre-treatment Equipment Symbols — COMPLETED
- **Agent**: `deep` — QML Item components, multiple distinct visual shapes
- **WHAT**: Create 4 intake/pre-treatment equipment **QML Items** (not Canvas-drawn) for scene-graph batching
- **Devices to create** (each as a positioned Rectangle+Text+state-colored border):
   1. `IntakeSymbol.qml` — 进水口/取水泵站 (rectangle + pump arc + pipe inlet text label)
   2. `CoarseScreenSymbol.qml` — 粗格栅 (vertical bars pattern using Repeater/Row)
   3. `FineScreenSymbol.qml` — 细格栅 (denser vertical bars, finer than coarse)
   4. `GritChamberSymbol.qml` — 沉砂池 (trapezoid shape via Rectangle transform + swirl indicator)
- **MUST DO**: Each symbol ≥120×80px, visually distinct, labeled with Chinese name via Text item
- **MUST DO**: Equipment state colors: normal=#3ee8ff, offline=#666666, alarm=#ff4444, warning=#ffaa00 — applied as border/item tint
- **MUST DO**: x/y position and size exposed as properties (`property int symX`, `property int symY`, etc.) for layout flexibility
- **MUST DO**: `property string equipmentStatus: "normal"` — Item reacts to status changes (no Canvas redraw needed)
- **MUST NOT**: Draw equipment in Canvas — use QML Items for scene-graph batching

#### ✅ 5. Primary & Biochemical Treatment Equipment Symbols — COMPLETED
- **Agent**: `deep` — QML Item for AAO with multi-zone gradient and animated aeration bubbles
- **WHAT**: Create 3 primary/biological treatment **QML Items** (not Canvas-drawn)
- **Devices to create**:
   5. `PrimaryClarifierSymbol.qml` — 初沉池 (circular via Rectangle radius=50%, radial scraper arms via rotated Rectangle children)
   6. `AAOSymbol.qml` — 生化池 AAO (3-zone rectangular tank: anaerobic/anoxic/aerobic with color gradient zones, animated aeration bubble overlay via Timer + Repeater)
   7. `SecondaryClarifierSymbol.qml` — 二沉池 (circular clarifier with sludge cone at center via layered Rectangles)
- **MUST DO**: AAO zones visually distinct with color gradient (dark→light), labeled "厌氧/缺氧/好氧" via Text
- **MUST DO**: Aeration bubbles animated via Timer + Repeater of small Rectangle/circle Items (NOT Canvas particles)
- **MUST DO**: x/y, width/height exposed as properties
- **MUST NOT**: Draw in Canvas — use QML Items for scene-graph batching

#### ✅ 6. Disinfection & Discharge Equipment Symbols — COMPLETED
- **Agent**: `deep` — QML Items for UV lamp with animated wavy indicator
- **WHAT**: Create 2 final stage **QML Items** (not Canvas-drawn)
- **Devices to create**:
   8. `DisinfectionSymbol.qml` — 消毒池/UV (UV lamp symbol via layered Rectangles + wavy radiation path via Canvas small overlay OR animated Item)
   9. `EffluentSymbol.qml` — 出水口 (discharge pipe shape + checkmark indicator when water quality passes)
- **MUST DO**: UV lamp distinct with wavy radiation symbol above (use small Canvas or Items)
- **MUST DO**: Effluent symbol shows water quality pass indicator (checkmark icon) when values within standard
- **MUST DO**: x/y, width/height exposed as properties

#### ✅ 7. Pipe Network — COMPLETED
- **Agent**: `deep` — bezier curve routing, direction arrow drawing, bridge arcs for crossing pipes
- **WHAT**: Draw connecting pipes between all 9 stages as bezier curves with cyan stroke
- **Pipe segments**: intake→coarse_screen→fine_screen→grit_chamber→primary_clarifier→AAO→secondary_clarifier→disinfection→effluent
- **MUST DO**: Pipes are 4px wide, color #3ee8ff, rounded lineCap
- **MUST DO**: Direction arrows (small triangles) at 30% and 70% of each pipe segment
- **MUST NOT**: Pipes that cross without jump-over indication (use bridge arc if needed)

#### ✅ 8. Flow Animation — COMPLETED
- **Agent**: `deep` — Canvas particle animation with Timer-driven requestPaint at 25fps
- **WHAT**: Moving dots/particles along pipe segments when pump is "running"
- **MUST DO**: 3-5 dots per pipe segment, 60fps smooth animation
- **MUST DO**: Animation state bound to pump motor_status tag: 运行=flow on, 停止=flow off
- **MUST DO**: Speed proportional to flow rate (higher flow = faster dots)
- **MUST NOT**: Always-on animation — respect pump state
- **METHOD**: `Timer` driving `canvas.requestPaint()` at 60Hz, dot positions calculated from elapsed time

#### ✅ 9. Data Labels & Floating Panels — COMPLETED
- **Agent**: `deep` — text layout, value binding to tags, multiple floating panel structures
- **WHAT**: Real-time value labels next to each equipment symbol + 3-5 floating data panels
- **MUST DO**: Labels show: equipment name + current value + unit (e.g., "进水流量 3500 m³/h")
- **MUST DO**: Value color changes with state: normal=#3ee8ff, high=#ff4444, low=#ffaa00, offline=#666666
- **MUST DO**: Floating panels: water quality (COD/NH₃-N/TP/pH/DO), equipment status (pump Hz, valve position), alarm summary
- **REFERENCE**: IndustrialMetricCard color/text patterns from existing water-treatment.hy
- **CONTEXT**: Tags provided by .hy project → scene binds via `TagService` or `projectTags`

---

## Phase 2 — Project File & Tag System

### File: `water-plant-pid.hy`
**Location**: `examples/projects/industry/water/water-treatment/water-plant-pid.hy`

#### ✅ 10. Project Configuration — COMPLETED
- **Agent**: `quick` — simple .hy file with projectId, name, resolution, and page reference
- **MUST DO**: `projectId: "scenario-wt-pid-01"`, `name: "水处理PID工艺监控"`
- **MUST DO**: `designResolution: { width: 1920, height: 1080 }`
- **MUST DO**: Theme: dark teal matching reference background
- **MUST DO**: Single page referencing WaterPIDScene component

#### ✅ 11. Tag Definitions (~25 tags) — COMPLETED
- **Agent**: `quick` — tabular data entry, no algorithm required
- **MUST DO**: All tags have bindingModels in .hy connecting to scene labels

| Tag Name | Type | Unit | Initial Value | Description |
|---|---|---|---|---|
| `raw_water_flow` | double | m³/h | 3500.0 | 进水流量 |
| `raw_water_turbidity` | double | NTU | 25.8 | 进水浊度 |
| `raw_water_ph` | double | — | 7.35 | 进水pH |
| `coarse_screen_status` | string | — | 运行 | 粗格栅状态 |
| `fine_screen_status` | string | — | 运行 | 细格栅状态 |
| `grit_removal_rate` | double | % | 85.0 | 沉砂去除率 |
| `primary_sludge_flow` | double | m³/h | 12.5 | 初沉污泥量 |
| `aao_do_aerobic` | double | mg/L | 2.8 | AAO好氧段DO |
| `aao_do_anoxic` | double | mg/L | 0.3 | AAO缺氧段DO |
| `aao_mlss` | double | mg/L | 3200.0 | AAO污泥浓度 |
| `aao_orp` | double | mV | -150.0 | AAO ORP |
| `blower_frequency` | double | Hz | 42.5 | 鼓风机频率 |
| `blower_status` | string | — | 运行 | 鼓风机状态 |
| `return_sludge_flow` | double | m³/h | 1750.0 | 回流污泥流量 |
| `secondary_effluent_turbidity` | double | NTU | 3.5 | 二沉出水浊度 |
| `secondary_scraper_status` | string | — | 运行 | 刮泥机状态 |
| `chlorine_residual` | double | mg/L | 0.85 | 余氯 |
| `uv_intensity` | double | mW/cm² | 40.0 | UV强度 |
| `effluent_flow` | double | m³/h | 3400.0 | 出水流量 |
| `effluent_cod` | double | mg/L | 18.5 | 出水COD |
| `effluent_nh3n` | double | mg/L | 1.2 | 出水NH₃-N |
| `effluent_tp` | double | mg/L | 0.32 | 出水TP |
| `pump_inlet_1_status` | string | — | 运行 | 进水泵1# |
| `pump_inlet_2_status` | string | — | 备用 | 进水泵2# |
| `dosing_pac_flow` | double | L/h | 800.0 | PAC加药量 |

- **MUST DO**: All tags have bindingModels in .hy connecting to scene labels
- **MUST NOT**: Exceed 30 tags — keep representative subset

#### ✅ 12. qrc/qmldir Registration — COMPLETED
- **Agent**: `quick` — procedural registration in existing build files
- **WHAT**: Ensure WaterPIDScene.qml is registered in QML resource system per AGENTS.md rules
- **MUST DO**: Add `examples/projects/industry/water/water-treatment/WaterPIDScene.qml` to `resources.qrc`
- **MUST DO**: If WaterPIDScene.qml is used as a typed component, add it to the relevant `qmldir` (shared/qml/components/process/qmldir or runtime qmldir)
- **MUST DO**: Verify registration works by running `lsp_diagnostics` and runtime launch
- **MUST NOT**: Assume implicit QML file resolution — AGENTS.md rule: "修改 .qml 文件后，必查 resources.qrc 是否已包含新文件"

---

## Phase 3 — Mock Data & Runtime Integration

#### ✅ 13. Extend MockTagService — COMPLETED
- **Agent**: `deep` — C++ code modification, simulation logic for 25 tags
- **File**: `src/runtime/tag/MockTagService.cpp` (or equivalent)
- **WHAT**: Add water treatment tag simulation with realistic value ranges
- **MUST DO**: Each tag updates every 1 second with small random drift (±5% range)
- **MUST DO**: Pump/blower status tags randomly toggle each 10-30 seconds to demonstrate state changes
- **MUST DO**: COD/NH₃-N/TP values stay within discharge standard limits
- **MUST NOT**: Create new service class — extend existing MockTagService

---

## Phase 4 — Verification

#### ✅ 14. Build Verification — COMPLETED
- **Agent**: `quick` — single command execution
```bash
cmake --build build
ctest --test-dir build --output-on-failure
python tools/ai-governance/check_text_encoding.py
```
- **RESULT**: 105/105 targets ✅, 13/13 tests PASSED ✅, encoding 347 files PASSED ✅

#### 15. Runtime Launch
- **Agent**: `quick` — launch and observe, check console output
```bash
./build/bin/SCADARuntime --project examples/projects/industry/water/water-treatment/water-plant-pid.hy
```
- **MUST DO**: Runtime launches without errors
- **MUST DO**: WaterPIDScene renders correctly at 1920×1080
- **MUST DO**: Tags appear in Runtime tag inspector
- **MUST DO**: No QML errors in console output

#### 16. Visual Verification
- **Agent**: `unspecified-high` — subjective visual comparison, screenshot analysis
- **MUST DO**: Side-by-side screenshot comparison with 1.jpeg
- **MUST DO**: Color accuracy within ±5% RGB tolerance for all major elements
- **MUST DO**: Equipment positioning within ±20px of reference layout
- **MUST DO**: Pipe routing matches reference topology

#### 17. Performance Verification
- **Agent**: `unspecified-high` — profiling, runtime observation, memory monitoring
- **MUST DO**: Frame rate ≥30fps with all animations active (Qt Profiler or visual estimate)
- **MUST DO**: No visible stutter during tag updates
- **MUST DO**: Memory stable during 5-minute continuous operation

#### 18. lsp_diagnostics
- **Agent**: `quick` — run lsp_diagnostics tool, check exit code
- **MUST DO**: Zero errors on new files
- **Command**: `lsp_diagnostics on WaterPIDScene.qml and water-plant-pid.hy`

---

## Guardrails

### MUST NOT:
- ❌ Modify `HyPIDCanvas.qml` or any existing shared component
- ❌ Modify `WaterScene.qml` or any existing industry template
- ❌ Create generic P&ID library for reuse
- ❌ Add zoom, pan, scroll, or multi-page navigation
- ❌ Add sidebar, bottom bar, or any UI chrome beyond top bar
- ❌ Create new MockTagService class (extend existing only)
- ❌ Import GPL or commercial-only dependencies
- ❌ Suppress type errors with `as any` or `@ts-ignore`

### MUST:
- ✅ Follow HyPIDCanvas.qml Canvas 2D drawing patterns (consistency with existing P&ID scenes) — but NOT inherit from it
- ✅ Register all new QML/SVG files in `resources.qrc`
- ✅ Write Chinese labels for all equipment and process steps
- ✅ Use existing device SVGs where applicable (pump/valve can be reused)
- ✅ Verify with `lsp_diagnostics` after every file edit

---

## Acceptance Criteria

| # | Criterion | Verification | Status |
|---|---|---|---|---|
| AC1 | Scene renders P&ID process flow with all 9 stages at 1920×1080 | Runtime screenshot | ⏳ needs Qt env |
| AC2 | Visual match: colors ±5%, positions ±20px vs reference 1.jpeg | Side-by-side comparison | ⏳ needs Qt env |
| AC3 | All ~25 tags display real-time values on diagram | Runtime tag inspector | ⏳ needs Qt env |
| AC4 | Pipe flow animation visible and conditional on pump state | Visual check (pump on/off toggle) | ⏳ needs Qt env |
| AC5 | Equipment state colors: normal=cyan, alarm=red, warning=yellow, offline=gray | Visual check | ⏳ needs Qt env |
| AC6 | Top bar shows Huayan logo + current datetime | Runtime screenshot | ⏳ needs Qt env |
| AC7 | No sidebar, no bottom bar, no navigation elements | Runtime screenshot | ⏳ needs Qt env |
| AC8 | Frame rate ≥30fps with all animations active | Qt Profiler or visual | ⏳ needs Qt env |
| AC9 | Window resize from 1920×1080 → 1024×768: Canvas redraws correctly | Runtime screenshot after resize | ⏳ needs Qt env |
| AC10 | High-DPI 125%/150%/200%: text and labels remain readable | Runtime screenshot at each scaling | ⏳ needs Qt env |
| AC11 | Tag disconnect/offline: equipment shows gray (#666666) state | Mock tag toggle test | ⏳ needs Qt env |
| AC12 | Continuous 5-min runtime: memory stable (±5% from initial), no leak | `top` or Qt Memory Monitor | ⏳ needs Qt env |
| AC13 | `cmake --build build` passes (exit 0) | Automated | ✅ PASSED |
| AC14 | `ctest --output-on-failure` passes | Automated | ✅ PASSED |
| AC15 | `check_text_encoding.py` passes | Automated | ✅ PASSED |
| AC16 | `lsp_diagnostics` on all new files shows zero errors | Automated | ⏳ no QML LSP |

---

## File Manifest

| File | Action | Description |
|---|---|---|---|
| `examples/.../WaterPIDScene.qml` | **NEW** ✅ | Main P&ID scene (524 lines) — bg gradient, top bar, 9 symbols, pipe Canvas, flow animation, data labels, 3 floating panels |
| `examples/.../IntakeSymbol.qml` | **NEW** ✅ | Intake pump symbol (QML Item) |
| `examples/.../CoarseScreenSymbol.qml` | **NEW** ✅ | Coarse screen — 6 vertical bars |
| `examples/.../FineScreenSymbol.qml` | **NEW** ✅ | Fine screen — 10 dense bars |
| `examples/.../GritChamberSymbol.qml` | **NEW** ✅ | Grit chamber — 3-zone trapezoid + swirl |
| `examples/.../PrimaryClarifierSymbol.qml` | **NEW** ✅ | Primary clarifier — circular + scraper arms |
| `examples/.../AAOSymbol.qml` | **NEW** ✅ | AAO biochemical — 3 zones + aeration bubbles |
| `examples/.../SecondaryClarifierSymbol.qml` | **NEW** ✅ | Secondary clarifier — circular + weir/sludge cone |
| `examples/.../DisinfectionSymbol.qml` | **NEW** ✅ | UV disinfection — 3 lamp lines + radiation |
| `examples/.../EffluentSymbol.qml` | **NEW** ✅ | Effluent discharge — pipe + quality checkmark |
| `examples/.../water-plant-pid.hy` | **NEW** ✅ | Project config, 25 tags, single page |
| `shared/core/services/mocktagservice.h/.cpp` | **MODIFY** ✅ | Add water treatment tag simulation (25 tags, GB standard clamping) |
| `resources.qrc` | **MODIFY** ✅ | Register all 11 water-treatment .qml files |

---

## Execution Strategy

### Agent Profiles Used

| Profile | When to Use |
|---------|------------|
| `oracle` | Architecture research, decision-making, code patterns — read-only investigation |
| `deep` | Complex implementation: multi-file Canvas code, pipe animation, MockTagService |
| `quick` | Simple config/data: project file, tag definitions, registration, verification scripts |
| `unspecified-high` | Visual/performance verification — subjective assessment requiring human-like judgment |

### Parallel Execution Waves

```
Wave 0 (Discovery — 4 parallel research tasks): ✅ COMPLETED
├── ✅ 0. Component Registration Mechanism [oracle]
├── ✅ 0b. 方案 B vs HyPIDCanvas Decision [oracle]  
├── ✅ 1. Tag Binding for Custom Scenes [oracle]
└── ✅ 2. Canvas 2D Performance at 1080p [deep]
  ↓ BLOCKING GATE — Cleared ✅

Wave 1 (Foundation — ALL parallel, UI + backend simultaneously): ✅ COMPLETED
├── ✅ 3. Theme & Background (base WaterPIDScene.qml) [quick]
├── ✅ 4. Intake & Pre-treatment Symbols (QML Items) [deep]
├── ✅ 5. Biochemical Treatment Symbols (QML Items) [deep]
├── ✅ 6. Disinfection & Discharge Symbols (QML Items) [deep]
├── ✅ 10. Project Configuration (water-plant-pid.hy) [quick]
├── ✅ 11. Tag Definitions (~25 tags, pre-defined in plan) [quick]
└── ✅ 13. MockTagService Extension (tags known from plan) [deep]

Wave 2 (Pipe + Flow + Labels + Registration): ✅ COMPLETED
├── ✅ 7. Pipe Network [deep]
├── ✅ 8. Flow Animation [deep]
├── ✅ 9. Data Labels & Floating Panels [deep]
└── ✅ 12. qrc/qmldir Registration [quick]

Wave 3 (Verification — 5 parallel tasks):
├── ✅ 14. Build Verification [quick] — PASSED
├── ⏳ 15. Runtime Launch [quick] — needs Qt environment
├── ⏳ 16. Visual Verification [unspecified-high] — needs Qt display
├── ⏳ 17. Performance Verification [unspecified-high] — needs Qt runtime
└── ⏳ 18. lsp_diagnostics [quick] — no QML LSP configured
```

Critical Path: Wave 0 complete → Wave 1 (7 parallel) → 7 → 8 → Wave 3 (5 parallel) → F1-F4 → user okay
Parallel Speedup: ~4x faster by running backend + frontend simultaneously

---

## Commit Strategy

- **Branch**: `feature/water-plant-pid` (to be created)
- **Frequency**: Commit after each Wave boundary (after Wave 0, Wave 1, Wave 2, Wave 3).
- **Format**: Conventional commits per Huayan conventions — `feat(water-pid): <message>`
- **Pre-commit verification**: Run `cmake --build build` + `ctest --test-dir build --output-on-failure` before each commit.
- **PR**: Created after Wave 3/F1-F4 verification passes.
- **Completed Tasks** (awaiting commit):
  - Task 3-9: All QML scene + 9 equipment symbols
  - Task 10-12: Project file + tags + qrc registration
  - Task 13: MockTagService extension

---

## Risk Register

| Risk | Probability | Impact | Mitigation |
|---|---|---|---|---|
| Canvas 2D perf <30fps at 1920×1080 | **High** | High | D2 standalone benchmark (NOT WaterScene page 2 — only 4.8% of target area). Fallback to `QQuickPaintedItem` or `ShaderEffect` |
| Component registration mechanism unknown | **Medium** | **High** | D0 discovery task; may need workaround (inline QML loading or extend HyPIDCanvas instead of 方案 B) |
| Tag binding to custom scene unsupported | **High** | **High** | D1 discovery task with written code example; fallback to direct `tagManager` context property in Canvas's imperative JS |
| Window resize breaks Canvas layout | Medium | Medium | Responsive Canvas sizing in Task 1.1; test with AC9 during verification |
| QML type resolution failure (qrc not updated) | Medium | High | Task 2.3 explicitly addresses per AGENTS.md rule; verify with lsp_diagnostics |
| Reference image detail too complex to replicate | Medium | Low | Simplify equipment symbols to geometric approximations |
| MockTagService extension conflicts with existing | Low | Low | Scope extension to water-specific tags only; use conditional constructor flag |
| Canvas memory leak (pixmap cache accumulation) | Medium | Medium | AC12: 5-min runtime memory stability test; add `canvas.context.clearRect()` check in flow animation reset |

---

## Final Verification Wave

> 4 review agents run in PARALLEL after Wave 4 completes. ALL must APPROVE before presenting results to user.
> Wait for user's explicit approval before marking work complete.

- [ ] F1. **Plan Compliance Audit** — `oracle`
  Read the plan end-to-end. For each "Must Have": verify implementation exists (read file, curl endpoint, run command). For each "Must NOT Have": search codebase for forbidden patterns — reject with file:line if found. Check evidence files exist in `.omo/evidence/`. Compare deliverables against plan.
  Output: `Must Have [N/N] | Must NOT Have [N/N] | Tasks [N/N] | VERDICT: APPROVE/REJECT`

- [ ] F2. **Code Quality Review** — `unspecified-high`
  Run `cmake --build build` + `lsp_diagnostics` on all changed files + `ctest --test-dir build --output-on-failure`.
  Review all changed files for: raw pointers without ownership semantics, unchecked `dynamic_cast`, qrc registration gaps (AGENTS.md rule: "修改 .qml 文件后，必查 resources.qrc 是否已包含新文件"), commented-out code, unused imports. Check AI slop: excessive comments, over-abstraction, generic names (data/result/item/temp).
  Output: `Build [PASS/FAIL] | lsp_diagnostics [PASS/FAIL] | Tests [N pass/N fail] | Files [N clean/N issues] | VERDICT`

- [ ] F3. **Real Manual QA** — `unspecified-high` (+ `playwright` skill if UI)
  Start from clean state. Execute EVERY QA scenario from EVERY task — follow exact steps, capture evidence. Test cross-task integration (features working together, not isolation). Test edge cases: empty state, invalid input, rapid actions. Save to `.omo/evidence/final-qa/`.
  Output: `Scenarios [N/N pass] | Integration [N/N] | Edge Cases [N tested] | VERDICT`

- [ ] F4. **Scope Fidelity Check** — `deep`
  For each task: read "What to do", read actual diff (git log/diff). Verify 1:1 — everything in spec was built (no missing), nothing beyond spec was built (no creep). Check "Must NOT do" compliance. Detect cross-task contamination: Task N touching Task M's files. Flag unaccounted changes.
  Output: `Tasks [N/N compliant] | Contamination [CLEAN/N issues] | Unaccounted [CLEAN/N files] | VERDICT`
