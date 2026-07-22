---
title: Huayan Design System Specification
version: 1.0.0
status: draft
domain: design
maintainer: Project Owner
sources:
  - docs/06-design/product-design-system-v1.md
  - docs/06-design/design-tokens-v1.md
  - docs/06-design/brand-system-v1.md
  - docs/06-design/icon-and-asset-guidelines-v1.md
  - docs/06-design/industrial-visual-semantics.md
  - docs/06-design/industrial-asset-guidelines.md
  - docs/06-design/product-visual-baseline.md
  - docs/06-design/resource-system-v1.md
  - docs/06-design/README_EN.md
---

# Huayan Design System Specification

## 1. Overview

Huayan is a model driven industrial application platform. The design system defines the visual language, component rules, token system, brand identity, and asset guidelines used consistently by Designer and Runtime.

The design system serves two primary contexts:

```text
Designer = engineering IDE for offline modeling and online commissioning
Runtime = user interaction layer for runtime monitoring and operation
```

Both contexts share a unified token system and brand identity. Runtime adds industrial specific visual semantics. Designer adds engineering focused interaction patterns.

---

## 2. UI/UX Design Principles

### 2.1 Core Design Principles

**Purpose**: Establish the foundational product visual direction and interaction philosophy.

**Rules**:

| Principle | Description |
|---|---|
| Operational hierarchy first | UI must communicate operational priority, equipment context, and status hierarchy clearly |
| Repeatable command layout | Pages must follow consistent panel language and spacing rhythm, not ad hoc card piles |
| Restrained decoration | Industrial UI does not use consumer dashboard over brightness or decorative accents without information value |
| Status priority | Alarm and warning states must visually outrank normal operational information |
| Center rail support discipline | Primary monitoring zone must visually outweigh secondary summary rails; top bands stay concise |

**Key Points**:

- Target is an industrial configuration product UI, not a demo dashboard and not a concept mockup
- Acceptable product feel: clear operational focus, consistent panel language, stable spacing rhythm, restrained decoration, strong visual priority between center, rail, and support information
- Not acceptable: prototype like card piles, equal weight blocks with no visual command center, decorative accents without information hierarchy, over bright consumer dashboard styling, inconsistent tag/note/status language

### 2.2 Visual Hierarchy

**Purpose**: Define how page elements relate to each other in visual weight.

**Rules**:

| Element | Visual Weight |
|---|---|
| Page title | Highest emphasis, strong weight |
| Section labels | Compact uppercase or industrial short labels |
| KPI values | Larger than surrounding copy, subordinate to page title |
| Notes and helper text | Muted, compact, never stronger than status data |

### 2.3 Industrial Product Lessons

**Purpose**: Apply competitive product lessons to the visual direction.

**Rules**:

- Center the operator on one primary posture zone
- Push alarms and events into a clearly ranked side system
- Keep top bands concise and scannable
- Make the whole screen feel standardized and reusable

**Source**: `docs/06-design/product-visual-baseline.md`

---

## 3. Design Token System

### 3.1 Token Files

**Purpose**: Centralize all design decisions into reusable token files.

**Rules**:

| Token File | Path | Scope |
|---|---|---|
| Shared tokens | `shared/qml/theme/HySharedDesignTokens.qml` | Brand mapping, base values shared by Designer and Runtime |
| Runtime tokens | `runtime/qml/theme/HyDesignTokens.qml` | Runtime specific semantic tokens, overrides shared tokens |

### 3.2 Token Categories

**Purpose**: Define which visual properties are tokenized.

**Rules**:

| Category | Tokens | Usage Rule |
|---|---|---|
| Color | Primary accent, background, success, warning, alarm, surface tones | All UI color values must come from tokens, not hardcoded |
| Spacing | `spaceXs`, `spaceSm`, `spaceMd`, `spaceLg`, `spaceXl` | Panels, cards, status areas must use spacing tokens |
| Corner radius | Token defined values | All component corner radii must use tokens |
| Stroke / border | Token defined values | All borders and dividers must use tokens |
| Typography | `fontXs`, `fontSm`, `fontMd`, `fontLg`, `fontXl` | All text sizes must use font tokens |

