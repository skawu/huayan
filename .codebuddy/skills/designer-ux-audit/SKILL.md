---
name: designer-ux-audit
description: This skill should be used when reviewing Huayan Designer interactions, project lifecycle, UI layout, modern industrial design quality, or whether a change is ready for Human hands-on experience. It forces a running-product walkthrough, explicit lifecycle checkpoints, interaction-state checks, and visual-design checks before any pass verdict.
---

# Designer UX Audit

## Overview

Audit Huayan Designer as a running engineering product, not as compiled QML. A pass verdict is allowed only after real user actions have been performed in the running Designer and screenshots/UIA evidence show that state, feedback, and next actions are correct.

This skill does not replace `huayan-designer` or `ui-ux-pro-max`; it is the review gate that combines product semantics, engineering lifecycle, and modern industrial UI discipline.

## When to use

Use this skill when the user asks to:

- review or re-review a Designer interface;
- judge whether a UI change is ready for Human;
- audit interaction design, layout, visual style, or usability;
- verify a lifecycle flow such as cold start, create, open, validate, preview, save/reopen, close, return;
- explain why a review failed.

## Non-negotiable rules

1. Do not call a review passed from build/CTest success alone. Build and tests are regression guards, not UX evidence.
2. Audit the running Designer. Use a real window and perform user actions by UIA or equivalent observable input; do not rely only on source code or static screenshots.
3. Separate user states. Never explain a no-project startup screen with an opened-project screenshot.
4. Use Huayan semantics: templates create independent user project identities; they are not sample-run or demo execution.
5. Every finding must include: observed action, expected result, actual result, severity, and evidence path.
6. Any P0 finding means the review fails. Do not downgrade a defect because a test passes.
7. Never pass a layout-related review from a single-state screenshot. Capture entry and project states at the same window size and compare shell-unit geometry; a disappearing or resizing global unit is P0.
7. Do not expand the change scope while auditing. Record findings first; fix only after the review is delivered.

## Audit workflow

### Step 1: establish facts

- Read repository status, HEAD, process list, and build artifact timestamp.
- Identify the exact user state under review: no project, active project, dirty project, validation failed, preview, etc.
- Confirm the executable matches current HEAD when possible.

### Step 2: run the lifecycle walkthrough

Execute the checks in `references/lifecycle-checklist.md` in order. For each checkpoint:

- perform the user action;
- capture a screenshot;
- record what the UI says happened;
- record whether the user can immediately understand the next action;
- check that no stale state from the previous stage remains.

### Step 3: run the visual/interaction audit

Execute the checks in `references/visual-interaction-checklist.md`. Score each dimension as PASS, WARN, or FAIL. A FAIL requires a concrete screenshot region or observed action.

### Step 4: classify findings

Use this severity model:

- P0: blocks a real user task, creates wrong project state, traps the user, or makes the user choose an incorrect action.
- P1: the task can finish but the user must guess, backtrack, or read irrelevant/contradictory information.
- P2: polish, density, alignment, typography, or micro-feedback imperfection.

### Step 5: deliver verdict

Report in this structure:

1. Verdict: PASS / FAIL / NOT VERIFIED.
2. Environment facts: HEAD, PID, build path, evidence paths.
3. Lifecycle table: checkpoint, action, expected, observed, verdict.
4. Visual/interaction table: dimension, verdict, evidence.
5. Findings ranked P0/P1/P2.
6. The smallest next fix slice.

Do not propose a full redesign unless the audit proves the model itself is wrong.

## Evidence

- Prefer background window capture over forcing foreground/full-screen capture.
- If UIA names are missing or wrong, record that as an accessibility/discoverability defect, not as a scripting inconvenience.
- Name evidence files by lifecycle stage, not by test-case number alone.
- Keep build/CTest results separate from UX evidence.

## Resources

- `references/lifecycle-checklist.md` — mandatory lifecycle stages and pass criteria.
- `references/visual-interaction-checklist.md` — modern industrial UI and interaction checks.
- `assets/audit-report-template.md` — report skeleton for consistent verdicts.
- `scripts/uia_probe.ps1` — reusable UIA enumeration/invocation scaffold for Windows/Qt windows.
