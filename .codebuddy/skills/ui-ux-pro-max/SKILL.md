---
name: ui-ux-pro-max
description: "Huayan / OpenHuayan industrial Qt/QML UI/UX design skill. Used for Huayan Designer and Runtime screens, component states, inspector panels, binding/action editors, alarm and status visualization, industrial dashboards, high-fidelity mockups, and Qt 6 QML implementation review. This skill is scoped to Huayan's industrial product direction and must not default to generic Web/Mobile stacks."
---

# ui-ux-pro-max

## Purpose

This Skill defines how an AI Agent should produce, review, or refine Huayan / OpenHuayan UI/UX work.

Huayan is an industrial Qt/QML application platform. UI/UX output must serve industrial engineering delivery, industrial configuration workflows, Designer / Runtime product surfaces, operator safety, state clarity, and maintainable Qt 6 / QML implementation.

This Skill is not a generic Web or Mobile design assistant.

## When to use

Use this Skill when a task involves any of the following:

- Designer Shell, Runtime Shell, Runtime Error Page, Inspector, Property Panel, Resource Panel, Component Library, Canvas, Binding Editor, Action Editor, Alarm / Event view, or Tag-related UI.
- Industrial dashboard, industrial monitoring screen, monitoring screen, process visualization, device status visualization, runtime control surface, or engineering configuration UI.
- High-fidelity UI design, visual style refinement, interaction flow, empty state, loading state, error state, disabled state, focus state, or selected state.
- Qt/QML UI implementation review where visual fidelity, layout, state handling, component boundary, theme token, or interaction consistency matters.
- Converting product requirements or screenshots into Huayan-specific design requirements.

Do not use this Skill for pure backend work, database work, protocol work, CI work, release work, or non-visual documentation tasks.

## Inputs

A valid task should provide as many of the following as possible:

- GitHub Issue or PR reference.
- Target product surface: Designer, Runtime, shared component, dialog, panel, editor, dashboard, or error page.
- Target version or milestone.
- User role: engineer, operator, integrator, maintainer, reviewer, or product owner.
- Industrial scenario: monitoring, configuration, engineering delivery, alarm handling, runtime operation, troubleshooting, or commissioning.
- Existing screenshots, QML files, design drafts, interaction notes, or acceptance criteria.
- Required states: normal, hover, pressed, selected, disabled, warning, alarm, offline, loading, empty, validation error, runtime error.

If the input lacks an Issue or target surface, produce only a clarification checklist or design review questions. Do not invent project facts.

## Outputs

Expected outputs may include:

- Huayan-specific UI/UX design proposal.
- Screen structure and information hierarchy.
- Industrial visual style guidance.
- QML component boundary suggestions.
- State matrix for components or screens.
- Interaction flow and error handling notes.
- Acceptance criteria for UI implementation.
- Review findings for a PR or screenshot.
- Design handoff text that can be pasted into a GitHub Issue or PR.

Outputs must be tied to the requested Issue / PR scope. Do not create broad product roadmaps unless the Issue explicitly asks for them.

## Design principles

### Industrial clarity first

- Prioritize readability, state clarity, operational confidence, and engineering maintainability over decorative effects.
- Alarm, warning, offline, disabled, selected, and active states must be immediately distinguishable.
- Important runtime states must not rely on color alone; use text, icons, shape, position, or hierarchy as additional cues.
- Avoid consumer-app visual gimmicks that weaken industrial seriousness.

### Huayan product consistency

- Align with Huayan Designer / Runtime concepts.
- Reuse existing component patterns before inventing new ones.
- Keep Inspector, Canvas, Toolbar, Status Bar, Property Panel, Binding Editor, and Action Editor interactions consistent.
- Prefer stable industrial layouts over fashionable layouts that reduce engineering usability.

### Qt/QML implementability

- Prefer designs that can be implemented with Qt 6 / QML in a maintainable way.
- Consider QML component boundaries, property bindings, model/view data flow, state machines, focus handling, keyboard navigation, and theme tokens.
- Avoid design output that requires introducing unrelated Web/Mobile frameworks.
- Avoid overly complex effects that may hurt runtime performance or rendering stability.

### Engineering delivery

- Every design proposal should support implementation, review, and acceptance.
- State variants and edge cases must be explicit.
- Empty states, validation errors, offline states, and permission-limited states should be included when relevant.
- Design output should help create or review actual Issues and PRs.

## Workflow

1. **Confirm scope**
   - Identify the GitHub Issue / PR, product surface, target user, and target version.
   - Confirm whether the task is design proposal, design review, QML implementation review, or acceptance criteria writing.

2. **Map scenario and user intent**
   - Identify the industrial workflow: configure, monitor, acknowledge, edit, bind, debug, preview, run, or recover.
   - Identify the operator or engineer's primary decision at each screen.