### 3.3 Naming Convention

**Purpose**: Ensure consistent token naming across shared and runtime token files.

**Rules**:

- Spacing tokens: `space` + size suffix (Xs, Sm, Md, Lg, Xl)
- Font tokens: `font` + size suffix (Xs, Sm, Md, Lg, Xl)
- Color tokens: semantic name describing use, not raw color value
- Retired: `shared/designtokens/` no longer used

### 3.4 Usage Rules

**Purpose**: Enforce token discipline in all UI code.

**Rules**:

1. Formal components must use tokens, not hardcoded colors and spacing
2. Shared tokens carry brand mapping; Runtime tokens carry runtime semantic meaning
3. To add a new token, add to both `HySharedDesignTokens.qml` and `HyDesignTokens.qml` if needed by both contexts
4. Tokens may not be bypassed with inline color/space values in QML files

**Source**: `docs/06-design/design-tokens-v1.md`

---

## 4. Color System and Theme

### 4.1 Color Palette

**Purpose**: Define the industrial color system for all Huayan UI surfaces.

**Rules**:

| Role | Color Range | Usage |
|---|---|---|
| Background base | `#08111a` to `#102637` | Deep blue black, dark industrial SCADA background |
| Primary accent | `#214767` to `#2dc6ff` | Cyan blue for command guidance and key path emphasis |
| Success state | Near `#4bd6a3` | Healthy operational state |
| Warning state | Near `#ffb24d` | Amber for watch / alarm emphasis |
| Alarm state | Near `#ff6f6f` | Critical alarm, used sparingly |
| Body fills | Desaturated navy and charcoal | Equipment body fills, secondary surfaces |

### 4.2 Theme Structure

**Purpose**: Support dark theme as default for industrial monitoring contexts.

**Rules**:

- Default theme is dark (deep blue black base)
- Subtle tonal separation between shell, panel, and active monitoring zones
- Cool blue / cyan / teal as primary operational tone
- Amber for warnings, orange yellow for route emphasis
- Theme values are stored in token files, not duplicated in component code

**Source**: `docs/06-design/product-visual-baseline.md`, `docs/06-design/industrial-asset-guidelines.md`

---

## 5. Typography and Spacing

### 5.1 Typography

**Purpose**: Establish a consistent type system for industrial UI readability.

**Rules**:

| Token | Purpose |
|---|---|
| `fontXs` | Notes, helper text, muted labels |
| `fontSm` | Compact section labels, secondary data |
| `fontMd` | Body text, KPI values, table content |
| `fontLg` | Section titles, emphasized data |
| `fontXl` | Page titles, highest emphasis |

### 5.2 Spacing

**Purpose**: Maintain consistent spacing rhythm across all UI surfaces.

**Rules**:

| Token | Purpose |
|---|---|
| `spaceXs` | Tight inner padding, inline gaps |
| `spaceSm` | Compact element spacing, button padding |
| `spaceMd` | Default panel padding, card margin |
| `spaceLg` | Section separation, wide spacing |
| `spaceXl` | Page margins, major section breaks |

**Source**: `docs/06-design/design-tokens-v1.md`

---

## 6. Brand System

### 6.1 Brand Identity

**Purpose**: Define the Huayan brand name and usage rules.

**Rules**:

| Element | Value |
|---|---|
| Chinese brand | 华颜 |
| English name | Huayan SCADA |
| Product platform | 华颜工业 SCADA 平台 |
| Designer product | 华颜 Designer |
| Runtime product | 华颜 Runtime |

### 6.2 Language Priority

**Purpose**: Define language usage within the product.

**Rules**:

- Documentation defaults to Chinese first
- UI copy defaults to Chinese first
- Technical terms may remain in English but must not dominate

### 6.3 Logo Direction

**Purpose**: Preliminary logo guidance before final visual design.

**Rules**:

- Current phase locks documentation identity, does not produce final logo visuals
- Future direction: industrial feel, modern aesthetic, dark monitoring scenario compatibility

