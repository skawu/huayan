# Structure Convergence Definition of Done

- **Owner (policy)**: `OWNER.ARCHITECTURE`
- **Enforcement**: `OWNER.DELIVERY` per carrier (reviewer + merge ruling)
- **Source**: `git-review-rules.md` §55–62 (root-directory-manifest hard gate); `#2745` reconciliation ledger; `#2910` V0.0 Freeze classifier.
- **Status**: active, pre-Freeze enforcement.

## Purpose

Prevent structural debt from accumulating as Huayan develops. Every Atomic Task / carrier PR that
adds, moves, or removes files or directories in the repository must satisfy this DoD before merge.

This is a **prevention** gate. Historical debt reconciliation lives in `#2745`, which is a
**NON-EXECUTABLE** historical ledger (`#2745` §5): it does not authorize any branch/PR/Claim/source
mutation. `#2745` is drained only by routing each finding to its current owning Issue/Authority — it
closes when ownerless-finding count = 0.

## Hard gates (non-negotiable, from git-review-rules §55–62)

- No new repository **top-level directory** outside
  `tools/project-gates/root-directory-manifest.json`.
  Adding one requires an explicit current **Owner Gate** (exact directory name + purpose) AND a
  synchronous manifest update. Agent / Reviewer / PO Proxy may not self-approve.
- Every changed file's **first path segment** must be manifest-allowed. PR review must check this;
  a manifest-outside new root, or legacy-exception active content, is a hard fail.

## Carrier DoD checklist (every PR that adds / moves / removes files)

1. **Build wiring** — any new source module / service / library is registered in its build system
   (CMake) before merge. No orphan source that compiles only in isolation.
   *(Directly prevents the `hy-service-runtime-engine` gap seen in PR #2966: 4108 added lines, 0
   CMake references.)*
2. **No un-manifested top-level dir** (see hard gates).
3. **Legacy / orphan convergence** — any legacy/orphan tool or script the carrier adds or touches is
   removed, migrated to a maintained location, or explicitly scheduled in a current Issue — not left
   dangling (cf. #2846 `tools/ci/classify_changes.py`).
4. **Scratch hygiene** — `tmp/` and other scratch live only in allowed locations; never committed;
   respects local `.git/info/exclude`.
5. **Manifest consistency** — if an automated root-manifest checker exists it passes; otherwise a
   manual manifest review is recorded in the PR evidence.

## Pre-Freeze (V0.0) requirement

- The `#2745` reconciliation ledger must reach **ownerless-finding count = 0** (every H1–H8 finding
  proven terminal/historical, linked to a current owning Issue with evidence, or retained as
  trigger-gated debt) before the V0.0 Freeze gate (`#2910`) is declared passable.
- No carrier may merge into `develop` if it would add un-manifested structure or orphan source.

## Current owning Issues for structural debt (route here; do not reopen in #2745)

| Concern | Current owning Issue |
|---|---|
| `.workbuddy` / local-only root classification | #2953 |
| Placeholder / adapter-naming directory overlap | #2954 (trigger-gated architecture debt) |
| Root legacy-exception lifecycle | #970 / #2331 (current root governance) |
| Document / documentation-placement defects | current document governance (not #2745) |
| Orphan CI/tools | #2846 |
