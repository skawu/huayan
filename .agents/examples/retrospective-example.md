# Example: Post-Mortem for a QML Loading Bug

## Scenario

Runtime crashes navigating to page 2. Root cause: missing `resources.qrc` entry.

## Input Materials

- Bug Issue and fix PR
- `debug-radar` output
- Timeline: QML added → qrc missed → crash → found by `qt-cmake-qml-debug`

## Invoked Skill

- `retrospective-bot`

## Execution Steps

1. Summarize: new QML file not in resources.qrc → runtime crash.
2. Root cause: developer forgot to update resources.qrc.
3. Fix: add missing entry to resources.qrc.
4. Prevention: update `code-review` checklist for qrc verification.

## Expected Output

| Item | Detail |
|------|--------|
| What happened | Crash on page 2 navigation |
| Root cause | Missing resources.qrc entry |
| Fix | Added entry to resources.qrc |
| Prevention | Added qrc check to code-review |

## Forbidden

- Do not blame the developer.
- Do not close without action items.
