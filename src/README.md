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

Qt code must stay in application/UI layers or explicit Qt adapters, not in domain/application core.
