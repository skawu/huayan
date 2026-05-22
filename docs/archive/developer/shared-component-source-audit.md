# Shared Component Source Audit

This audit records the Batch A component-source boundary after the model-driven RuntimeDataBridge work.

## Conclusion

`shared/` is the formal component and resource source for reusable Runtime/Designer building blocks.

Runtime may keep thin wrappers under `runtime/qml/components/**` when those wrappers bind a shared component into Runtime-specific modules, templates, or metadata paths. Designer may keep editor shell components under `designer/qml/**`. Neither Runtime nor Designer should grow a second formal component library that duplicates reusable shared components.

## Current Main Path

Shared reusable components:

```text
shared/qml/components/base
shared/qml/components/display
shared/qml/components/status
shared/qml/components/alarm
shared/qml/components/input
shared/qml/components/process
shared/qml/components/equipment
shared/qml/components/video
shared/qml/theme
shared/resources
```

Runtime wrappers and Runtime-only composition:

```text
runtime/qml/components/common
runtime/qml/components/process
runtime/qml/components/overview
runtime/qml/components/video
runtime/qml/templates
runtime/qml/app
```

Designer-only editor surfaces:

```text
designer/qml/app
designer/qml/components
```

## Duplicate Component Check

The current tree still contains Runtime wrapper names that mirror shared component names, such as:

```text
runtime/qml/components/common/HyMetricCard.qml
runtime/qml/components/common/HyStatusCard.qml
runtime/qml/components/common/HyAlarmTable.qml
runtime/qml/components/process/IndustrialConveyorSegment.qml
runtime/qml/components/video/IndustrialVideoTile.qml
```

These files are acceptable only as Runtime-facing wrappers around shared components or Runtime-specific composition. They are not a second formal source of component behavior. Any reusable visual behavior should move to `shared/qml/components/**`.

The old #70-style Designer industrial demo components are not part of the active Runtime main path. Future Industrial Runtime UI work should integrate through Runtime and shared component paths, not through an isolated Designer demo library.

## Governance Rule

New reusable component behavior belongs in `shared/qml/components/**`.

Runtime-specific layout, page orchestration, template composition, and DataFlow wiring belong in `runtime/qml/**`.

Designer-specific editing controls, inspectors, sidebars, and canvas tooling belong in `designer/qml/**`.

If a component must exist in both Runtime and Designer, the reusable behavior must live in shared and both apps should reference or wrap that shared implementation.