3. **Define structure**
   - Break the screen into regions: navigation, toolbar, canvas, inspector, editor body, side panel, status area, feedback area.
   - Define hierarchy, grouping, density, and information priority.

4. **Define states**
   - List required states and transitions.
   - Include empty, loading, validation, alarm, warning, offline, disabled, and error states when applicable.

5. **Define interaction**
   - Specify click, double-click, drag, keyboard, focus, selection, confirmation, cancel, undo, and error-recovery behavior where relevant.
   - Avoid hidden gesture-only interactions for critical industrial actions.

6. **Check QML feasibility**
   - Identify reusable QML components.
   - Check theme token needs, model/view boundaries, property names, state handling, and layout constraints.
   - Flag implementation risks early.

7. **Produce handoff**
   - Provide concise design notes, state matrix, acceptance criteria, and review checklist.
   - Keep process notes in GitHub Issue / PR, not in docs.

## Review checklist

Use this checklist when reviewing a design, screenshot, QML UI change, or prototype.

### Scope and product fit

- The output is clearly scoped to a GitHub Issue / PR.
- The target surface is clear: Designer, Runtime, shared component, dialog, panel, editor, or dashboard.
- The design supports Huayan's industrial engineering delivery direction.
- The proposal does not drift into generic Web/Mobile product assumptions.

### Visual hierarchy

- Primary information is visually dominant.
- Secondary controls do not compete with critical status or alarm information.
- Grouping, spacing, and alignment support fast scanning.
- Dense engineering information remains readable.

### State clarity

- Normal, selected, hover, pressed, disabled, alarm, warning, offline, loading, empty, and error states are defined when applicable.
- Alarm and warning states are distinguishable without relying only on color.
- Disabled and read-only states cannot be mistaken for interactive controls.
- Runtime error states guide recovery rather than only showing failure.

### Interaction quality

- Critical actions require clear affordance and appropriate confirmation.
- Destructive actions include confirmation and recovery guidance.
- Keyboard focus and navigation are considered for engineering workflows.
- Drag, double-click, selection, and editing behavior are explicit when relevant.

### QML implementation

- Component boundaries are clear.
- Reusable QML components are preferred over one-off visual code.
- Theme tokens are used instead of hard-coded visual constants where practical.
- State handling is explicit and testable.
- The design avoids unnecessary effects that may harm runtime performance.

### Acceptance and evidence

- The expected visual result can be reviewed from screenshots or a running UI.
- Acceptance criteria are measurable.
- Required screenshots, screen recordings, or PR evidence are identified when relevant.
- Deviations are recorded in Issue / PR comments, not in long-lived docs.

## Forbidden

Do not use this Skill to:

- Default to React, Next.js, Vue, Svelte, SwiftUI, React Native, Flutter, Tailwind, shadcn/ui, HTML/CSS, or generic Web/Mobile stacks.
- Introduce a new UI framework or design system without explicit Owner Gate.
- Replace Huayan product requirements with generic SaaS, e-commerce, landing page, or mobile-app assumptions.
- Modify product scope, version scope, or acceptance criteria without Issue / PR evidence.
- Store process records, temporary deviations, or design review logs in docs.
- Claim a design is implemented or verified without screenshot, running UI, PR diff, or explicit reviewer evidence.
- Use decorative effects that reduce industrial readability or runtime stability.
- Hide critical operations behind gesture-only or hover-only interactions.

## Stop conditions

Stop and ask for Owner / PO clarification through Issue / PR when:

- No target Issue / PR or product surface is available.
- The request asks for a major product direction change rather than a scoped UI task.
- The design requires a new technology stack, new visual identity, or new component framework.
- Safety-critical runtime behavior is unclear.
- Required source screenshots, product requirements, or acceptance criteria are missing.
- The task would overwrite canonical docs or Registry baselines with process notes.

## Validation

For documentation-only design output:

- Confirm the output references the target Issue / PR.
- Confirm the output is Huayan Qt/QML / industrial UI scoped.
- Confirm no generic Web/Mobile stack is introduced as the default.
- Confirm acceptance criteria or review checklist is included.

For QML implementation review:

- Confirm affected QML files or components are listed.
- Confirm visual states are covered.
- Confirm available screenshots, logs, or manual review notes are attached to the PR.
- Confirm validation limitations are stated when the environment cannot run the UI.

For handoff:

- Record final design decisions in the GitHub Issue / PR.
- Keep long-lived docs limited to baseline, architecture, specification, and reusable standards.

## 3O alignment

- `atomic-task-gate` decides whether the UI/UX task is scoped enough to execute.
- OpenSpec may be used when the UI change requires formal specification or acceptance criteria.
- OpenCode may implement QML changes only inside an approved Issue / PR scope.
- Oh-My-OpenAgent may assist with planning or review but must not expand scope or auto-approve design decisions.
- Owner Gate is required for new UI technology, major visual identity changes, or safety-critical runtime interaction changes.
