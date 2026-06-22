# Architecture vertical slice plan

This file tracks the first real architecture landing slices after the Huayan skeleton work.

## Goal

Use Tag, Project, RuntimeSession, Gateway, Storage, and Alarm as the first architecture landing set.

```text
schemas/tag -> src/domain/tag -> src/application/tag -> src/runtime/tag -> src/gateways/tag -> services/hy-runtime-service
schemas/project -> src/domain/project -> src/application/project -> src/runtime/project -> services/hy-project-service
schemas/runtime -> src/runtime/session -> services/hy-runtime-service
schemas/gateway -> src/gateways -> services/hy-gateway-service
schemas/storage -> src/storage -> services/hy-storage-service
schemas/alarm -> src/domain/alarm
```

Current landing status:

- Tag: schema, domain model, application ports, runtime registry, gateway update boundary, runtime service assembly.
- Project: schema, domain model, application ports, runtime project context, project service assembly.
- Runtime: session state boundary and runtime service assembly.
- Gateway: schema, gateway definition, gateway context boundary.
- Storage: schema, storage item model, storage reader/writer ports, in-memory storage, storage service assembly.
- Alarm: schema and minimal domain event model.

## Rules

- Do not put business logic in services.
- Do not introduce Qt types.
- Do not connect real external protocols in this slice.
- Do not add external dependencies.
- Do not enable network downloads.
- Do not migrate legacy code in this slice.
