# Tag vertical slice plan

This file defines the first real architecture landing slice after the Huayan skeleton work.

## Goal

Use the smallest real business object, Tag, to connect these layers:

```text
schemas/tag
  -> src/domain/tag
  -> src/application/tag
  -> src/runtime/tag
  -> src/gateways/tag
  -> services/hy-runtime-service
```

This task does not connect real external protocols or UI. It only establishes reusable models, ports, and runtime boundaries.

## Layer responsibilities

| Layer | Responsibility |
|---|---|
| `schemas/tag` | Versioned tag exchange contract and examples. |
| `src/domain/tag` | Pure business tag types, values, quality, snapshots, and invariants. |
| `src/application/tag` | Tag query, write, and subscription use-case interfaces. |
| `src/runtime/tag` | Runtime tag registry and runtime snapshot boundary. |
| `src/gateways/tag` | Gateway-to-runtime tag update port. |
| `services/hy-runtime-service` | Runtime process assembly only. No domain logic. |

## Rules

- Do not put tag business logic in `services/`.
- Do not introduce Qt types.
- Do not connect real external protocols in this slice.
- Do not add external dependencies.
- Do not enable network downloads.
- Do not migrate legacy tag code in this slice.

## Acceptance

- The new code is usable as the first business migration template.
- Domain code is independent of Qt, Paho, libmodbus, and service entrypoints.
- Service entrypoints only call runtime/application boundaries.
- CMake target dependencies follow the technical architecture document.
