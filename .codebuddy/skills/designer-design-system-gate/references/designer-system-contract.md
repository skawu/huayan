# Designer System Contract

## Canonical authority

1. Human decisions explicitly recorded for this product.
2. `docs/zh-CN/02-产品定义/`
3. `docs/zh-CN/06-体验设计/Designer信息架构与页面基线.md`
4. `docs/zh-CN/06-体验设计/Designer交互设计入口.md`
5. `docs/zh-CN/06-体验设计/体验设计原则.md`
6. `docs/zh-CN/06-体验设计/设计系统.md`
7. G2/G3 approved prototype and R1–R30.

Current QML is implementation evidence, never the design authority.

## Shell region contract

| Region | Owns | Does not own |
|---|---|---|
| header | global commands, project identity, isolated simulation boundary | long status explanations |
| activity bar | seven workspace domains | file tree or project facts |
| context tree | current workspace resources, selection, project context | duplicate page tabs |
| editor tabs | open editor identity and navigation | global lifecycle state |
| main area | one current workspace task | product introduction |
| inspector | selected object properties, bindings, state | global problem list |
| problems | located diagnostics | success narratives |
| status bar | transient action feedback, environment facts | duplicate lifecycle stage |

## Shell unit contract

`DesignerWorkbench.js` exposes `workbench.shell` as the authoritative visibility contract:

- `appHeader`: global; header and project identity are always present; entry commands and project commands are mutually exclusive.
- `workspaceNav` / `contextPanel`: global stable frame; both entry and project stages keep the same 76px + 248px left boundary. Only content and interactive state change.
- `editorTabs`: project-scoped; visible only in a workspace focus, never on the entry stage.
- `mainStage`: always present; switches between `entry` and `workspace` modes.
- `diagnostics`: project-scoped engineering facts; can expand only in workspace focus.
- `inspectorToggle` / `inspector`: selection-scoped; visible only where an object can actually be selected.
- `statusBar`: global; workspace and viewport segments are context-dependent.

Every Shell region must bind `visible`, `expanded`, and layout height to this contract. Local `visible: !welcomeFocus` or page-id lists are drift.

## State contract

The only cross-region state object is `DesignerWorkbench.js` via `HyDesignerShell.qml`:

- identity: project identity;
- objects: counts and validation facts;
- state: dirty/validation state;
- lifecycle: stage, summary, primary action;
- commands: allowed actions;
- view: visibility rules and status text;
- preview / publish: eligibility and reason.

A page may not reconstruct these strings locally. If a region needs a label, expose it from the workbench ViewModel.

## Layout contract

- 1920×1080 baseline.
- 4/8 grid for spacing and region heights.
- Top-aligned workspace content; no centered landing-page composition in editor workspaces.
- Fixed shell regions; content scrolls inside its region.
- One primary action per stage; no equal-weight command rows.
- Dense engineering information must remain readable; do not solve density by hiding facts.

## Primitive contract

Prefer existing DesignSystem primitives. If a local control is unavoidable, it must:

- use `HyTokens` values;
- expose `objectName`, `text`, `Accessible.name`, `Accessible.description`;
- define default/hover/pressed/focused/disabled states;
- avoid hover-only behavior;
- be reviewed as a candidate shared primitive.

## Evidence contract

A pass verdict requires:

- static design-system audit result;
- affected build and direct tests;
- real Designer screenshots at 1920×1080 for cold start, project page, canvas, and one error/empty state;
- user-action walkthrough for the changed interaction;
- explicit remaining gaps.

Build and CTest alone never prove design correctness.
