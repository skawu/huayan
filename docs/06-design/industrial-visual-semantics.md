> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# Industrial Visual Semantics

## Core Rule

If an icon or glyph cannot help an industrial user recognize the equipment semantic quickly, it is not acceptable for V1.0.0.

## Device Language Rules

### Conveying

- Conveyors must read as belt or transfer equipment, not as generic rounded bars.
- Feeders and chutes must be visually distinct from conveyors.
- Use:
  - `belt-conveyor-realistic.svg`
  - `feeder-realistic.svg`
  - `chute-realistic.svg`
- Do not use a generic panel block to represent conveying equipment.

### Storage

- Silos, bins, and storage vessels must read as containers with clear body and discharge shape.
- Use:
  - `silo-realistic.svg`
- Do not replace storage equipment with generic boxes or metric cards.

### Crushing / Process Equipment

- Crushers and heavy process units must look like equipment housings, not just orange rectangles.
- Use:
  - `crusher-realistic.svg`
- Generic process blocks are only acceptable for temporary placeholders outside V1.0.0 targets.

### Pumps & Valves

- Pumps, valves, and motors must use equipment-specific assets when they represent actual devices.
- Use:
  - `pump-realistic.svg`
  - `valve-realistic.svg`
  - `motor-realistic.svg`
- Do not use the same icon for pump, valve, and motor families.

### Ventilation

- Fan and airflow equipment must be distinct from pump and motor equipment.
- Use:
  - `fan-realistic.svg`

### Video & Monitoring

- Video pages must use surveillance-oriented camera language, not generic media icons.
- Use:
  - `camera-cctv-realistic.svg`
  - `video-frame.svg`
  - `warning-triangle.svg`
  - `alert-badge.svg`

## Boundary Rules

### Asset vs Glyph vs Layout

- Use device assets when the user needs to recognize a real equipment type.
- Use glyph components when the user needs reusable runtime behavior plus device semantics.
- Use pure layout containers only for panel framing, grouping, and non-device regions.

### Flow Connectors and Direction

- `IndustrialFlowConnector` is for route expression, not for equipment identity.
- Arrows and connectors cannot substitute for feeder, chute, conveyor, or pump semantics.

### Status Points

- `IndustrialStatusLight` is for operational state, not for device identity.
- A status point may accompany equipment, but cannot replace equipment representation.

### Video Tiles

- `IndustrialVideoTile` represents monitoring surface composition.
- The device semantic for camera monitoring comes from camera and frame assets, not only from a dark rectangle.

## V1.0.0 Rejection Rules

The following are not acceptable for V1.0.0 target screens:

- generic rounded rectangle used as a conveyor, silo, or crusher substitute
- one abstract icon reused for multiple equipment families
- layout cards used as stand-ins for process equipment
- device pages where industrial users cannot tell pump from valve from fan from motor quickly

## Current Approved Asset Families

- Conveying:
  - `belt-conveyor-realistic.svg`
  - `feeder-realistic.svg`
  - `chute-realistic.svg`
- Storage:
  - `silo-realistic.svg`
- Crushing:
  - `crusher-realistic.svg`
- Pumps & Valves:
  - `pump-realistic.svg`
  - `valve-realistic.svg`
  - `motor-realistic.svg`
- Ventilation:
  - `fan-realistic.svg`
- Video & Monitoring:
  - `camera-cctv-realistic.svg`
  - `video-frame.svg`
  - `warning-triangle.svg`
  - `alert-badge.svg`
