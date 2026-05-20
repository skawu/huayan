> Status: scoped-reference
> 本文档为特定功能的 PRD 或设计参考，不作为当前产品或技术架构事实源。
> 如与 canonical 架构冲突，请以以下文档为准：
> - `docs/00-project/documentation-index.md`
> - `docs/01-product/business-architecture.md`
> - `docs/03-architecture/technical-architecture.md`
> - `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md`

# Product Visual Baseline

## Target

The target is an industrial configuration product UI, not a demo dashboard and not a concept mockup.

The UI should communicate:

- operational hierarchy
- equipment and area context
- status priority
- repeatable command-layout discipline

## Color Baseline

- Background:
  - deep blue-black base
  - subtle tonal separation between shell, panel, and active monitoring zones
- Accent:
  - one primary cyan-blue accent for command guidance and key path emphasis
- Success:
  - restrained green for healthy state
- Warning:
  - amber for watch / alarm emphasis
- Alarm:
  - reserved stronger warning tone, used sparingly

## Hierarchy Baseline

- Page title must clearly outrank section labels.
- Section labels must clearly outrank local notes.
- Primary monitoring zones must visually outweigh secondary summary rails.
- Summary rails must read as operational side systems, not as generic cards.
- Bottom strips must read as one continuous information band, not a row of unrelated tiles.

## Typography Baseline

- Page title: highest emphasis, strong weight
- Section labels: compact uppercase or industrial short labels
- KPI value: larger than surrounding copy, but still subordinate to page title
- Notes and helper text: muted, compact, never stronger than status data

## Acceptable Industrial Product Feel

- clear operational focus
- consistent panel language
- stable spacing rhythm
- restrained decoration
- strong visual priority between center, rail, and support information

## Not Acceptable

- prototype-like card piles
- equal-weight blocks with no visual command center
- decorative accents without information hierarchy
- over-bright consumer-dashboard styling
- inconsistent tag, note, and status language

## Competitive Product Lessons To Reuse

- center the operator on one primary posture zone
- push alarms and events into a clearly ranked side system
- keep top bands concise and scannable
- make the whole screen feel standardized and reusable

## First Applied Alignment In This Round

The second P0 overview page was lightly aligned to this baseline by:

- strengthening the main-region visual center
- making the summary rail more clearly status-first and alarm-second
- reducing bottom-strip card feel in favor of a more continuous operations band