### 6.4 Naming Conventions

**Purpose**: Ensure consistent component and entry point naming.

**Rules**:

- Formal base components use `Hy*` prefix
- Formal entry points use `HyDesigner*` / `HyRuntime*`
- `legacy` and `deprecated` naming is not used as formal main paths
- Panels, cards, status, summary, and alarm components must depend on unified tokens

**Source**: `docs/06-design/brand-system-v1.md`, `docs/06-design/product-design-system-v1.md`

---

## 7. Icon and Asset Guidelines

### 7.1 SVG Style

**Purpose**: Define a consistent vector style for all icons and assets.

**Rules**:

| Rule | Value |
|---|---|
| Stroke width | 2px uniform for all SVG icons |
| Stroke linecap | Round (`stroke-linecap: round`) |
| Color source | Design token semantic palette |
| Primary accent | `#90CAF9` (industrial blue) |
| General icon viewBox | `0 0 24 24` |
| Device icon viewBox | `0 0 48 48` |
| Vector purity | Pure SVG, no embedded bitmaps |
| Format | Standard XML, no external references |

### 7.2 Size Recommendations

**Purpose**: Define icon sizes for different UI contexts.

**Rules**:

| Use Case | Size | Example |
|---|---|---|
| General icon | 24x24 | Toolbar, button, status indicator |
| Device icon | 48x48 | Industrial equipment, process node |
| Placeholder | 320x240 | Video placeholder, empty state |
| Background | Proportional | Panel background, card texture |
| Process resource | Proportional | Arrow, connector, divider |

### 7.3 SVG vs PNG Rules

**Purpose**: Determine when to use SVG versus PNG.

**Rules**:

- SVG preferred for: general icons, device icons, placeholders, process resources
- PNG allowed only when SVG cannot express complex textures or photographic content
- PNG must be compressed, maximum 500KB per file
- PNG must use sRGB color space

### 7.4 Prohibitions

**Purpose**: Define what must never be committed as assets.

**Rules**:

1. No unauthorized or unknown source images
2. No images with personal information, screenshots, or watermarks
3. No font files (.ttf, .otf, .woff etc.)
4. No low quality, blurry, or inconsistent icons
5. No Chinese characters, spaces, or special characters in resource paths
6. Designer and Runtime must not maintain separate asset sets
7. No deep relative paths for resource references (e.g. `../../assets/icons/`)
8. No project unrelated image assets

### 7.5 Industrial SVG Naming

**Purpose**: Define file naming for industrial asset SVGs.

**Rules**:

- Use lowercase kebab-case
- Domain oriented names preferred
- Use `-realistic` suffix for detailed equipment assets
- Use base name without suffix for abstract / lightweight variants

**Examples**:
- `belt-conveyor-realistic.svg`, `silo-realistic.svg`, `crusher-realistic.svg`
- `pump-realistic.svg`, `valve-realistic.svg`, `motor-realistic.svg`
- `fan-realistic.svg`, `camera-cctv-realistic.svg`, `feeder-realistic.svg`
- `conveyor.svg`, `silo.svg`, `motor.svg`, `crusher.svg`, `valve.svg`, `pump.svg`

**Source**: `docs/06-design/icon-and-asset-guidelines-v1.md`

---

## 8. Industrial Visual Semantics

### 8.1 Core Principle

**Purpose**: Ensure every icon and asset communicates equipment semantics clearly for industrial users.

**Rule**: If an icon or glyph cannot help an industrial user recognize the equipment semantic quickly, it is not acceptable for target-grade screens.

### 8.2 Equipment Specific Rules

**Purpose**: Define visual distinction rules for each equipment family.

**Rules**:

