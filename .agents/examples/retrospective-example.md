# Example: Post-Mortem for a QML Loading Bug

## Scenario

A bug was filed: runtime crashes when navigating to page 2. Root cause was a missing `resources.qrc` entry for a new QML file added in the previous sprint.

## Input Materials

- Bug Issue and fix PR
- `debug-radar` output from the debug session
- Timeline: QML added → qrc missed → runtime crash → `qt-cmake-qml-debug` found the issue

## Invoked Skill / Command

- `retrospective-bot` skill

## Execution Steps

1. Summarize: new QML file not registered in resources.qrc → runtime crash on access.
2. Root cause: developer forgot to update resources.qrc.
3. Fix: add the missing `<file>` entry to resources.qrc.
4. Prevention: update `code-review` checklist to include resources.qrc verification.
5. Check if `AGENTS.md` or any Skill needs updating.

## Expected Output

| Item | Detail |
|------|--------|
| What happened | Runtime crash on page 2 navigation |
| Root cause | Missing resources.qrc entry for new QML file |
| Fix | Added entry to resources.qrc |
| Validation | Runtime loads page 2 without crash |
| Prevention | Added resources.qrc check to code-review skill |
| AGENTS.md update | No — already covered in Qt/QML/CMake Rules |

## Forbidden

- Do not blame the developer.
- Do not close without action items.

## Huayan Checkpoints

- [ ] `qt-cmake-qml-debug` Skill updated with checklist
- [ ] `code-review` Skill checklist updated
- [ ] AGENTS.md rule coverage verified
