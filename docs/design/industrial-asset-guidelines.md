# Industrial Asset Guidelines

## Asset Location

- Runtime SVG assets live in `runtime/assets/icons/`
- They are registered in `resources.qrc` for `qrc:/` loading

## Naming Rules

- Use lowercase kebab-case
- Prefer domain-oriented names:
  - `conveyor.svg`
  - `silo.svg`
  - `motor.svg`
  - `crusher.svg`
  - `status-node.svg`
  - `camera.svg`
  - `gauge.svg`
  - `flow-arrow.svg`
  - `valve.svg`
  - `pump.svg`
  - `fan.svg`
  - `warning-triangle.svg`
  - `alert-badge.svg`
  - `video-frame.svg`
  - `trend-line.svg`
  - `panel-divider.svg`

## Style Rules

- Target dark industrial SCADA backgrounds
- Use cool blue / cyan / teal as the primary operational tone
- Use amber for warnings and orange-yellow for route emphasis
- Use desaturated navy and charcoal for body fills
- Keep strokes consistent and readable at small sizes
- Avoid SaaS-style rounded illustration language and avoid emoji-like shapes

## Usage Guidance

- Overview pages:
  - prefer `gauge.svg`, `camera.svg`, `status-node.svg`
  - use icons as secondary reinforcement for cards and summary zones
- Process pages:
  - prefer `conveyor.svg`, `silo.svg`, `crusher.svg`, `motor.svg`, `flow-arrow.svg`, `status-node.svg`
  - icons should cooperate with connectors and industrial glyph components
- Detail pages:
  - prefer `motor.svg`, `gauge.svg`, `status-node.svg`
  - use icons to reduce placeholder feeling in subsystem views
- Video and joint-monitor pages:
  - prefer `video-frame.svg`, `camera.svg`, `warning-triangle.svg`, `alert-badge.svg`, `trend-line.svg`, `panel-divider.svg`
  - combine video assets with alarm tables, trend panels, and side status items

## Color Rules

- Base dark fills should stay in the `#08111a` to `#102637` family
- Primary line tones should stay in the `#214767` to `#2dc6ff` family
- Success state should stay near `#4bd6a3`
- Warning state should stay near `#ffb24d`
- Alarm state should stay near `#ff6f6f`

## Extension Rules

- Add new SVGs before adding heavier bitmap assets
- Prefer reusable assets that can serve multiple templates
- When upgrading a glyph component, keep structure in QML and let SVG provide the visual anchor
- Do not build one-off page-private assets when a reusable industrial icon can cover the need