| Equipment Family | Visual Requirement | Must Use | Must Not Use |
|---|---|---|---|
| Conveying | Belt or transfer appearance, not generic bars | `belt-conveyor-realistic.svg`, `feeder-realistic.svg`, `chute-realistic.svg` | Generic panel block |
| Storage | Container shape with body and discharge | `silo-realistic.svg` | Generic boxes or metric cards |
| Crushing / Process | Equipment housing look | `crusher-realistic.svg` | Orange rectangles |
| Pumps & Valves | Equipment specific, distinct per type | `pump-realistic.svg`, `valve-realistic.svg`, `motor-realistic.svg` | Same icon across families |
| Ventilation | Distinct from pump/motor | `fan-realistic.svg` | Generic equipment icon |
| Video / Monitoring | Surveillance camera language | `camera-cctv-realistic.svg`, `video-frame.svg`, `warning-triangle.svg`, `alert-badge.svg` | Generic media icons |

### 8.3 Asset vs Glyph vs Layout

**Purpose**: Define when to use device assets vs glyph components vs layout containers.

**Rules**:

| Element | When to Use |
|---|---|
| Device asset | When user needs to recognize a real equipment type |
| Glyph component | When user needs reusable runtime behavior plus device semantics |
| Layout container | Only for panel framing, grouping, and non device regions |

### 8.4 Flow Connector Rules

**Purpose**: Define the role of flow connectors.

**Rules**:

- `IndustrialFlowConnector` is for route expression, not equipment identity
- Arrows and connectors cannot substitute for feeder, chute, conveyor, or pump semantics

### 8.5 Status Points

**Purpose**: Define the role of status indicators.

**Rules**:

- `IndustrialStatusLight` is for operational state, not for device identity
- A status point may accompany equipment but cannot replace equipment representation

### 8.6 Video Tiles

**Purpose**: Define video monitoring visual rules.

**Rules**:

- `IndustrialVideoTile` represents monitoring surface composition
- Device semantic for camera monitoring comes from camera and frame assets, not only from a dark rectangle

### 8.7 Target-Grade Screen Rejection Rules

**Purpose**: Define what is unacceptable for target-grade industrial screens.

**Rules**:

1. Generic rounded rectangle used as a conveyor, silo, or crusher substitute
2. One abstract icon reused for multiple equipment families
3. Layout cards used as stand-ins for process equipment
4. Device pages where industrial users cannot tell pump from valve from fan from motor quickly

### 8.8 Color Rules for Industrial Assets

**Purpose**: Define color constraints for industrial SVG assets.

**Rules**:

| Element | Color Range |
|---|---|
| Base dark fills | `#08111a` to `#102637` |
| Primary line tones | `#214767` to `#2dc6ff` |
| Success state | Near `#4bd6a3` |
| Warning state | Near `#ffb24d` |
| Alarm state | Near `#ff6f6f` |

### 8.9 Asset Style Rules

**Purpose**: Define visual style rules for industrial SVGs.

**Rules**:

- Target dark industrial SCADA backgrounds
- Use cool blue / cyan / teal as primary operational tone
- Use amber for warnings, orange yellow for route emphasis
- Use desaturated navy and charcoal for body fills
- Keep strokes consistent and readable at small sizes
- Avoid SaaS style rounded illustration language
- Avoid emoji like shapes

### 8.10 Page Type Usage

**Purpose**: Define which assets to use by page type.

**Rules**:

| Page Type | Preferred Assets |
|---|---|
| Overview | `gauge.svg`, `camera.svg`, `status-node.svg` |
| Process | `belt-conveyor-realistic.svg`, `silo-realistic.svg`, `crusher-realistic.svg`, `pump-realistic.svg`, `motor-realistic.svg`, `feeder-realistic.svg`, `chute-realistic.svg`, `flow-arrow.svg`, `status-node.svg` |
| Detail | `pump-realistic.svg`, `valve-realistic.svg`, `motor-realistic.svg`, `gauge.svg`, `status-node.svg` |
| Video / Joint monitoring | `video-frame.svg`, `camera-cctv-realistic.svg`, `warning-triangle.svg`, `alert-badge.svg`, `trend-line.svg`, `panel-divider.svg` |

### 8.11 Extension Rules

**Purpose**: Define how to add new industrial assets.

**Rules**:

- Add new SVGs before adding heavier bitmap assets
- Prefer reusable assets that can serve multiple templates
- When upgrading a glyph component, keep structure in QML and let SVG provide the visual anchor
- Do not build one off page private assets when a reusable industrial icon can cover the need

