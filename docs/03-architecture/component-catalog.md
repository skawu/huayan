# Component Catalog

This catalog aligns the current Designer-facing component entry points with the Runtime component system used by validation templates and industrial pages.

## Goals

- Keep Designer and Runtime on the same industrial page language.
- Make component ownership and reuse paths explicit.
- Provide a stable inventory for future commercial Runtime page work.

## Status Legend

- `Runtime`: component exists in the active Runtime path.
- `Designer`: component is available from the active Designer Library.
- `Assets`: component depends on SVG assets in `runtime/assets/icons/`.

## Layout

| Component | Category | Purpose | Runtime | Designer | Assets | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `IndustrialPageHeader` | Layout | Page title, subtitle, and header summary area | Yes | Yes | Optional | Used by overview, process, detail, and video templates |
| `IndustrialRegionPanel` | Layout | Main section frame for process or overview regions | Yes | Yes | Optional | Acts as a page structuring block |
| `IndustrialPanelSurface` | Layout | Reusable surface shell for grouped template sections | Yes | No direct insert | Optional | Used to keep page-level shells out of template-local rectangles |
| `IndustrialSummaryStrip` | Layout | Bottom operator note or summary band | Yes | Yes | Optional | Shared by overview, process, detail, and video pages |

## Monitoring

| Component | Category | Purpose | Runtime | Designer | Assets | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `IndustrialMetricCard` | Monitoring | KPI block with label and value emphasis | Yes | Yes | Optional | Shared by overview and detail pages |
| `IndustrialStatusCard` | Monitoring | Compact health or state card | Yes | Yes | Optional | Used in overview and process templates |
| `IndustrialEventList` | Monitoring | Lightweight event list block | Yes | No direct insert | Optional | Runtime keeps it for overview/process/detail pages |
| `IndustrialAlarmTable` | Monitoring | Heavier alarm/event table for video and joint-monitor pages | Yes | Yes | Yes | Designer entry aligns to Runtime heavy-content table |
| `IndustrialTrendPanel` | Monitoring | Trend-like summary panel | Yes | Yes | Yes | Lightweight trend block, not a full chart system |
| `IndustrialSideStatusPanel` | Monitoring | Condensed side summary stack | Yes | Yes | Optional | Used by detail and video templates |
| `IndustrialVideoTile` | Monitoring | Monitoring tile with state and video frame placeholder | Yes | Yes | Yes | Used by video template |

## Process

| Component | Category | Purpose | Runtime | Designer | Assets | Notes |
| --- | --- | --- | --- | --- | --- | --- |
| `IndustrialConveyorSegment` | Process | Conveyor or belt segment glyph | Yes | Yes | Yes | Uses conveyor asset language |
| `IndustrialEquipmentBlock` | Process | Crusher, screen, or unit-process glyph | Yes | Yes | Yes | Uses equipment icon backing |
| `IndustrialFlowConnector` | Process | Flow direction and connection segment | Yes | Yes | Yes | Used to express process chains |
| `IndustrialSiloUnit` | Process | Silo or storage vessel glyph | Yes | Yes | Yes | Used in process templates |
| `IndustrialStatusLight` | Process | Process state point or alarm light | Yes | Yes | Yes | Used for route and equipment states |

## Widget-Facing Runtime Items

These remain available in the Designer Library because the active project model and shared widget factory still support them:

- `TextLabel`
- `Indicator`
- `TrendChart`
- `BarChart`
- `Pump`
- `Valve`
- `Tank`
- `Motor`
- `Gauge`

These are not yet fully aligned with the newer industrial template family, but they remain part of the active design path.

## Designer Mapping Rules

- Designer Library entries should prefer the real Runtime component name when a Runtime-specific industrial component exists.
- Friendly grouping belongs in the category and detail text, not in a divergent type name.
- Asset-backed Designer placeholders should keep Runtime asset references in `properties.iconSource` or `properties.assetSource`.

## Gaps To Close Next

- Add property-level metadata for each industrial component so Designer insertion is more than a geometric placeholder.
- Replace the remaining generic widget entries with industrialized variants where Runtime already has a stronger component.
- Add a documented mapping for template-specific starter sets.
- Align `IndustrialEventList` and `IndustrialAlarmTable` more explicitly so Designer can choose the lighter or heavier list block intentionally.
- Continue reducing template-local `theme` and context-access warnings so Runtime active paths are easier to maintain.
