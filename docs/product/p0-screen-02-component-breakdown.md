# P0 Screen 02 Component Breakdown

## Scope

This document tracks the second P0 page after its first Runtime kickoff. The page type is the central control overview page, with emphasis on plant posture, KPI density, dispatch summary, and right-rail status monitoring.

## Core Blocks

The second P0 page is currently organized around these core blocks:

1. Overview header block
2. KPI band block
3. Main monitoring region block
4. Summary / alarm rail block
5. Bottom summary strip block

## Components Extracted In PR-Y

The following reusable QML components were extracted from `IndustrialOverviewP0Template.qml`:

1. `IndustrialOverviewHeaderSection`
   - Wraps the overview page header shell and status summary cluster
   - Reusable for future central-control overview pages

2. `IndustrialOverviewKpiBand`
   - Wraps the KPI card row for throughput / load / storage / dispatch
   - Reusable for overview pages that need a fixed KPI band

3. `IndustrialOverviewMainRegion`
   - Wraps the main monitoring posture zone
   - Includes the current conveying, dispatch, storage, and utility summary composition
   - Reusable as a page-level overview monitoring block

4. `IndustrialOverviewSummaryRail`
   - Wraps the right-side area status and alarm/event rail
   - Reusable as a side monitoring rail for overview and hybrid command pages

5. `IndustrialOverviewBottomSummary`
   - Wraps the bottom overview summary strip
   - Reusable for operator summary, dispatch notes, and overview conclusions

## Blocks Still Kept Inside The Template

The following items remain inside `IndustrialOverviewP0Template.qml` for now:

1. Hard-coded page data arrays for header status, KPI values, side rail items, alarms, and bottom summary items
2. Page-level coordinates and top-level composition order
3. Second-page specific copywriting and page title

These are still template-owned because the page is in early P0 buildup rather than in parameterized runtime configuration.

## Reuse Intent

The components extracted in this round are intended to be reused by:

1. Future overview-like command pages
2. Refined second-page assemblies in Designer
3. Later-stage second-page freeze iterations where structure should stay stable while internals tighten

## Designer Alignment In PR-Y

Designer now uses second-page-specific entries that map to the extracted overview blocks:

1. `Overview Header`
2. `KPI / Summary`
3. `Monitoring Blocks`
4. `Status / Alarm Rails`
5. `Summary Strip`

The second-page starter and assembly flows are also updated to use the new overview block names instead of only lower-level generic pieces.

## Next Focus

The next runtime closing round for the second P0 page should prioritize:

1. Tightening the main monitoring region geometry and density
2. Increasing overview-page-specific hierarchy and dispatch posture clarity
3. Strengthening the right rail as a command-summary system rather than a generic side panel
4. Moving more of the page from hard-coded composition into stable reusable overview constructs without collapsing the visual fidelity
