> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# Industrial Asset Guidelines

## Asset Location

- Runtime SVG assets live in `runtime/assets/icons/`
- They are registered in `resources.qrc` for `qrc:/` loading

## Naming Rules

- Use lowercase kebab-case
- Prefer domain-oriented names:
  - `belt-conveyor-realistic.svg`
  - `silo-realistic.svg`
  - `crusher-realistic.svg`
  - `motor-realistic.svg`
  - `pump-realistic.svg`
  - `valve-realistic.svg`
  - `fan-realistic.svg`
  - `camera-cctv-realistic.svg`
  - `feeder-realistic.svg`
  - `chute-realistic.svg`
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

- Prefer the `*-realistic.svg` family for V1.0.0 target screens whenever the page is representing a real equipment class.
- Keep the older abstract asset family only as fallback support for non-critical placeholders and lightweight badges.

- Overview pages:
  - prefer `gauge.svg`, `camera.svg`, `status-node.svg`
  - use icons as secondary reinforcement for cards and summary zones
- Process pages:
  - prefer `belt-conveyor-realistic.svg`, `silo-realistic.svg`, `crusher-realistic.svg`, `pump-realistic.svg`, `motor-realistic.svg`, `feeder-realistic.svg`, `chute-realistic.svg`, `flow-arrow.svg`, `status-node.svg`
  - icons should cooperate with connectors and industrial glyph components
- Detail pages:
  - prefer `pump-realistic.svg`, `valve-realistic.svg`, `motor-realistic.svg`, `gauge.svg`, `status-node.svg`
  - use icons to reduce placeholder feeling in subsystem views
- Video and joint-monitor pages:
  - prefer `video-frame.svg`, `camera-cctv-realistic.svg`, `warning-triangle.svg`, `alert-badge.svg`, `trend-line.svg`, `panel-divider.svg`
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
