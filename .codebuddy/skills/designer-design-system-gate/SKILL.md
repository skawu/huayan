---
name: designer-design-system-gate
description: This skill should be used before implementing or reviewing any Huayan Designer UI change. It enforces whole-product design-system consistency across shell regions, shared tokens, reusable primitives, state ownership, action hierarchy, and evidence, preventing isolated page-level patches that drift from the Designer system.
---

# Designer Design System Gate

## Purpose

Gate every Huayan Designer UI change against the **whole Designer system**, not against the screenshot being edited. Prevent page-local fixes from creating a new visual language, duplicating state, or bypassing the unified workbench model.

Use this skill with `huayan-designer`, `ui-ux-pro-max`, `designer-ux-audit`, and `mvvm`.

## When to use

Use this skill before:

- adding or changing a Designer page, panel, card, toolbar, badge, status, or empty state;
- refactoring a page to “look better”;
- responding to Human feedback that a change feels “not part of the same software”;
- claiming a Designer UI change is ready for review.

## Non-negotiable gate

Do not implement a UI change until all five are answered:

1. **System region**: which shell region owns this element?
   - header: global commands and project identity only;
   - activity bar: seven workspace domains;
   - context tree: workspace resources and project context;
   - editor tab: open editor identity;
   - main area: current workspace task;
   - inspector: selected object;
   - problems: located diagnostics;
   - status bar: transient action feedback and environment facts.
2. **Engineering semantics**: what Huayan object or lifecycle fact does it express?
3. **Single state source**: does it consume `DesignerWorkbench.js`, a controller projection, or a reusable ViewModel? Never hand-build a second status sentence in a page.
4. **Design system primitive**: does it use `HyTokens` and existing DesignSystem primitives? If adding a one-off control, state why no primitive fits.
5. **Evidence**: which running- Designer screenshot and interaction prove the change?

## Desktop IDE language gate

Huayan Designer is a desktop engineering IDE, not a Web dashboard or admin console. A UI change fails this gate when it introduces Web-dashboard patterns: large isolated cards filling the main stage, oversized empty canvas around a single task, right-aligned web CTA button clusters, pill badges as primary structure, shallow side menus without resource-tree behavior, or decorative whitespace that does not represent an editor surface.

Required desktop IDE language:

- main stage is an editor surface: tree-table, canvas, form editor, property grid, diff/list, or diagnostics view;
- global toolbar is grouped and desktop-like: icons, labels, tooltips, shortcut hints, separators, explicit disabled reasons;
- left dock is a real resource navigator: hierarchy, disclosure, icons, search/filter, counts, context menu, selection sync;
- right dock is a grouped property inspector, not stacked marketing cards;
- bottom dock is output/problems with locate actions;
- layout is dense, stable, keyboard-oriented, and uses small radii and 1px structural borders;
- visual polish cannot compensate for a wrong interaction grammar.

Evidence must explicitly answer: “Does this look and behave like a desktop engineering IDE, or like a Web admin dashboard?” A Web dashboard reading is a P0 design-language failure.

## State-pair invariant gate

Never review one state in isolation when a change can affect shell layout. Capture and compare at least two states for every UI change:

1. entry / no project;
2. project workspace;
3. add dirty/validation/preview/error states when the change touches status or commands.

For each pair, compare the geometry of `appHeaderUnit`, `workspaceNavUnit`, `contextPanelUnit`, `editorTabBar`, `diagnosticsPanelUnit`, `globalInspector`, and `statusBarUnit`. Global units must keep identical visible, x, y, width and height. Project-scoped units may change content and enabled state but must not shift the stable frame. A missing side panel in one state is a P0 shell-truth failure.

Record the result as a state-pair table: unit, entry geometry, project geometry, expected change, verdict.

## Shell consistency rules

- Keep the three-layer navigation: activity bar → context tree → editor tabs.
- The activity bar and context panel are global stable units: both states keep the same 76px + 248px left boundary; only their content and interactive state change.
- A project identity appears once in the header; lifecycle stage appears once in the owning workspace; transient action feedback appears once in the status bar.
- Do not repeat the same status in the header, context tree, page title, metric card, and status bar.
- Each stage has one primary action. Secondary and destructive actions are visually subordinate.
- Workspaces are task domains, not a page directory; switching workspace changes context, not project identity.
- Empty, disabled, read-only, error, warning, offline, simulated, and loading states use shared patterns.

## Token and primitive rules

- Use `HyTokens` for color, spacing, radius, border, font size, and focus.
- Do not invent token names. If a legacy alias is missing, add it as an alias to the nearest canonical token instead of sprinkling raw values.
- Use existing `HyButton`, `HyTag`, `HyBadge`, `HyPanel`, and related primitives before writing local `Rectangle + MouseArea` buttons.
- A height, radius, or font size must come from a token or a documented layout rhythm (4/8 grid).
- Decorative color is not a state. Semantic colors only express state.

## ViewModel rules

- The Shell is the composition root and owns the single `workbench` object.
- Pages receive ViewModel output; they do not fetch, map, or decide lifecycle conditions independently.
- A page may shape purely local UI state, but anything used by two regions moves into the workbench ViewModel.
- Domain facts come from controllers/repositories. QML never invents a summary from a name when real metadata is available.
- Use real facts for recent projects: description, industry, scenario, status, last access, availability. Never fabricate a thumbnail.

## Lifecycle and engineering-fact gate

Designer UI may only expose facts and commands backed by the formal engineering lifecycle:

- distinguish engineering source, ProjectDocument working copy, fixed engineering revision, Release Baseline, RuntimeSnapshot, RuntimePackage and Runtime Instance;
- templates create new project identities from parameterized skeletons; never carry original `projectId`, credentials, machine paths, runtime data or publication evidence;
- preview/simulation must not write production data or become a release artifact;
- release input is a validated engineering baseline, not a mutable working copy;
- blocked release reasons must be explicit: invalid schema, missing/incompatible assets, unresolved simulated/invalid runtime components, missing Action permissions/interlocks, Binding type conflicts, environment mismatch, or secrets in engineering/package data.

If a UI change blurs these boundaries, reject it before visual polish.

## Whole-product review procedure

1. Read canonical docs and G2/G3 baseline before judging style.
2. Run the static audit script to find missing token aliases, raw colors, hard-coded font sizes, and local button implementations.
3. Inspect the running Designer at 1920×1080: cold start, project page, canvas, validation/preview, and one error state.
4. Build a finding table with: region, element, expected system role, actual behavior, severity, evidence.
5. Fix the highest-severity **systemic** cause first; do not patch multiple symptoms independently.
6. Re-run static audit, affected build/tests, and real-window screenshots.
7. Record any Human decision that overrides canonical design as a durable project decision.

## Severity

- **P0**: breaks a shell truth, invents a second fact source, removes a recovery path, or makes the product visually unrecognizable as one system.
- **P1**: a shared primitive/token is bypassed; state is duplicated; layout jumps; core task is harder to scan.
- **P2**: local density, copy, alignment, or finish imperfection.

## Resources

- `references/designer-system-contract.md` — region, state, token, and primitive contract.
- `scripts/audit_design_system.py` — static scan for token drift and local-control patterns.
- `assets/system-review-template.md` — whole-product review template.