**Source**: `docs/06-design/industrial-visual-semantics.md`, `docs/06-design/industrial-asset-guidelines.md`

---

## 9. Resource System

### 9.1 Resource Layers

**Purpose**: Define the three layer resource hierarchy.

**Rules**:

| Layer | Description | Path |
|---|---|---|
| Shared resource layer | Formal resources shared by Designer and Runtime | `shared/resources/` |
| Component resource layer | Default resources embedded in component QML | Component inline definitions |
| Project resource layer | Custom resources referenced by user projects | Project file path |

**Hard rule**: Designer and Runtime must not maintain separate independent resource paths. All formal resources must come from `shared/resources/`.

### 9.2 Resource Directory Structure

**Purpose**: Define the canonical directory layout for shared resources.

**Rules**:

```
shared/resources/
├── icons/            # General icons (ic_*.svg)
├── images/           # Image resources (img_*.png)
├── illustrations/    # Illustration resources (illus_*.svg)
├── placeholders/     # Placeholder graphics (ph_*.svg)
├── backgrounds/      # Background resources (bg_*.svg / bg_*.png)
├── devices/          # Industrial device icons (dev_*.svg)
└── process/          # Process flow resources (proc_*.svg)
```

### 9.3 Naming Conventions

**Purpose**: Define resource file naming prefixes.

**Rules**:

| Prefix | Category | Example |
|---|---|---|
| `ic_` | General icon | `ic_alarm.svg`, `ic_settings.svg` |
| `img_` | Image | `img_editor_background.png` |
| `illus_` | Illustration | `illus_welcome.svg` |
| `ph_` | Placeholder | `ph_video.svg`, `ph_no_data.svg` |
| `bg_` | Background | `bg_dark_panel.svg` |
| `dev_` | Device icon | `dev_pump.svg`, `dev_motor.svg` |
| `proc_` | Process resource | `proc_flow_arrow.svg` |

### 9.4 QML Resource Usage

**Purpose**: Define how to reference resources in QML code.

**Rules**:

- Use `qrc:/` prefix for all resource references
- All shared resources must be registered in the top level `resources.qrc`
- QRC prefix is `/`

**Examples**:

```qml
source: "qrc:/shared/resources/icons/ic_alarm.svg"
source: "qrc:/shared/resources/devices/dev_pump.svg"
source: "qrc:/shared/resources/placeholders/ph_video.svg"
```

### 9.5 Designer Resource Mapping

**Purpose**: Define how Designer maps component types to resource paths.

**Rules**:

| Component Type | Resource Path |
|---|---|
| `devices/` | `shared/resources/devices/` |
| `process/` | `shared/resources/process/` |
| `icons/` | `shared/resources/icons/` |
| `placeholders/` | `shared/resources/placeholders/` |
| `backgrounds/` | `shared/resources/backgrounds/` |

### 9.6 Resource to Component Mapping

**Purpose**: Define which resources are used by which components.

**Rules**:

| Component | Resources |
|---|---|
| HyStatusLight | `ic_status_normal.svg`, `ic_status_abnormal.svg` |
| HyAlarmTable | `ic_alarm.svg`, `ic_alarm_ack.svg` |
| IndustrialVideoTile | `ph_video.svg`, `dev_camera.svg`, `ic_alarm.svg`, `ic_status_normal.svg` |
| IndustrialSiloUnit | `dev_silo.svg` |
| IndustrialEquipmentBlock | `dev_crusher.svg` |
| IndustrialConveyorSegment | `dev_conveyor.svg` |
| IndustrialFlowConnector | `proc_flow_arrow.svg` |
| IndustrialTrendPanel | `proc_flow_arrow.svg` |

### 9.7 Resource to Example Mapping

**Purpose**: Define which resources are used by which example projects.

**Rules**:

