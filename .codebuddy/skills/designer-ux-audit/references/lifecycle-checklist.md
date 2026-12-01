# Lifecycle audit checklist

Use this checklist only in a running Designer. Mark each checkpoint PASS, WARN, FAIL, or NOT VERIFIED. A FAIL at any P0 checkpoint rejects the review.

## 0. Cold start / no project

- Window starts without an opened project unless explicitly launched with `--open`.
- Project label says “未打开工程”; no fake current-project pill.
- Editor tabs, inspector toggle, save/validate/preview/publish commands are not presented as if a project exists.
- Homepage answers only:
  1. continue/open a project;
  2. create from template;
  3. create blank project.
- Recent projects are compact and readable: project name, file name, short path, last access, unavailable state.
- No tutorial-style prose, no repeated explanation for engineers.

Evidence: cold-start screenshot.

## 1. Open project / recent project

- “打开项目” is the primary action.
- Clicking a recent project restores the project identity, not just a page.
- Missing recent project is shown as unavailable, not clickable into a broken state.
- File picker is explicit; no silent hidden import.

Evidence: before click, after click, opened project page.

## 2. Create blank project

- User can enter a project name in the same entry surface.
- Clicking “新建空白项目” creates a real independent project through the authoritative command.
- UI immediately shows the new project identity and lifecycle stage.
- No intermediate wizard page is required for this simple action.

Evidence: input state, post-create state.

## 3. Create from template

- The template list contains real program-provided templates, not fake demo data.
- Template naming says “工程模板”; do not use sample-run/demo semantics.
- Selecting a template updates the name, description, source, and create key together.
- Searching templates keeps list selection, detail panel, source, and create action synchronized.
- No template match clears detail and disables create.
- Clicking create produces an independent user project and does not overwrite the template original.

Evidence: default list, selected template, searched state, created project.

## 4. Active project / project overview

- Overview first answers: which project, which lifecycle stage, what is the single primary action.
- Lifecycle stage comes from real facts: project identity, dirty state, validation state, error count.
- Metric cards are summaries, not navigation clutter.
- The same status is not repeated in four places with different wording.
- Project page does not expose an internal file tree of screens and points as the primary structure.

Evidence: project overview screenshot after creation and after open.

## 5. Return / close lifecycle

- “项目入口” from an active project does not leave a fake “no project” state while the session remains alive.
- When a project exists, the entry surface offers both:
  - return to current project;
  - close current project.
- Return preserves the project session and returns to the correct overview.
- Close ends the editing session, clears project identity/path/validation/canvas/selection/tabs/model projections, and returns to a genuinely clean entry.
- Dirty project close uses save/discard/cancel confirmation.

Evidence: created → entry → returned → entry → closed screenshots.

## 6. Editing / canvas

- Canvas shows object identity and component semantics clearly enough for an engineer.
- Selection, port, connection, binding, and inspector are synchronized.
- Inserting a component produces a visible object with a clear next action.
- Validation state and dirty state update after edits.
- The user can recover from wrong selection or wrong connection without restarting.

Evidence: canvas before/after insert, selected object, inspector, validation state.

## 7. Validate

- Validation is a real command, not a page jump shell.
- Results show counts and locations.
- Blocking errors are clickable/locatable from the problem list.
- After validation, lifecycle stage changes according to real result.
- Dirty edits invalidate a stale validation result.

Evidence: validation run, problem panel, updated lifecycle stage.

## 8. Preview / simulation

- Preview is available only after validation conditions are satisfied.
- Preview is clearly labeled as isolated simulation, not live runtime.
- Entering preview preserves the editing project; exiting returns to the correct editor state.

Evidence: preview entry, preview banner/state, return.

## 9. Save / reopen

- Save writes a real user-owned project file.
- Save-as does not overwrite bundled templates.
- Reopen restores pages, objects, bindings, connections, and lifecycle facts.
- Missing files produce an actionable error.

Evidence: saved file path, reopen screenshot, restored facts.

## 10. Publish boundary

- Publish/preparation actions only appear after validation and preview conditions.
- The UI does not claim deployment success when only local preparation happened.
- Runtime facts and design facts remain separated.

Evidence: publish enabled/disabled state and boundary text.

## Hard failure examples

- Created project then entry page shows “未打开工程” while project session remains alive.
- Search template A but create button creates template B.
- Validation shown as passed while blocking errors remain.
- Preview offered before validation.
- Close current project leaves stale tabs or stale current project label.
- “Template” screen used to run demo content instead of creating an independent project.
