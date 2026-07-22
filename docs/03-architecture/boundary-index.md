# Huayan architecture boundary index

Huayan is a model-driven industrial application platform. SCADA/HMI is one delivery and runtime presentation form, not the upper-level project definition.

This index records the first architecture governance boundary set landed after the technical skeleton.

## Main path

```text
schemas/*
  -> src/domain
  -> src/application
  -> src/runtime | src/gateways | src/storage
  -> services/hy-*
```

## Boundary map

| Boundary | Contract | Domain | Application | Runtime or implementation | Service |
|---|---|---|---|---|---|
| Tag | `schemas/tag` | `src/domain/.../tag` | `src/application/.../tag` | `src/runtime/.../tag`, `src/gateways/.../tag` | `services/hy-runtime-service` |
| Project | `schemas/project` | `src/domain/.../project` | `src/application/.../project` | `src/runtime/.../project` | `services/hy-project-service` |
| RuntimeSession | `schemas/runtime` | project/tag models | application ports | `src/runtime/.../session` | `services/hy-runtime-service` |
| Gateway | `schemas/gateway` | gateway definition model | future gateway use cases | `src/gateways` | `services/hy-gateway-service` |
| Storage | `schemas/storage` | storage item model | storage ports | `src/storage` | `services/hy-storage-service` |
| Alarm | `schemas/alarm` | `src/domain/.../alarm` | future alarm use cases | future runtime/application boundary | future service or API adapter |

## Rules

- `services/hy-*` is process assembly only.
- Reusable business logic belongs in `src`.
- Cross-service contracts belong in `schemas`.
- UI or Qt types must not leak into `src/domain` or `src/application`.
- External protocol or storage implementations must stay behind gateway, protocol, storage, or infrastructure boundaries.
- New vertical slices must start from a contract and then move inward through the appropriate layers.