| Example Project | Resources |
|---|---|
| conveyor-line-monitoring | `dev_conveyor.svg`, `dev_crusher.svg`, `dev_silo.svg` |
| pump-station-monitoring | `dev_pump.svg`, `dev_motor.svg`, `dev_valve.svg` |
| silo-storage-monitoring | `dev_silo.svg`, `dev_conveyor.svg` |
| video-joint-monitoring | `dev_camera.svg`, `ic_alarm.svg`, `ic_status_normal.svg`, `ph_video.svg` |
| power-environment-monitoring | `dev_fan.svg`, `dev_gauge.svg`, `dev_sensor.svg` |

### 9.8 Placeholder Resources

**Purpose**: Define placeholder resources for empty states.

**Rules**:

| Resource | Use |
|---|---|
| `ph_video.svg` | Video signal lost or no signal placeholder |
| `ph_trend_bg.svg` | Trend chart background placeholder |
| `ph_no_data.svg` | No data state placeholder |
| `ph_empty_alarm.svg` | Alarm empty state placeholder |
| `ph_empty_page.svg` | Page empty state placeholder |

### 9.9 Resource Maintenance Rules

**Purpose**: Define how resources are maintained and governed.

**Rules**:

1. New resources must be placed in `shared/resources/` under the appropriate subdirectory
2. New resources must follow naming conventions
3. New resources must be registered in `resources.qrc`
4. Designer and Runtime must not maintain resource copies independently
5. Deep relative paths for resource references are prohibited
6. Unauthorized, low quality, or personally identifiable images must not be committed
7. Resource changes must be synced with `docs/06-design/resource-system-v1.md`

**Source**: `docs/06-design/resource-system-v1.md`

---

## 10. Component Design Rules

### 10.1 Component Dependency Rules

**Purpose**: Ensure all UI components depend on unified design tokens.

**Rules**:

- Panels, cards, status, summary, and alarm components must depend on unified tokens
- Block level areas in pages should reuse formal base shells rather than hand coding visual blocks
- Both Runtime and Designer must follow unified brand and hierarchy rules

### 10.2 Component Naming

**Purpose**: Define component naming conventions.

**Rules**:

- Base components use `Hy*` prefix
- Industrial glyph components use `Industrial*` prefix
- Entry point shells use `HyDesigner*` / `HyRuntime*`
- Retired: `legacy` and `deprecated` prefixes are not used for formal main paths

### 10.3 Example Component Resource Requirements

**Purpose**: Define resource rules for example projects.

**Rules**:

- Example projects must reference formal resources under `shared/resources/`
- Example projects must not reference Designer or Runtime internal paths directly
- Example project components use shared resources through QML component internal resource paths automatically
- Example project files (`.huayan.json`) do not store resource paths directly; resources are managed by component internals

**Source**: `docs/06-design/product-design-system-v1.md`, `docs/06-design/icon-and-asset-guidelines-v1.md`

---

## 11. Toolchain

### 11.1 Token Files

**Purpose**: Define the canonical files that store design token values.

**Rules**:

| File | Location |
|---|---|
| Shared design tokens | `shared/qml/theme/HySharedDesignTokens.qml` |
| Runtime design tokens | `runtime/qml/theme/HyDesignTokens.qml` |

### 11.2 Resource Registration

**Purpose**: Define how resources are registered for QML consumption.

**Rules**:

- All shared resources are registered in the top level `resources.qrc`
- QRC prefix is `/`
- New resources must be added to `resources.qrc` when created

### 11.3 Asset Storage

**Purpose**: Define where SVG asset files are stored.

**Rules**:

| Location | Content |
|---|---|
| `shared/resources/` | All shared resources (icons, images, devices, process, placeholders, backgrounds, illustrations) |
| `runtime/assets/icons/` | Runtime specific SVG assets (industrial device SVGs) |

### 11.4 Designer Resource Mapping

**Purpose**: Define how the Designer resolves asset paths.

**Rules**:

- `HyDesignerWindow.qml` provides `assetRelativePath()` function
- Maps component types to resource paths under `shared/resources/`

**Source**: `docs/06-design/resource-system-v1.md`

---

## 12. References

