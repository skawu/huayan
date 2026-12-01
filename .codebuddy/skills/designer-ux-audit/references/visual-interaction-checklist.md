# Visual and interaction audit checklist

Audience: Huayan Designer users are engineers building configurable industrial applications. They need efficient, truthful, state-rich tools. Do not treat them as first-time users and do not bury actions under explanations.

Mark each dimension PASS, WARN, or FAIL. A FAIL requires a concrete visible region or observed action.

## 1. Product semantics

- Terms use Huayan canonical concepts: project, component instance, object, member, binding, connection, page, workspace, template, validation, preview, runtime package.
- Template means creating an independent user project identity; it does not mean sample execution.
- Design-time, isolated simulation, and runtime facts are not conflated.
- Offline/demo/mock states are explicit.

## 2. Information architecture

- Each screen answers one primary question.
- First screen after cold start answers “what project do I continue or create”, not “what features exist”.
- Project overview answers “which project, which stage, what next”, not “what files/nodes exist”.
- Workspaces follow engineering tasks, not the document tree.
- One fact has one authoritative display location; avoid repeated status cards and action bars.

## 3. Action hierarchy

- Exactly one primary action per stage.
- Secondary actions are visually subordinate and not competing with the primary action.
- Destructive or lifecycle-changing actions are separated from routine actions.
- Disabled actions explain the reason briefly through tooltip or nearby text.
- A button that looks primary must perform a real command, not merely navigate to a shell page.

## 4. State visibility

- Current user state is obvious: no project / opening / dirty / saved / validation stale / blocked / preview / published.
- The UI never shows contradictory states in different regions.
- After an action, the state changes immediately and visibly.
- Empty, disabled, selected, hover, pressed, error, warning, offline states are distinguishable.
- Missing/unavailable recent projects are visibly marked.

## 5. Feedback and recovery

- Every creation, save, validation, preview, and close action produces visible feedback.
- Errors state what happened and what the user can do next.
- Dirty close uses save/discard/cancel.
- Failed search or empty list has a clear recovery action.
- No user action leads to an unexplained blank panel or dead end.

## 6. Shell geometry invariants (state-pair required)

- Capture entry/no-project and project states at the same window size.
- Compare `appHeaderUnit`, `workspaceNavUnit`, `contextPanelUnit`, `editorTabBar`, `diagnosticsPanelUnit`, `globalInspector`, and `statusBarUnit`.
- Global units must keep identical visible/x/y/width/height across states; project-scoped units may change content and enabled state, not the global frame.
- The activity bar and context panel must exist in both entry and project states; only their content and interactive state change.
- A left rail that appears or disappears after opening a project is P0.

## 7. Layout and density

- Modern industrial style: restrained color, stable grid, compact but readable density.
- Content uses widescreen space without stretching cards into dead empty areas.
- Alignment is consistent; no orphan controls or truncated labels.
- Primary content is top/left aligned when content-driven; do not center a workspace like a landing page.
- Spacing follows a small token set; avoid mixed margins and arbitrary heights.
- Long explanation text is removed unless it prevents an engineering error.

## 7. Typography and color

- Clear hierarchy: title, body, caption, status; no all-small or all-bold screens.
- Semantic colors only for state: error, warning, success, offline, selection.
- Brand color is used for primary action and active state, not decorative noise.
- Text color on tinted backgrounds has adequate contrast.
- Icons reinforce labels; do not replace labels for critical actions.

## 8. Components and consistency

- Reuse design-system components and tokens.
- Cards, buttons, fields, status pills, and panels have consistent radius, border, and padding.
- Similar controls have similar behavior and placement across pages.
- Hard-coded colors/fonts are acceptable only when no token exists; record as P2 debt.

## 9. Discoverability and accessibility

- Critical controls expose Button role, `text`, `Accessible.name`, `Accessible.description`, stable `objectName`, and keyboard focus.
- UIA can find and invoke primary controls by name; if not, record as a real defect.
- Tooltips are brief; do not rely on hover for essential information.
- Focus order follows visual order.
- Never require drag as the only way to complete an action.

## 10. Trust and engineering truth

- Counts come from real project facts.
- Validation results identify real problem locations.
- Preview says it is isolated simulation.
- Publish preparation does not claim deployment.
- Template originals are not overwritten.
- Recent paths and file names are compact but traceable.

## Pass rule

PASS requires no P0 defect and no more than two P1 defects with explicit acceptance. If Human has not yet operated the build, verdict must remain “Candidate”, not “accepted”.
