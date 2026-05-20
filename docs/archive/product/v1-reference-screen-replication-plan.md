# V1.0.0 Reference Screen Replication Plan

## Objective

V1.0.0 must allow the Designer to build the reference industrial screens provided by the product owner and allow the Runtime to reproduce them at one-to-one fidelity.

This plan turns that requirement into an execution baseline.

## Screen Groups

### Central Overview Pages

- Structure blocks:
  - global header
  - KPI band
  - region summary panels
  - bottom operator strip
- Key components:
  - `IndustrialPageHeader`
  - `IndustrialMetricCard`
  - `IndustrialStatusCard`
  - `IndustrialSummaryStrip`
- Key device glyphs or assets:
  - gauge
  - camera
  - status nodes
- Key visual traits:
  - dense top-level metrics
  - clear area framing
  - restrained but high-contrast industrial theme
- Designer needs:
  - template-first page creation
  - region panel composition
  - KPI and summary insertion
- Runtime needs:
  - stable page framing
  - high-fidelity rendering of cards and summary zones

### Process Flow Pages

- Structure blocks:
  - header
  - process main region
  - side summary
  - alarm/event feed
- Key components:
  - `IndustrialRegionPanel`
  - `IndustrialPanelSurface`
  - `IndustrialEventList`
  - `IndustrialStatusCard`
- Key device glyphs or assets:
  - belt conveyor
  - feeder
  - chute
  - crusher
  - silo
  - status light
- Key visual traits:
  - chain-like process route
  - equipment semantics must be readable at a glance
  - line segments must support route logic
- Designer needs:
  - process asset library grouped by device family
  - process-oriented page starters
  - placement workflow for equipment and routes
- Runtime needs:
  - precise glyph rendering
  - layout fidelity for process clusters

### Belt Conveyor / Transfer Pages

- Structure blocks:
  - linear route band
  - transfer nodes
  - local status markers
  - side or bottom alarms
- Key components:
  - `IndustrialConveyorSegment`
  - `IndustrialFlowConnector`
  - `IndustrialStatusLight`
- Key device glyphs or assets:
  - belt conveyor
  - feeder
  - chute
  - motor
- Key visual traits:
  - directional flow readability
  - repeated conveyor semantics
  - visually distinct transfer junctions
- Designer needs:
  - reusable conveyor chains
  - route branching support
- Runtime needs:
  - consistent conveyor and route rendering

### Silo / Storage Pages

- Structure blocks:
  - vessel cluster
  - storage metrics
  - status lists
- Key components:
  - `IndustrialSiloUnit`
  - `IndustrialMetricCard`
  - `IndustrialStatusCard`
- Key device glyphs or assets:
  - silo
  - chute
  - status nodes
- Key visual traits:
  - storage identity must be immediate
  - fill level and state must be readable
- Designer needs:
  - storage-specific assets
  - level-oriented component presets
- Runtime needs:
  - stable vessel rendering with overlays

### Equipment Detail Pages

- Structure blocks:
  - header
  - equipment cluster
  - right-side summary
  - event history
- Key components:
  - `IndustrialEquipmentBlock`
  - `IndustrialStatusCard`
  - `IndustrialEventList`
- Key device glyphs or assets:
  - pump
  - valve
  - motor
  - fan
- Key visual traits:
  - equipment family identity
  - denser information per unit
- Designer needs:
  - detail-page template starter
  - asset-driven equipment insertion
- Runtime needs:
  - visually stable equipment cards and grouped surfaces

### Video Monitoring Pages

- Structure blocks:
  - header
  - multi-tile video grid
  - side summary
  - alarm table
  - lightweight trend zone
- Key components:
  - `IndustrialVideoTile`
  - `IndustrialAlarmTable`
  - `IndustrialTrendPanel`
  - `IndustrialSideStatusPanel`
- Key device glyphs or assets:
  - CCTV camera
  - video frame
  - warning badge
- Key visual traits:
  - surveillance-first composition
  - no consumer dashboard look
- Designer needs:
  - video and monitoring asset group
  - template starter with monitoring-oriented library context
- Runtime needs:
  - stable multi-tile rendering
  - high-fidelity monitoring page structure

### Data Overview Pages

- Structure blocks:
  - KPI rows
  - alarm/event tables
  - trend zones
  - summary strips
- Key components:
  - `IndustrialMetricCard`
  - `IndustrialTrendPanel`
  - `IndustrialAlarmTable`
  - `IndustrialSummaryStrip`
- Key device glyphs or assets:
  - gauge
  - warning
  - trend line
- Key visual traits:
  - dense information layout
  - strong hierarchy without visual clutter
- Designer needs:
  - metric-heavy starter pages
  - clearer component metadata
- Runtime needs:
  - stable multi-panel composition

## Current Gap Assessment

### Already Available

- Runtime templates for overview, process, detail, and video pages
- first-pass industrial blocks, glyphs, and SVG assets
- Designer template entry points
- Designer industrial library and asset browser
- first-pass component catalog and naming rules

### Major Gaps Before V1.0.0

- many device assets are still too abstract for one-to-one reference replication
- Designer cannot yet place true Runtime-equivalent components with rich metadata
- process-page device semantics are still weaker than the target reference screens
- template parameters are still shallow compared with the eventual replication target
- page-specific layout rules for true high-fidelity replication are not yet formalized

### Must-Fix Before V1.0.0

- stronger device asset families for process and equipment pages
- explicit visual-semantic rules for device classes
- better Designer asset organization by equipment meaning
- tighter Runtime/Designer mapping for template blocks and asset-backed nodes

## Replication Priority

### P0: Must Match

- overall page composition
- equipment semantic readability
- major process routes
- overview and video page information hierarchy
- dark industrial visual system

### P1: High-Fidelity Approximation

- secondary detail ornaments
- minor decorative framing
- lightweight trend visuals
- some supporting icons and badges

### P2: Later Enhancement

- richer animated states
- real media feeds
- deeper charting
- advanced interaction overlays

## Execution Path

1. upgrade device assets and visual semantics
2. align Designer asset browsing to device families
3. align Designer insertable nodes with Runtime component semantics
4. enrich template starters toward reference-like page skeletons
5. close the property and layout gap between design-time and runtime rendering
