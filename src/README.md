# Source tree

The `src` tree contains reusable Huayan platform code.

- `foundation`: lowest-level shared foundation.
- `domain`: business models and invariants.
- `application`: use-case ports and orchestration boundaries.
- `runtime`: runtime execution boundaries.
- `gateways`: gateway framework and mapping boundaries.
- `storage`: storage ports and reusable storage implementations.
- `protocols`: protocol abstractions.
- `infrastructure`: implementation adapters.

Qt code belongs in `apps/*` or named Qt adapters. Do not put Qt types in `src/application` or `src/domain`.
