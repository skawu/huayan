# QML Root Ownership Decision

## Decision

The top-level [qml](/f:/workspace/scada/huayan/qml) directory is not the formal product root for the current Designer/Runtime application path.

Formal product QML roots are:

- [src/DesignerShell.qml](/f:/workspace/scada/huayan/src/DesignerShell.qml)
- [runtime/RuntimeShell.qml](/f:/workspace/scada/huayan/runtime/RuntimeShell.qml)

## Current Role Of Top-Level `qml/`

The top-level `qml/` tree currently acts as a legacy or parallel demo/module tree.

It still contains:

- old standalone QML entry files
- plugin-style component trees
- helper modules and demos

These files are useful for reference, experiments, or legacy carryover, but they are not the current product launch path.

## Relationship To `src/` And `runtime/`

- `src/`
  - current Designer QML root and Designer-only QML support files
- `runtime/`
  - current Runtime QML root, page templates, runtime components, and runtime assets
- `qml/`
  - non-primary QML tree that should not be treated as the active product root

## Governance Conclusion

- `qml/` should be treated as `legacy/demo-owned` until a later archival or retirement round.
- New product work should not introduce new primary entrypoints under `qml/`.
- New shell, template, and active product components should continue to land under `src/` or `runtime/`.

## Next-Step Recommendation

- Keep `qml/` in place for now.
- Mark it in architecture docs as non-primary.
- Revisit archive or retirement once the current P0 page family work stabilizes and active shared ownership is clearer.
