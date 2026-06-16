# Industry Suite Skill

Use this skill when creating, reviewing, moving, or implementing Huayan industry suite work, including Industry Suite, Scenario Pack, Device Pack, Integration Pack, Demo Package, examples, and related runtime tasks.

This skill controls execution behavior. It does not store industry suite content.

## Core rule

Do not add files by default.

Before creating any file, answer these checks:

1. Is this a long-lived specification, a runnable asset, implementation code, or a test fixture?
2. Can it be merged into an existing file instead of creating a new one?
3. Is it a process record, temporary review result, or discussion note?
4. Does it have a clear consumer in product, engineering, runtime, examples, or tests?
5. Will other industry suites copy it mechanically and create bloat?

Create a file only when the answer is clear and the file has a stable owner and consumer.

## Placement rules

| Content type | Path |
|---|---|
| Product specification | `docs/01-product/industry-suites/` |
| Architecture specification | `docs/03-architecture/` |
| Runnable sample project | `examples/industry-suites/` |
| Implementation code | `src/`, `designer/`, `runtime/`, or existing code module path |
| Test input or fixture | `tests/fixtures/` |
| Tooling | `tools/` |

`docs/` must not contain runnable sample projects, full project JSON assets, test fixtures, or generated output.

`examples/` must not contain long-form design discussion.

## Industry suite shape

An industry suite may contain these concepts:

- Industry Suite
- Scenario Pack
- Device Pack
- Integration Pack
- Demo Package
- Delivery checklist

Do not create every concept as a separate file unless it is needed for review, reuse, or implementation.

For a new industry, start with the smallest useful form:

```text
industry-suite.md
scenario-index.md
```

Split into Scenario Pack, Device Pack, Integration Pack, Demo Package, or examples only after implementation or delivery requires it.

## Existing suite rule

For the coal mining suite, prefer editing or merging existing files before adding new files.

When adding runnable examples, place assets under:

```text
examples/industry-suites/coal-mining/
```

Keep `docs/01-product/industry-suites/coal-mining/` as specifications and references only.

## Execution guardrails

- Do not create placeholder files such as `.keep`, empty files, noop files, or temporary marker files.
- Use branch + PR for non-trivial changes.
- Direct main edits are allowed only for single-file skill relocation or emergency typo fixes.
- After a tool error, stop and reassess. Do not repeat the same failed operation.
- If a PR is not mergeable, re-check once. If it is still blocked, summarize the reason and stop unless the fix is obvious and reduces complexity.
- Before merging, report net file count and whether the change reduces, preserves, or increases repository complexity.

## PR review checklist

Before finishing an industry suite change, verify:

- No runnable asset was added under `docs/`.
- No new document duplicates an existing document.
- No new template was added unless it replaces multiple repeated structures.
- New industry suites do not copy the coal mining directory tree mechanically.
- The final change removes, moves, or consolidates files when possible.

Prefer a smaller repository over a more explained repository.
