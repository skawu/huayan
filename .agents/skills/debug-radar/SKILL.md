---
name: debug-radar
description: Structured bug analysis following symptom, phase, evidence, hypothesis, file, fix, verification, and regression test.
---

# debug-radar

## When to use

- A bug report is filed without clear root cause.
- A flaky test or intermittent failure appears.
- A regression was introduced by a recent change.

## Inputs

- Bug description or Issue URL
- Logs, screenshots, or error messages
- Reproduction steps

## Execution flow

1. Record the symptom and reproduction rate.
2. Identify the phase (build / startup / QML render / runtime logic / protocol / shutdown).
3. Gather evidence: logs, stack traces, QML error output, test output.
4. Formulate hypotheses (at least one, at most three).
5. Locate the relevant source files, resources.qrc entries, and CMakeLists.txt.
6. Propose a fix with minimal change.
7. Define verification: manual test, unit test, or smoke test.
8. Define regression test to prevent recurrence.

## Output format

```markdown
## Bug Radar
- Symptom: ...
- Phase: ...
- Evidence: ...
- Hypotheses: ...
- Source files: ...
- Fix: ...
- Verification: ...
- Regression: ...
```

## Forbidden

- Do not delete logs, assertions, or error handling to mask the issue.
- Do not fix without identifying root cause.
- Do not expand scope beyond the bug being analyzed.

## Huayan-specific rules

- Always check if the bug is caused by missing `resources.qrc` entry (new QML component).
- Always check if the bug is related to QML import path mismatch.
- If the bug involves a protocol, trace through the ProtocolAdapter chain.
