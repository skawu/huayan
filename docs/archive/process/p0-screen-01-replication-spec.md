# P0 Screen 01 Replication Spec

## Target Page

- Selected target: conveying and process-flow monitoring page
- Reason for selecting it first:
  - It is the fastest way to expose whether the project can express real industrial device semantics.
  - It stresses the exact capabilities that V1.0.0 cannot avoid: conveyor routing, transfer chutes, storage bins, crusher units, state points, and dense SCADA layout hierarchy.
  - If this page cannot be reproduced with high fidelity, the later overview and video pages will remain superficial.

## Page Breakdown

### Page Regions

- Top industrial header
- Top KPI strip
- Main process region
- Right-side dispatch and route summary
- Bottom operator note and summary strip

### Device Chain

- Raw coal bunker / source bin
- Main conveyor segment CV-01
- Primary crusher
- Main conveyor segment CV-02
- Feed gate / feeder node
- Transfer chute
- Route split to Silo A and Silo B

### Device Types

- Conveyor
- Silo / storage bin
- Crusher
- Feeder / gate
- Chute / transfer node
- Route status light

### Text Blocks

- Page title and subtitle
- Region labels
- Route notes
- Operator summary strip
- Alarm / event list

### Status and Summary

- Route state
- Equipment health
- Alert summary
- Alarm / event list
- Bottom summary notes

## Key Gaps Before This PR-O Pass

### Runtime Gaps

- Process page still looked like a structured prototype, not a reference-oriented page.
- Device glyphs were still partially perceived as SVG stickers on top of abstract containers.
- The route split, transfer chute, and conveying mainline lacked the density and hierarchy of a commercial SCADA page.
- The page framing, region decoration, and information layering were still below the reference-screen expectation.

### Designer Gaps

- There was no explicit P0 process replica page entry.
- Asset browsing was semantic, but not yet tightly focused on the first replication target.
- Process replica assets were not grouped around the exact page families needed for the first high-fidelity page.

## Scope Of This PR-O Pass

### In Scope

- Upgrade the existing process page into the first P0 reference-oriented replica page.
- Improve conveyor, equipment, and silo glyph integration so that device shapes feel embedded in the glyphs.
- Rework process-region structure, hierarchy, annotations, and route density.
- Add a P0-specific process page starter in Designer.
- Reorganize Designer asset access around the first replica page needs.

### Out Of Scope

- Full one-to-one completion of every reference page
- Runtime protocol or data binding expansion
- New generic page template families
- Full Designer editing parity for every P0 asset and glyph
- Real video or chart engines

## P0 Acceptance Bar For This Round

- Runtime contains one page that is visibly more reference-oriented than all previous pages.
- The main process region clearly reads as a conveying and storage control page.
- Conveyor, crusher, silo, feeder, and chute glyphs are more integrated and less like icon overlays.
- Designer exposes a concrete entry and asset grouping for the first P0 page.

## Follow-Up After This PR-O Pass

- Refine the first P0 page against specific owner annotations.
- Add more realistic transfer, drive, and bin accessory assets where needed.
- Push Designer from "template starter" toward "replica-capable page assembly" for this exact page family.
