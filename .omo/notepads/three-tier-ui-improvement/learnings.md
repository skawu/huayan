# Learnings: HyPIDCanvas P&ID Rendering Engine

## Created
2026-05-29

## Summary
Created shared/qml/components/process/HyPIDCanvas.qml — a Canvas-based generic P&ID (Piping & Instrumentation Diagram) rendering engine for Huayan SCADA Runtime.

## Key Design Decisions

### Architecture
- Single QML component (Item root) containing a full-size Canvas for all rendering
- MouseArea overlaid for hit detection (separates interaction from rendering)
- Flow animation via SequentialAnimation on a property real __flowPos (0→1 loop), shared by all edges
- Uses Connections pattern for reactive repaint on property changes

### Data Model
- **Nodes**: Array of { deviceType, x, y, label, data: {} } objects
- **Edges**: Array of { from, to, medium, label } objects
- **deviceStateStore**: Flat array of state values (0-3) indexed by node position

### Color System (matching existing components)
- **State colors**: 0=normal(#00FF7F), 1=offline(#808080), 2=alarm(#FF0000), 3=warning(#FFA500)
- **Medium colors**: water=#2196F3, air=#00BCD4, oil=#FFC107, material=#795548
- Background tints per state: light green/gray/red/orange

### Device Symbol Renderers (10 types)
1. pump — Circle with inscribed directional triangle + inlet/outlet stubs
2. valve — Bow-tie gate with stem and handwheel
3. motor — Circle with M letter
4. tank — Rounded rectangle with elliptic top/bottom dishes, level line
5. fan — Outer ring with 4 curved blades and center hub
6. compressor — Circle with chevron/V inside, inlet/outlet markers
7. sensor — Small circle with S, lead wires
8. gauge — Circle with scale arc and pointer
9. conveyor — Belt segment with left/right rollers and texture lines
10. generic — Circle with ? (fallback)

### Interaction
- Hover detection: subtle white glow ring on hover, cursor changes to PointingHand
- Click detection: distance-based hit test (node radius + 6px padding), emits nodeClicked(index) signal
- Data overlay: up to 3 values from node.data rendered above each node with semi-transparent background

### Canvas Patterns (inherited from HyPump/HyPipeConnector)
- antialiasing: true on Canvas
- lineCap = round for smooth pipe rendering
- Quadratic bezier for pipe curves with perpendicular offset (15%% of length, capped at 50px)
- Flow dots: white fill, medium-colored stroke, 5 dots per edge
- Edge labels with pill background at curve midpoint
- ctx.save()/restore() around device symbol drawing
- Qt.darker() for pipe outline shadows
- roundRect() helper shared across all rounded-rect needs

## Constraints &amp; Future Considerations
- Read-only visualization (no edit/pan/zoom support)
- Not registered in Designer palette
- No third-party charting libraries
- Performance: full canvas.requestPaint() on any data change (acceptable for &lt;100 nodes)
- Animations tied to shared __flowPos property → all edges animate synchronously

## Files Changed
- CREATED: shared/qml/components/process/HyPIDCanvas.qml
- MODIFIED: shared/qml/components/process/qmldir (added HyPIDCanvas 1.0)
- MODIFIED: resources.qrc (added file entry)

---

# HyTrend Enhancement - Learnings

## Created
2026-05-29

## Summary
Enhanced HyTrend.qml from a 104-line single-curve Canvas chart to a 729-line interactive multi-curve trend chart.

## Key Architecture Decisions

### Backward Compatibility
- Old API (`dataSeries: [{value}]`) auto-converts to single-curve format via `__getEffectiveCurves()`
- Old properties (`yAxisMin`, `yAxisMax`, `timeRange`, `thresholdLines`, `currentState`) preserved unchanged
- New `curves: [{name, color, data: [{time, value}]}]` takes precedence when non-empty

### Design System Usage
- All colors/spacing/borders use `ThemeTokens.*` (dark industrial theme: #16213E surface, #0F3460 panel, #2196F3 accent)
- `ThemeTokens.fontMono` for axis labels and legend values
- `ThemeTokens.fontBody` for titles and button labels
- Curve palette: 6 distinct colors visible on dark bg (blue, green, orange, pink, purple, cyan)

### Canvas Drawing Layers (order matters)
1. Horizontal grid lines - based on nice-scale Y step
2. Vertical grid lines - 6 evenly spaced
3. Y-axis labels - right-aligned, mono font, positioned at grid lines
4. X-axis time labels - center-aligned, auto-formats as HH:MM or MM/DD
5. Threshold lines (backward compat) - dashed, with optional label
6. Curve data lines - round lineJoin/cap, filtered by visible time range
7. Zoom selection rectangle - semi-transparent blue overlay during drag

### QML Canvas Notes
- `var` property bindings with loop logic are risky → use `function` instead
- `onXxxChanged` for `var` properties fires on reference change, not content mutation
- `MouseArea` cursorShape works well for interactive chart areas

### Layout Structure
- `Item` top bar (anchored title left, time buttons right) — avoids Row binding loops
- `Canvas` anchored between top bar and legend bar
- `MouseArea` overlays Canvas for drag-zoom interaction
- `Row` legend anchored to bottom with per-curve visibility toggles

### Zoom Implementation
- Drag on chart area → semi-transparent selection rect drawn via Canvas
- Release → converts pixel coords to time range, sets `__zoomStartTime/EndTime`
- Double-click → resets to full time range
- Zoom state preserved across repaints; reset on data change or time range selection

### Nice-Scale Algorithm
- Implements standard `__niceScale()`: computes human-readable axis bounds (1/2/5 stepping)
- Y-axis auto-scales from visible data with 10% padding before nice rounding

### Edge Cases Handled
- Empty data → "No data" centered message
- Single curve with old API index-based time
- All curves hidden → auto-scale still works but falls back to {0, 100}
- Very small/large time ranges → adaptive time label formatting

## Files Changed
- `shared/qml/components/display/HyTrend.qml` — enhanced (104 → 729 lines)
- No resources.qrc change needed (same file path/name)
- No CMakeLists.txt change needed (QML-only)

## Design Tokens Used
- `ThemeTokens.colorBgSurface` — card background
- `ThemeTokens.colorBorder` — grid lines, card border, button borders
- `ThemeTokens.colorAccent` — selected time button, zoom selection
- `ThemeTokens.colorTextPrimary/Seconday/Muted` — text hierarchy
- `ThemeTokens.fontAux/Label/Body/Mono` — typography scale
- `ThemeTokens.spaceSm/Xs/Md/Lg` — spacing
- `ThemeTokens.radiusSm/Md` — border radius
- `ThemeTokens.colorBgOverlay/BorderSoft` — hover/legend states

---

# Wave 3: HySidebar Navigation Component

## Created
2026-05-29

## Summary
Created HySidebar.qml — a dark left-side navigation sidebar for Runtime, replacing keyboard shortcut (1-6) page switching with visual hierarchical navigation.

## Key Design Decisions

### Architecture
- `Item` root with 200px implicitWidth, implements existing component conventions (`pragma ComponentBehavior: Bound`, property-based API)
- Uses `ListView` with a flat model containing both group header items and page items
- Group expand/collapse uses `_rebuildCounter` pattern to force model re-evaluation (workaround for QML's lack of deep observation on JS objects)

### Data Model
- Pages sourced from `activeProjectModel.pages[]` via `pages` property
- Pages grouped by `role` field first segment (e.g., "global-overview" → "global" → group "系统总览")
- Group label mapping supports: global/equipment/quality/process/video/alarm/trend/overview/detail/other
- Flat model rebuilt on `pages` change or group toggle, ensuring reactive updates

### Color Palette (dark industrial)
- Background: `#0E1A2F`, Header: `#12243F`, Item hover: `#1A2F4F`, Selected: `#0A1929`
- Accent: `#00E5C6` (cyan accent per design doc for selected/highlighted state)
- Text: `#C8D6E5` (primary), `#5A7B9C` (muted)
- Divider: `#1A3050`

### Layout Strategy in HyRuntimeScene
- Replaced single `RuntimeSceneViewport { anchors.fill: parent }` with a `Row` containing `HySidebar + RuntimeSceneViewport`
- Viewport width dynamically computed as `parent.width - sidebar.width` — fills remaining space
- Sidebar reads from `activeProjectModel.pages[]` which is the canonical page source

### Keyboard Shortcut Cleanup
- Removed 6 `Shortcut` items (keys "1"–"6") from `HyRuntimeWindow.qml` (lines 420–454)
- Removed the numbered page preview buttons `Repeater { model: [1,2,3,4,5,6] }` that referenced these shortcuts
- Navigation now exclusively via sidebar; backward compatible (selectPage() API unchanged)

## QML Patterns Learned
- `readonly property var` with JS array won't update view when item properties change → use counter property as dependency to force rebuild
- Using `ListView` with mixed-type delegates (header vs page items) via `model.type === "header"` conditional visibility
- SVG icons not needed — plain text (▼▶) for collapse arrows keeps the component lightweight

## Files Changed
- CREATED: `runtime/qml/components/HySidebar.qml` (308 lines)
- MODIFIED: `runtime/qml/app/HyRuntimeScene.qml` (added Row layout with sidebar integration)
- MODIFIED: `runtime/qml/app/HyRuntimeWindow.qml` (removed keyboard shortcuts 1-6 + preview buttons)
- MODIFIED: `resources.qrc` (added HySidebar.qml entry)
