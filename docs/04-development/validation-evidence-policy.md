# Validation Evidence Policy

## Purpose

This policy defines how validation screenshots and supporting materials should be kept under [docs/validation](/f:/workspace/scada/huayan/docs/validation) without letting the directory grow into an uncurated dump.

## Active Versus Archive

### Active

Keep validation evidence in the active tree when it is still directly useful for current product work.

Examples:

- the latest validation set for the current active P0 page
- the latest shell smoke-test evidence
- evidence that is still referenced by current freeze or gap-check documents

### Archive

Move validation evidence to archive when it is no longer part of the active comparison loop.

Examples:

- screenshots from superseded early prototype rounds
- validation sets for already-frozen work that are no longer used in current reviews
- duplicate screenshot groups that were later replaced by stronger evidence

## What Stays In Active

- the newest validation set for the currently active page family
- the latest shell validation set
- validation material directly referenced by current product docs

## What Should Move To Archive

- old rounds that no longer inform active design or freeze decisions
- repeated screenshots that show the same state with lower quality
- historical validation sets kept only for traceability

## Suggested Structure

- `docs/validation/active/`
  - current working evidence
- `docs/validation/archive/`
  - superseded or historical evidence

Until this migration happens, the existing `docs/validation/pr-*` layout remains valid, but each new round should be reviewed against the active/archive rule.

## Per-Round Rule

Each new round should answer:

- Which screenshots are still active working evidence?
- Which older screenshot groups can be archived?

If no archival move is made in that round, the PR note should explicitly say:

- `Governance action: archive review completed, no move this round`

## Current Governance Direction

- Keep the current round evidence active.
- Keep the latest freeze or freeze-near evidence for the current active page family active.
- Plan the first real archive move once the second P0 page reaches freeze-near status.
