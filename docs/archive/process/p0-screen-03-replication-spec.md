# P0 Screen 03 Replication Spec

## Target Type

Third P0 page: video monitoring / joint monitoring page.

## Page Structure

- top command header
- dominant joint video wall
- right-side operations rail for state, alarm, and event watch
- alarm verification list inside the rail
- bottom joint-monitor information band

## Current Foundation

- existing `IndustrialVideoTile`, `IndustrialSideStatusPanel`, `IndustrialEventList`, `IndustrialAlarmTable`, and `IndustrialSummaryStrip`
- existing `IndustrialVideoTemplate.qml` as prototype baseline
- `RuntimeShell.qml` and `DesignerShell.qml` already support template-driven preview pages

## Current Gaps

- no dedicated third P0 page path
- no video-page-specific starter/assembly path in Designer
- no product-facing third P0 page document to anchor later收口

## This Round Scope

- create dedicated `IndustrialVideoP0Template.qml`
- connect third P0 page to runtime preview shell
- add third P0 template entry and starter/assembly path in Designer
- keep this round focused on first-pass high-fidelity kickoff rather than freeze-level收口