- `docs/06-design/product-design-system-v1.md` - Component naming, brand rules, design principles
- `docs/06-design/design-tokens-v1.md` - Token categories, naming conventions, usage rules
- `docs/06-design/brand-system-v1.md` - Brand identity, language priority, logo direction
- `docs/06-design/icon-and-asset-guidelines-v1.md` - SVG style, size, naming, prohibitions
- `docs/06-design/industrial-visual-semantics.md` - Equipment semantic rules, target-grade rejection rules
- `docs/06-design/industrial-asset-guidelines.md` - Color rules, page type usage, extension rules
- `docs/06-design/product-visual-baseline.md` - Visual baseline, hierarchy, acceptable product feel
- `docs/06-design/resource-system-v1.md` - Resource layers, directory structure, naming, maintenance
- `docs/06-design/README_EN.md` - Design directory entry, recommended starting points

---

## 13. Implementation Note — 路径对账（与代码实际对齐）

> 本小节为**实现层对账说明**，不修改前文（§3 / §9 / §11）中 `shared/resources/`、`shared/qml/theme/` 的**文档口径**。前文保留不变，本小节仅记录代码仓库中的真实落地路径，避免后续读者因文档口径与实现不一致而困惑。

### 13.1 资产路径（SVG 图元 / 图标）

| 文档口径（spec §9） | 代码实际路径 | QRC 引用前缀 |
|---|---|---|
| `shared/resources/` | `assets/primitives/` | `qrc:/assets/primitives/...` |

- 所有工业 SVG 图元（设备、图标、状态、流程、背景等）实际存放于 `assets/primitives/`，按 `icons/`、`devices/`、`status/`、`process/`、`backgrounds/` 等子目录组织（详见 `assets/CATALOG.md`）。
- 设备图元按技术域分目录：`assets/primitives/devices/<技术域>/`（如 `material/`、`fluid/`、`drive/`、`electrical/`、`computing/`、`measure/`、`mining/`）。
- 所有资源统一在顶层 `resources.qrc` 注册，QRC prefix 为 `/`，引用形如：
  ```qml
  Image { source: "qrc:/assets/primitives/devices/material/device-belt-conveyor-realistic.svg" }
  ```
- 新增资产（含 `-realistic` 详细设备资产）一律遵循 `assets/primitives` 约定，落盘后须在 `resources.qrc` 登记；QML 内禁止深相对路径（如 `../../assets/...`）。

### 13.2 Token 路径（设计令牌）

| 文档口径（spec §3 / §11） | 代码实际路径 | 作用域 |
|---|---|---|
| `shared/qml/theme/HySharedDesignTokens.qml` | `apps/common/qml/theme/HySharedDesignTokens.qml` | Designer / Runtime 共享的语义令牌（品牌映射、基础色、间距、圆角、字号、状态色） |
| `runtime/qml/theme/HyDesignTokens.qml` | `apps/runtime/qml/theme/HyDesignTokens.qml` | Runtime 专属语义令牌，可覆盖共享令牌 |

- 新增令牌若 Designer 与 Runtime 均需要，应同时登记到 `HySharedDesignTokens.qml` 与 `HyDesignTokens.qml`（见 spec §3.4）。
- QML 组件内通过相对目录 import 引用，例如：
  ```qml
  import "../../../apps/common/qml/theme" as SharedTokens   // 位于 apps/<ctx>/qml/components/ 下
  property var tokens: SharedTokens.HySharedDesignTokens {}
  // 取值：tokens.colorBgPanel / tokens.colorBorder / tokens.spaceMd / tokens.radiusLg / tokens.fontXl
  ```
- 组件不得再散落硬编码颜色 / 间距 / 圆角值；既有硬编码处应逐步迁移到令牌（参见 token 合规审计结论）。

### 13.3 命名与后缀

- 设备详细资产使用 `-realistic` 后缀（如 `device-belt-conveyor-realistic.svg`），抽象 / 轻量变体使用无后缀基名（如 `device-motor.svg`），均遵循小写 kebab-case（见 spec §7.5）。
- 新资产尺寸遵循 `assets/CATALOG.md`：设备图元 `64×64`（viewBox `0 0 64 64`），UI 图标 `24×24`。
