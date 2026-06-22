# Tag vertical slice plan

This file defines the first real architecture landing slice after the Huayan skeleton work.

## Goal

Use Tag as the first business object and Project as the second boundary object to prove the architecture path.

```text
schemas/tag -> src/domain/tag -> src/application/tag -> src/runtime/tag -> src/gateways/tag -> services/hy-runtime-service
schemas/project -> src/domain/project -> src/application/project -> src/runtime/project -> services/hy-project-service
```

This task does not connect real external protocols or UI. It only establishes reusable models, ports, and runtime boundaries.

## Rules

- Do not put business logic in services.
- Do not introduce Qt types.
- Do not connect real external protocols in this slice.
- Do not add external dependencies.
- Do not enable network downloads.
- Do not migrate legacy code in this slice.
