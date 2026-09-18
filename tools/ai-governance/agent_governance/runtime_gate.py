"""Canonical Work State + Runtime Action Gate (fail-closed, machine-decidable).

AI-HARDEN-WORKSTATE-GATE-01 (Issue #2294, Round 1..3). This module consolidates
the documented AI norms (root AGENTS.md, autonomous-execution.md A..E) into a
pre-action gate that returns a deterministic ALLOW / BLOCK receipt.

Design invariants (reviewer findings R1..R4, then Final Review F1..F4):

* F1 -- Production resolver must match the *real* canonical GitHub shape. The
  Issue body uses Markdown bullets + FULL-WIDTH colons (e.g. ``- Work Goal
  ID：...``, ``- Max Rounds：**3**``); canonical Work Goal / round / status /
  branch / PR / Scope / DoD / Convergence live across the Issue body AND the
  latest effective Coordinator comments (Activation / Correction / Final
  Correction). The resolver consumes all of them via "latest effective /
  superseding record" precedence and fails closed (GATE144) only on a missing /
  conflicting / unreadable canonical fact. A production-shape fixture reuses the
  exact same parsing logic on #2294-shaped data -- it is NOT a StaticWorkState
  self-report.

* F2 -- Frozen action semantics must match the 10-case matrix. ``switch-work``
  allows moving to a new Work Goal once the CURRENT goal has reached an exit
  status (case 5 ALLOW); only an *active* unrelated switch is blocked (case 4
  BLOCK, GATE113). ``dispatch-round`` has a NON-BYPASSABLE built-in Round /
  Convergence gate: round < max proceeds; round >= max without a valid
  Convergence Review record BLOCKs (GATE131); a valid ``continue`` decision
  allows and carries evidence. No optional CLI flag decides the hard gate.

* F3 -- A new scope item is BLOCKed by default. It is allowed ONLY when it is a
  blocker (``mutation_is_blocker``) AND the resolver has verified a canonical
  causality evidence pointer in the Issue/PR comments proving "not handling it
  means the current DoD cannot be met" (``blocker_causality_verified``). Caller
  free-text (``mutation_causality``) is NOT authorization. A same-WG unrelated
  addition is rejected by a negative oracle (GATE142); a real new-blocker id is
  accepted only via the verified positive oracle.

* F4 -- Action-before-write is NOT opt-in. Pure read-only projection queries stay
  compatible (``require_gate=False`` default), but any mutation / progression
  path (Preflight acceptance, dispatch / switch, branch / PR creation, adapter
  write entry, adding a blocker to scope) MUST hard-require a valid ALLOW
  receipt: missing or BLOCKed receipt fails closed with a stable diagnosis. The
  write-class CLI actions automatically enforce ``require_gate=True``.
"""
from __future__ import annotations

import hashlib
import json
import re
import subprocess
from dataclasses import dataclass, field
from datetime import datetime
from typing import Any, Callable, Protocol, Sequence

from agent_governance import repository_profile

# TD14-WBS07-01 (#2333): unified Workspace/Branch Entry Gate codes (151..158
# band). workspace_entry is self-contained and never imports this module.
from agent_governance.workspace_entry import (
    GATE151,
    GATE152,
    GATE153,
    GATE154,
    GATE155,
    GATE156,
    GATE157,
    GATE158,
)


# ---------------------------------------------------------------------------
# Stable gate codes. Never reuse a code for a different meaning.
# ---------------------------------------------------------------------------
GATE_OK = "GATE0"
GATE101 = "GATE101"  # status not in executable state
GATE102 = "GATE102"  # work goal not resolved (canonical identity missing)
GATE111 = "GATE111"  # action not in allowed_next_actions (or switch blocked)
GATE112 = "GATE112"  # action forbidden by resolver
GATE113 = "GATE113"  # active Work Goal: unrelated switch-work blocked
GATE121 = "GATE121"  # create-branch not allowed / target branch mismatch
GATE122 = "GATE122"  # create-pr not allowed / PR already exists for other branch
GATE131 = "GATE131"  # rounds exhausted without valid Convergence Review record
GATE132 = "GATE132"  # convergence decision is not 'continue'
GATE141 = "GATE141"  # scope mutation not allowed
GATE142 = "GATE142"  # scope mutation: unrelated same-WG addition (negative oracle)
GATE143 = "GATE143"  # new blocker without verified canonical causality evidence
GATE144 = "GATE144"  # source/parse failure for the requested action (fail-closed)
GATE145 = "GATE145"  # #2297: stale/mismatched Trusted Receipt fingerprint or branch
GATE146 = "GATE146"  # #2297: missing/illegal/conflicting canonical machine-state record
GATE147 = "GATE147"  # #2318: legacy bootstrap field cannot be uniquely resolved / not eligible


# Statuses in which the CURRENT Work Goal may be left for a new one (case 5).
EXIT_STATUSES = frozenset({
    "completed", "partial", "blocked", "needs-decision", "deferred", "superseded",
})
# Statuses that permit forward action on the SAME goal.
ACTIVE_STATUSES = frozenset({"active"})

ACTION_DISPATCH_ROUND = "dispatch-round"
ACTION_SWITCH_WORK = "switch-work"
ACTION_CREATE_BRANCH = "create-branch"
ACTION_CREATE_PR = "create-pr"
ACTION_SCOPE_MUTATION = "scope-mutation"
# TD14-WBS07-01 (#2333): unified workspace/branch entry gate. Evaluated BEFORE
# the first repository tracked mutation; Explicit Task and Self-discovery both
# consume this single action (no second framework).
ACTION_ENTER_TASK = "enter-task"
KNOWN_ACTIONS = frozenset({
    ACTION_DISPATCH_ROUND,
    ACTION_SWITCH_WORK,
    ACTION_CREATE_BRANCH,
    ACTION_CREATE_PR,
    ACTION_SCOPE_MUTATION,
    ACTION_ENTER_TASK,
})
# Actions that are inherently mutation / progression (F4 hard-require receipt).
WRITE_ACTIONS = frozenset(KNOWN_ACTIONS)


@dataclass(frozen=True)
class ConvergenceState:
    """Parsed canonical Convergence Review record (R4 / F1).

    ``exists`` is False when no valid record could be parsed (-> BLOCK GATE131).
    A present record carries a ``decision`` and optional ``evidence``. A
    successor / new carrier is recorded via ``rounds_from_record`` so the
    resolver / gate can refuse to reset the counter.
    """

    exists: bool = False
    decision: str | None = None
    evidence: str | None = None
    rounds_from_record: int | None = None

    def as_dict(self) -> dict[str, Any]:
        return {
            "exists": self.exists,
            "decision": self.decision,
            "evidence": self.evidence,
            "rounds_from_record": self.rounds_from_record,
        }


# Canonical machine-state schema version (AI-L4-AUTHORITY-RECEIPT-01, #2297).
# A structured machine record MUST declare this version; free-form Markdown is
# only human-readable context and can NEVER override the structured record.
MACHINE_STATE_SCHEMA_VERSION = "machine-state/v1"
_MACHINE_STATE_MARKER = "<!-- machine-state/v1 -->"


@dataclass(frozen=True)
class WorkState:
    """Canonical, resolver-produced work state. Never self-reported (F1).

    #2297: every WorkState also carries the canonical schema version and a
    deterministic ``state_fingerprint`` so a Trusted Receipt can be bound to the
    exact canonical state it was issued for. The fingerprint is computed by
    :func:`compute_state_fingerprint` and must be re-derived from the live
    resolver on every mutation boundary (never trusted from caller input).
    """

    issue: int | None = None
    pr: int | None = None
    status: str | None = None
    work_goal_id: str | None = None
    allowed_next_actions: frozenset[str] = field(default_factory=frozenset)
    forbidden_actions: frozenset[str] = field(default_factory=frozenset)
    in_scope_ids: frozenset[str] = field(default_factory=frozenset)
    dod_identity: str | None = None
    current_round: int | None = None
    max_rounds: int | None = None
    convergence: ConvergenceState = field(default_factory=ConvergenceState)
    active_branch: str | None = None
    active_pr: int | None = None
    # #2299: the task's canonical (intended) branch, e.g. the Issue-derived
    # chore/l4-autonomous-execution-2299. A fresh task (no active_branch yet)
    # may create this branch exactly once; any other name is a replacement.
    canonical_branch: str | None = None
    # #2299: exactly-once trackers resolved from GitHub facts at the boundary.
    # existing_branches lists branches already created for this task; a canonical
    # branch already present BLOCKs a second (replacement) branch. open_prs_for_
    # canonical counts open PRs targeting the canonical branch; >0 BLOCKs a second
    # (replacement) PR so only the first PR is ever ALLOWed.
    existing_branches: tuple[str, ...] = ()
    open_prs_for_canonical: int = 0
    # #2299 C3: whether the canonical branch already exists in live remote branch
    # facts. A fresh first PR must NOT be ALLOWed before the branch exists.
    canonical_branch_exists: bool = False
    # F3: set True only when the resolver verified a canonical causality
    # evidence pointer for a proposed new blocker in Issue/PR comments.
    blocker_causality_verified: bool = False
    blocker_causality_pointer: str | None = None
    # #2333 B1: competing-occupancy facts, mechanically collected from live
    # remote branch/PR channels by GitHubWorkStateResolver (never self-report).
    # foreign_open_pr_head_branches: heads of OPEN PRs not belonging to this
    # task (-> GATE153). foreign_task_branches: live remote heads outside this
    # task's binding set and outside open PRs (other in-flight tasks /
    # preserved branches -> GATE157). occupancy_source_error: any failure to
    # read these channels blocks enter-task (fail-closed) without blocking
    # other actions.
    foreign_open_pr_head_branches: tuple[str, ...] = ()
    foreign_task_branches: tuple[str, ...] = ()
    occupancy_source_error: str | None = None
    source_errors: tuple[str, ...] = ()
    # #2297: canonical machine-state schema version + deterministic fingerprint.
    schema_version: str = MACHINE_STATE_SCHEMA_VERSION
    state_fingerprint: str | None = None
    route: str | None = None
    head_sha: str | None = None
    scope_identity: str | None = None
    machine_authority_verified: bool = False

    def has_source_error(self, *codes: str) -> bool:
        if not codes:
            return bool(self.source_errors)
        return any(err in codes for err in self.source_errors)

    def as_dict(self) -> dict[str, Any]:
        return {
            "issue": self.issue,
            "pr": self.pr,
            "status": self.status,
            "work_goal_id": self.work_goal_id,
            "allowed_next_actions": sorted(self.allowed_next_actions),
            "forbidden_actions": sorted(self.forbidden_actions),
            "in_scope_ids": sorted(self.in_scope_ids),
            "dod_identity": self.dod_identity,
            "current_round": self.current_round,
            "max_rounds": self.max_rounds,
            "convergence": {
                "exists": self.convergence.exists,
                "decision": self.convergence.decision,
                "evidence": self.convergence.evidence,
                "rounds_from_record": self.convergence.rounds_from_record,
            },
            "active_branch": self.active_branch,
            "active_pr": self.active_pr,
            "canonical_branch": self.canonical_branch,
            "existing_branches": list(self.existing_branches),
            "open_prs_for_canonical": self.open_prs_for_canonical,
            "canonical_branch_exists": self.canonical_branch_exists,
            "blocker_causality_verified": self.blocker_causality_verified,
            "blocker_causality_pointer": self.blocker_causality_pointer,
            "foreign_open_pr_head_branches": list(self.foreign_open_pr_head_branches),
            "foreign_task_branches": list(self.foreign_task_branches),
            "occupancy_source_error": self.occupancy_source_error,
            "source_errors": list(self.source_errors),
            "schema_version": self.schema_version,
            "state_fingerprint": self.state_fingerprint,
            "route": self.route,
            "head_sha": self.head_sha,
            "scope_identity": self.scope_identity,
            "machine_authority_verified": self.machine_authority_verified,
        }


@dataclass(frozen=True)
class ActionRequest:
    action: str
    target_branch: str | None = None
    target_work_goal: str | None = None
    proposed_scope_ids: frozenset[str] = field(default_factory=frozenset)
    mutation_is_blocker: bool = False
    # F3: caller free-text is NOT authorization; only the resolver-verified
    # ``blocker_causality_verified`` flag authorizes a new blocker.
    mutation_causality: str | None = None
    # Canonical selector is carried explicitly across every mutation boundary.
    issue: int | None = None
    pr: int | None = None
    # #2333 enter-task inputs: phase ("plan"|"pre-write"), workspace mode
    # ("primary"|"external-worktree") and an explicit isolation reason. The
    # collected WorkspaceFacts object is passed through ``workspace_facts``
    # (mechanically gathered by the CLI; the gate NEVER trusts a self-report).
    workspace_phase: str | None = None
    workspace_mode: str | None = None
    isolation_reason: str | None = None
    workspace_facts: Any = None
    workspace_facts_error: str | None = None
    # #2333 B2: deterministic fingerprint of the collected workspace scene
    # (computed by the machine entry right after collection). Participates in
    # request/receipt freshness so an ALLOW receipt cannot outlive the scene
    # it was issued for.
    workspace_facts_fingerprint: str | None = None


@dataclass(frozen=True)
class GateDecision:
    ok: bool
    code: str
    reason: str
    evidence: dict[str, Any] = field(default_factory=dict)

    def as_dict(self) -> dict[str, Any]:
        return {"ok": self.ok, "code": self.code, "reason": self.reason, "evidence": self.evidence}


@dataclass(frozen=True)
class GateReceipt:
    action: str
    decision: GateDecision
    work_state: WorkState
    # #2297: bind the receipt to the exact canonical state it was issued for.
    # ``state_fingerprint`` is the deterministic :func:`compute_state_fingerprint`
    # of ``work_state``; a mutation boundary re-derives the fingerprint from the
    # live resolver and refuses any receipt whose fingerprint does not match
    # (stale / hand-crafted / replayed). ``active_branch`` pins the carrier
    # branch so a receipt from another branch cannot authorize this one.
    state_fingerprint: str | None = None
    active_branch: str | None = None
    request_fingerprint: str | None = None
    work_goal_id: str | None = None
    issue: int | None = None
    pr: int | None = None
    head_sha: str | None = None
    # #2333 B2: workspace-scene freshness binding carried on the receipt.
    workspace_facts_fingerprint: str | None = None

    @property
    def ok(self) -> bool:
        return self.decision.ok

    @property
    def code(self) -> str:
        return self.decision.code

    def as_dict(self) -> dict[str, Any]:
        return {
            "action": self.action,
            "decision": self.decision.as_dict(),
            "work_state": self.work_state.as_dict(),
            "state_fingerprint": self.state_fingerprint,
            "active_branch": self.active_branch,
            "request_fingerprint": self.request_fingerprint,
            "work_goal_id": self.work_goal_id,
            "issue": self.issue,
            "pr": self.pr,
            "head_sha": self.head_sha,
            "workspace_facts_fingerprint": self.workspace_facts_fingerprint,
        }


# ---------------------------------------------------------------------------
# Resolver protocol -- the only place that touches GitHub / git / filesystem.
# ---------------------------------------------------------------------------
class WorkStateResolver(Protocol):
    def resolve(self, issue: int | None = None, pr: int | None = None) -> WorkState:
        ...


def _safe_run(cmd: Sequence[str], *, timeout: float = 20.0) -> tuple[int, str, str]:
    """Run a command and return the legacy ``(rc, stdout, stderr)`` tuple.

    #2687 R2: GitHub reads must not own a second transport policy.  ``gh``
    invocations are delegated to the canonical Store adapter (single
    timeout/retry/stall/error-classification policy); local ``git`` calls keep
    using a plain bounded subprocess because they are not GitHub facts.  The
    ``timeout`` argument stays accepted for call-site compatibility and applies
    only to the non-``gh`` path.
    """
    import json as _json

    parts = [str(c) for c in cmd]
    if parts[:1] == ["gh"]:
        from agent_governance import github_store as _gs

        gh_cmd = _gs.make_gh_cmd()
        try:
            payload = _gs.transport_json(parts, "runtime_gate gh")
        except _gs.GitHubStoreError as exc:
            return 1, "", str(exc)
        return 0, _json.dumps(payload), ""
    try:
        proc = subprocess.run(
            list(cmd), capture_output=True, text=True, encoding="utf-8", timeout=timeout,
        )
        return proc.returncode, proc.stdout, proc.stderr
    except Exception as exc:  # pragma: no cover - defensive
        return 1, "", f"{type(exc).__name__}: {exc}"


def _parse_paginated_json(out: str) -> Any:
    """Deterministically parse `gh api --paginate` output (AI-L4-LEGACY-BOOTSTRAP-01).

    Standard `gh api --paginate` (without `--slurp`) may return either:
      * a single merged JSON array for array endpoints, OR
      * one JSON document per page for object endpoints.

    This helper decodes EVERY top-level JSON document in the stream and
    aggregates them deterministically in page order:
      * exactly one document -> that document is returned unchanged;
      * multiple array documents -> their items are concatenated (page order);
      * multiple object documents -> a list of those objects (page order).

    Any malformed document raises ``json.JSONDecodeError`` so the resolver
    fails closed instead of silently dropping a page. This keeps single-page and
    multi-page behaviour identical and independent of `--slurp` support.
    """
    text = out.strip()
    if not text:
        return None
    decoder = json.JSONDecoder()
    docs: list[Any] = []
    idx = 0
    end = len(text)
    while idx < end:
        while idx < end and text[idx].isspace():
            idx += 1
        if idx >= end:
            break
        obj, idx = decoder.raw_decode(text, idx)
        docs.append(obj)
    if not docs:
        return None
    if len(docs) == 1:
        return docs[0]
    if all(isinstance(d, list) for d in docs):
        return [item for page in docs for item in page]
    return docs


# Full-width colon (：) and half-width colon (:) are both accepted.
_COLON = "：:"
_BULLET = ("-", "*", "+", "•")


def _strip_label(line: str) -> str | None:
    """Return the value after a leading bullet + label + colon, or None."""
    s = line.strip()
    # drop a leading markdown bullet if present
    while s and s[0] in _BULLET:
        s = s[1:].strip()
    # must contain a colon to be a label:value line
    idx = next((i for i, ch in enumerate(s) if ch in _COLON), None)
    if idx is None:
        return None
    label = s[:idx].strip().lower()
    value = s[idx + 1:].strip()
    # strip markdown emphasis like **3**
    value = re.sub(r"[*_`]", "", value).strip()
    return (label, value)


# #2321/#2324 H2 (post-merge correction): body-fact extraction MUST be strict
# and deny-by-default. A field is promoted to machine-state ONLY when its label
# exactly matches a canonical name. Ambiguous/substring labels (e.g.
# `Previous Route:`, `Validation Route:`, `Legacy Status:`, `Previous Status:`)
# MUST NOT be promoted. This blocklist guards the exact-match allowlist below.
_BODY_FACT_BLOCKLIST_PREFIXES = (
    "previous ",
    "validation ",
    "legacy ",
    "next ",
    "proposed ",
    "candidate ",
    "suggested ",
)
# Canonical exact-match labels that may be promoted (after blocklist guard).
_BODY_FACT_ALLOWLIST = {
    "work goal id",
    "status",
    "max rounds",
    "max round",
    "current round",
    "round",
    "in scope",
    "dod identity",
    "dod",
    "scope identity",
    "route",
    "route id",
    "allowed next",
    "allowed actions",
    "forbidden",
    "convergence decision",
    "convergence",
}


def _parse_body_facts(body: str) -> dict[str, Any]:
    """Parse canonical Work Goal fields from an Issue/PR body (F1 real shape).

    Supports BOTH canonical shapes found in real #2294 text:
      * bullet ``- Label：value`` lines (with full/half-width colons), AND
      * section headers ``## In Scope`` / ``## Definition of Done`` whose body
        lines carry the value (comma list, or ``DOD-xxx: ...``).

    #2321/#2324 H2: deny-by-default. A label is promoted ONLY when it exactly
    matches a canonical field name AND is NOT a blocked prefix (e.g.
    `Previous Route:`, `Validation Route:`, `Legacy Status:`). Substring matches
    are rejected so prose/adjacent fields cannot leak into machine-state.
    Action policy follows the SAME rule as strict Authority comments: a label
    present but with all tokens unknown/malformed does NOT emit an empty
    resolved set (that would be a permissive substitute for an unparseable
    policy); the field is left absent -> GATE147. Missing keys stay absent ->
    fail closed.
    """
    out: dict[str, Any] = {}
    section: str | None = None
    for raw in body.splitlines():
        stripped = raw.strip()
        # Section header detection (## In Scope / ## Definition of Done / etc).
        hm = re.match(r"^#{1,6}\s+(.*)$", stripped)
        if hm:
            title = hm.group(1).strip().lower()
            section = title if ("in scope" in title or "definition of done" in title
                                or title == "dod") else None
            continue
        # Section-body handling (only for recognized sections).
        if section == "in scope":
            item = re.sub(r"^[-*]\s*", "", stripped).strip()
            if item:
                ids = [p.strip() for p in item.split(",") if p.strip()]
                out.setdefault("in_scope_ids", set()).update(ids)
            continue
        if section in ("definition of done", "dod"):
            m = re.match(r"^(DOD[-\w]*)\s*[:：]?", stripped)
            if m:
                out["dod_identity"] = m.group(1)
            continue
        # Bullet label:value handling.
        parsed = _strip_label(raw)
        if not parsed:
            continue
        label, value = parsed
        if not value:
            continue
        # #2321/#2324 H2: deny-by-default guard. Block ambiguous/substring labels.
        if label not in _BODY_FACT_ALLOWLIST or label.startswith(_BODY_FACT_BLOCKLIST_PREFIXES):
            continue
        if label == "work goal id":
            out["work_goal_id"] = value
        elif label == "status":
            # only accept a canonical status value (markdown emphasis stripped).
            m = re.fullmatch(_KNOWN_STATUS, value)
            if m:
                out["status"] = m.group(1)
        elif label in ("max rounds", "max round"):
            m = re.search(r"\d+", value)
            if m:
                out["max_rounds"] = int(m.group(0))
        elif label in ("round", "current round"):
            m = re.search(r"\d+", value)
            if m:
                out["current_round"] = int(m.group(0))
        elif label == "in scope":
            ids = [p.strip() for p in value.split(",") if p.strip()]
            out["in_scope_ids"] = set(ids)
        elif label in ("dod identity", "dod"):
            out["dod_identity"] = value
        elif label == "scope identity":
            # AI-L4-LEGACY-BOOTSTRAP-01 (#2318): an explicit, stable scope
            # identity is a machine field; prose `In Scope` must NOT be promoted.
            if value:
                out["scope_identity"] = value
        elif label in ("route", "route id"):
            # AI-L4-LEGACY-BOOTSTRAP-01 (#2318): canonical route (strip
            # backticks). Candidate/proposed routes are rejected by the blocklist
            # guard above and never promoted to machine authority.
            m = re.search(r"[A-Za-z][\w.-]*", value)
            if m:
                out["route"] = m.group(0)
        elif label in ("allowed next", "allowed actions"):
            parsed = {
                a.strip() for a in value.split(",") if a.strip() in KNOWN_ACTIONS
            }
            # #2324 H2 (final): a label present but all tokens unknown/malformed
            # MUST NOT emit an empty resolved set (that would substitute an
            # unparseable policy with a permissive empty set); leave absent so
            # `_req_set` BLOCKs GATE147.
            if parsed:
                out["allowed_next_actions"] = parsed
        elif label == "forbidden":
            parsed = {
                a.strip() for a in value.split(",") if a.strip() in KNOWN_ACTIONS
            }
            if parsed:
                out["forbidden_actions"] = parsed
        elif label in ("convergence decision", "convergence"):
            if "evidence:" in value:
                decision, _, evidence = value.partition("evidence:")
                out["convergence"] = ConvergenceState(
                    exists=True, decision=decision.strip() or None,
                    evidence=evidence.strip() or None,
                )
            else:
                out["convergence"] = ConvergenceState(exists=True, decision=value or None)
    return out


# Latest-effective Coordinator comment markers (Round 1/3, 2/3, 3/3, etc).
_ROUND_LINE_RE = re.compile(r"(?i)^round\s+(\d+)\s*/\s*(\d+)\s*$")
# status must be an explicit "Status: <known-state>" with a colon and a value in
# the canonical set; a bare "status not ..." mention must NOT match.
_KNOWN_STATUS = r"(active|completed|blocked|partial|needs-decision|deferred|superseded)"
_CONV_DECISION_WORDS = ("continue", "replan", "consolidate", "stop-scope-expansion", "needs-decision")
# K3: canonical blocker-causality labels (exact, line-local).
_BLOCKER_CAUSALITY_LABELS = (
    "blocker causality verified",
    "canonical blocker evidence",
    "causality pointer",
)
# #2324 Round 2/2 (Review 5037536602): strict legacy Authority comment machine
# fields MUST be parsed line-local/exact (deny-by-default), NOT via unanchored
# substring regexes. An unanchored `_STATUS_RE`/`_ROUTE_RE` would let a
# `Legacy Status: deferred` or `Previous Route: gov.old` / `Validation Route:
# gov.valid` line populate the canonical `status`/`route` machine field. We
# therefore reuse the same exact-label allowlist + blocklist mechanism as
# `_parse_body_facts`, extended with the Coordinator-specific labels (`branch`,
# `pr`, `current round authorization`, `convergence review`, blocker-causality
# labels). Only canonical labels contribute; anything under a forbidden prefix
# (`Previous`/`Validation`/`Legacy`/`Next`/`Proposed`/`Candidate`/`Suggested`)
# is rejected.
_COORD_COMMENT_ALLOWLIST = _BODY_FACT_ALLOWLIST | {
    "branch",
    "pr",
    "current round authorization",
    "convergence review",
    *_BLOCKER_CAUSALITY_LABELS,
}


def _parse_coordinator_comment(comment: str) -> dict[str, Any]:
    """Extract latest-effective facts from a Coordinator comment (F1).

    #2324 Round 2/2 (Review 5037536602): every machine field is parsed
    **line-local and exact** (deny-by-default). We do NOT substring-scan the
    whole comment for `Status`/`Branch`/`PR`/`Route`/`Scope Identity`. Instead
    each line is normalized via `_strip_label` and only accepted when its exact
    label is a canonical Coordinator field AND is not a blocked prefix (e.g.
    `Previous Route` / `Validation Route` / `Legacy Status` /
    `Candidate|Proposed Branch|PR|Route|Status`). A marker-bearing Authority
    comment therefore can no longer manufacture a canonical machine field from
    an adjacent/forbidden label.
    """
    out: dict[str, Any] = {}
    for line in comment.splitlines():
        stripped = line.strip()
        if not stripped:
            continue
        # Bare round record: `Round 2/3` (line-local, exact). A line such as
        # `Previous Round 2/3` or prose mentioning `Round 1/3` mid-line does NOT
        # match because the whole stripped line must be exactly `Round N/M`.
        rm = _ROUND_LINE_RE.match(stripped)
        if rm:
            out["current_round"] = int(rm.group(1))
            out["max_rounds"] = int(rm.group(2))
            continue
        parsed = _strip_label(line)
        if not parsed:
            continue
        label, value = parsed
        if not value:
            continue
        # Deny-by-default: only canonical exact labels survive; forbidden
        # prefixes are rejected.
        if label not in _COORD_COMMENT_ALLOWLIST or label.startswith(_BODY_FACT_BLOCKLIST_PREFIXES):
            continue
        if label == "status":
            m = re.fullmatch(_KNOWN_STATUS, value)
            if m:
                out["status"] = m.group(1)
        elif label == "route" or label == "route id":
            # A canonical route is a single clean token; prose after the token
            # must not be silently accepted.
            m = re.fullmatch(r"[A-Za-z][\w.-]*", value)
            if m:
                out["route"] = m.group(0)
        elif label == "branch":
            # Canonical branch value is a single non-whitespace token; an inline
            # sentence (`Branch: fix/x and pr #9`) must NOT be accepted.
            m = re.fullmatch(r"[^\s]+", value)
            if m:
                out["active_branch"] = m.group(0)
        elif label == "pr":
            # Canonical PR value is a bare number (`PR: #2296` / `PR: 2296`).
            m = re.fullmatch(r"#?\s*(\d+)", value)
            if m:
                out["active_pr"] = int(m.group(1))
        elif label == "scope identity":
            if value:
                out["scope_identity"] = value
        elif label == "current round":
            m = re.search(r"\d+", value)
            if m:
                out["current_round"] = int(m.group(0))
        elif label in ("max rounds", "max round"):
            m = re.search(r"\d+", value)
            if m:
                out["max_rounds"] = int(m.group(0))
        elif label == "current round authorization":
            m = re.match(r"(\d+)\s*/\s*(\d+)", value)
            if m:
                out["current_round"] = int(m.group(1))
                out["max_rounds"] = int(m.group(2))
        elif label in ("allowed next", "allowed actions"):
            parsed_actions = {
                a.strip() for a in value.split(",")
                if a.strip() in KNOWN_ACTIONS}
            # #2321/#2324 H2: only-unknown/malformed policy resolves to NOTHING
            # (absent) -> GATE147, never a permissive empty set (B4).
            if parsed_actions:
                out["allowed_next_actions"] = parsed_actions
        elif label == "forbidden":
            parsed_actions = {
                a.strip() for a in value.split(",")
                if a.strip() in KNOWN_ACTIONS}
            if parsed_actions:
                out["forbidden_actions"] = parsed_actions
        elif label in ("convergence", "convergence decision", "convergence review"):
            for word in _CONV_DECISION_WORDS:
                if word in value.lower():
                    out["convergence"] = ConvergenceState(
                        exists=True, decision=word,
                        evidence="canonical Coordinator convergence record")
                    break
        elif label in _BLOCKER_CAUSALITY_LABELS:
            # K3: canonical blocker-causality evidence. Only a Coordinator record
            # that explicitly cites canonical evidence flips the verified flag;
            # caller free-text must never be treated as authorization.
            pointer = value.strip()
            if pointer:
                out["blocker_causality_verified"] = True
                out["blocker_causality_pointer"] = pointer
    return out


def _latest_effective(comments: list[str]) -> dict[str, Any]:
    """Merge Coordinator comments by latest-effective precedence (F1).

    Later comments supersede earlier ones for any field they mention. A simple
    "last wins per key" merge over the chronological list is sufficient and
    deterministic for the canonical relay pattern.
    """
    merged: dict[str, Any] = {}
    for c in comments:
        if not isinstance(c, str):
            continue
        facts = _parse_coordinator_comment(c)
        for k, v in facts.items():
            merged[k] = v
    return merged


def _parse_convergence(raw: Any) -> ConvergenceState:
    if raw is None:
        return ConvergenceState(exists=False)
    if isinstance(raw, ConvergenceState):
        return raw
    if isinstance(raw, dict):
        decision = raw.get("decision")
        if isinstance(decision, str) and decision:
            return ConvergenceState(
                exists=True,
                decision=decision,
                evidence=raw.get("evidence") if isinstance(raw.get("evidence"), str) else None,
                rounds_from_record=raw.get("rounds") if isinstance(raw.get("rounds"), int) else None,
            )
    return ConvergenceState(exists=False)


class StaticWorkStateResolver:
    """Deterministic resolver for unit tests: injects a fully-formed WorkState.

    Unlike the production resolver, it does NOT exercise the real parsing logic,
    so it must NOT be used to claim F1 production-shape coverage. Use
    ``ProductionShapeWorkStateResolver`` for that.
    """

    def __init__(self, facts: dict[str, Any]) -> None:
        self._facts = facts

    def resolve(self, issue: int | None = None, pr: int | None = None) -> WorkState:
        f = self._facts
        conv = f.get("convergence")
        convergence = _parse_convergence(conv) if not isinstance(conv, ConvergenceState) else conv
        return WorkState(
            issue=issue if issue is not None else f.get("issue"),
            pr=pr if pr is not None else f.get("pr"),
            status=f.get("status"),
            work_goal_id=f.get("work_goal_id"),
            allowed_next_actions=frozenset(f.get("allowed_next_actions", ())),
            forbidden_actions=frozenset(f.get("forbidden_actions", ())),
            in_scope_ids=frozenset(f.get("in_scope_ids", ())),
            dod_identity=f.get("dod_identity"),
            current_round=f.get("current_round"),
            max_rounds=f.get("max_rounds"),
            convergence=convergence,
            active_branch=f.get("active_branch"),
            active_pr=f.get("active_pr"),
            blocker_causality_verified=bool(f.get("blocker_causality_verified", False)),
            blocker_causality_pointer=f.get("blocker_causality_pointer"),
            source_errors=tuple(f.get("source_errors", ())),
            route=f.get("route"), head_sha=f.get("head_sha"),
            scope_identity=f.get("scope_identity"),
            machine_authority_verified=bool(f.get("machine_authority_verified", False)),
        )


def _resolve_work_state(
    *,
    issue_body: str | None = None,
    comments: list[str] | None = None,
    pr_body: str | None = None,
    pr_comments: list[str] | None = None,
    active_branch: str | None = None,
    active_pr: int | None = None,
    head_sha: str | None = None,
    canonical_branch: str | None = None,
    issue: int | None = None,
    pr: int | None = None,
    require_machine_authority: bool = False,
) -> WorkState:
    """Shared canonical Work State normalization (K1: live + fixture reuse it).

    Both :class:`GitHubWorkStateResolver` and :class:`ProductionShapeWorkStateResolver`
    MUST route through this single function so the production parser and the
    production-shape oracle are byte-for-byte the same normalization. The function
    never invents facts the canonical text does not carry — ``allowed`` comes only
    from the parsed ``- Allowed Next Actions：`` list, never force-unioned. The
    gate evaluators decide reuse/correction policy from target vs active facts.
    """
    errors: list[str] = []
    body_facts: dict[str, Any] = {}
    comments = list(comments or [])
    pr_comments = list(pr_comments or [])

    if require_machine_authority:
        # v1 authority is carried by the selected Issue timeline. PR body/review
        # text remains human-readable context; it cannot outrank a later Issue
        # carrier merely because separate API collections were concatenated.
        carriers = [issue_body or "", *comments]
        try:
            rec = _latest_machine_state_record(carriers)
        except RuntimeGateBlocked as exc:
            return WorkState(issue=issue, pr=pr, source_errors=(
                f"{GATE146}:{exc.decision.reason}",
            ))
        if rec is None:
            return WorkState(issue=issue, pr=pr, source_errors=(
                f"{GATE146}:no canonical machine-state/v1 record in eligible carrier",
            ))
        authority_errors: list[str] = []
        if rec.carrier_issue != issue:
            authority_errors.append(
                f"{GATE146}:carrier_issue {rec.carrier_issue!r} != selector {issue!r}")
        if pr is not None and rec.active_pr != pr:
            authority_errors.append(
                f"{GATE146}:active_pr {rec.active_pr!r} != selector {pr!r}")
        if head_sha is not None and rec.head_sha != head_sha:
            authority_errors.append(
                f"{GATE146}:head_sha {rec.head_sha!r} != live {head_sha!r}")
        convergence = ConvergenceState(
            exists=rec.convergence_decision is not None,
            decision=rec.convergence_decision,
            evidence="canonical machine-state/v1 record" if rec.convergence_decision else None,
            rounds_from_record=rec.current_round,
        )
        ws = WorkState(
            issue=issue, pr=pr, status=rec.status,
            work_goal_id=rec.work_goal_id,
            allowed_next_actions=rec.allowed_actions,
            forbidden_actions=rec.forbidden_actions,
            in_scope_ids=frozenset({rec.scope_identity}) if rec.scope_identity else frozenset(),
            dod_identity=rec.dod_identity,
            current_round=rec.current_round, max_rounds=rec.max_rounds,
            convergence=convergence, active_branch=rec.active_branch,
            active_pr=rec.active_pr, source_errors=tuple(authority_errors),
            route=rec.route, head_sha=rec.head_sha,
            scope_identity=rec.scope_identity, machine_authority_verified=True,
        )
        return WorkState(**{**ws.__dict__, "state_fingerprint": compute_state_fingerprint(ws)})

    if issue_body is not None:
        body_facts = _parse_body_facts(issue_body)
    coord = _latest_effective(comments)
    if pr_body:
        body_facts.update(_parse_body_facts(pr_body))
    if pr_comments:
        coord.update(_latest_effective(pr_comments))

    work_goal_id = body_facts.get("work_goal_id")
    max_rounds = body_facts.get("max_rounds") or coord.get("max_rounds")
    current_round = coord.get("current_round") or body_facts.get("current_round")
    status = coord.get("status") or ("active" if issue is not None else None)
    in_scope = set(body_facts.get("in_scope_ids", set()))
    dod = body_facts.get("dod_identity")
    allowed = set(body_facts.get("allowed_next_actions", set()))
    forbidden = set(body_facts.get("forbidden_actions", set()))
    convergence = body_facts.get("convergence") or coord.get("convergence") or ConvergenceState(exists=False)
    resolved_branch = coord.get("active_branch") or active_branch
    resolved_pr = coord.get("active_pr") or active_pr or pr
    # K3: canonical blocker-causality evidence is parsed from the Coordinator
    # record (never caller free-text).
    causality_verified = bool(coord.get("blocker_causality_verified", False))
    causality_pointer = coord.get("blocker_causality_pointer")

    if work_goal_id is None:
        errors.append("work_goal_id:unresolved")
    if max_rounds is None:
        errors.append("max_rounds:unresolved")
    if current_round is None:
        errors.append("current_round:unresolved")

    return WorkState(
        issue=issue, pr=resolved_pr,
        status=status, work_goal_id=work_goal_id,
        allowed_next_actions=frozenset(allowed),
        forbidden_actions=frozenset(forbidden),
        in_scope_ids=frozenset(in_scope), dod_identity=dod,
        current_round=current_round, max_rounds=max_rounds,
        convergence=convergence, active_branch=resolved_branch, active_pr=resolved_pr,
        canonical_branch=canonical_branch,
        blocker_causality_verified=causality_verified,
        blocker_causality_pointer=causality_pointer,
        source_errors=tuple(errors),
        head_sha=head_sha,
    )


class ProductionShapeWorkStateResolver:
    """F1 production-shape fixture resolver.

    Reuses the EXACT same normalization as ``GitHubWorkStateResolver`` via
    :func:`_resolve_work_state` (body facts + latest-effective Coordinator
    comments), but is fed #2294-shaped fixture text instead of live network
    calls. This proves the production parser matches the real canonical shape
    without a self-reported Static WorkState. It injects NO extra facts — the
    fixture text is the only source (K1).
    """

    def __init__(self, issue_body: str, comments: list[str],
                 pr_body: str | None = None, pr_comments: list[str] | None = None,
                 active_branch: str | None = None, active_pr: int | None = None,
                 head_sha: str | None = None, canonical_branch: str | None = None,
                 require_machine_authority: bool = False) -> None:
        self._issue_body = issue_body
        self._comments = list(comments or [])
        self._pr_body = pr_body
        self._pr_comments = list(pr_comments or [])
        self._active_branch = active_branch
        self._active_pr = active_pr
        self._head_sha = head_sha
        self._canonical_branch = canonical_branch
        self._require_machine_authority = require_machine_authority

    def resolve(self, issue: int | None = None, pr: int | None = None) -> WorkState:
        return _resolve_work_state(
            issue_body=self._issue_body, comments=self._comments,
            pr_body=self._pr_body, pr_comments=self._pr_comments,
            active_branch=self._active_branch, active_pr=self._active_pr,
            head_sha=self._head_sha, canonical_branch=self._canonical_branch,
            issue=issue, pr=pr,
            require_machine_authority=self._require_machine_authority,
        )


class GitHubWorkStateResolver:
    """Resolve Work State from canonical GitHub Issue/PR + local git facts (F1).

    Consumes Issue body + Issue comments + PR body + PR comments/reviews, taking
    the latest-effective Coordinator record, then routes through the shared
    :func:`_resolve_work_state` normalization so live and fixture oracles agree.
    Fail-closed: any read/parse failure is recorded in ``source_errors`` and the
    field is left None (-> BLOCK).
    """

    def __init__(
        self,
        repo: str | None = None,
        gh_cmd: Callable[[Sequence[str]], tuple[int, str, str]] = lambda c: _safe_run(c),
        git_cmd: Callable[[Sequence[str]], tuple[int, str, str]] = lambda c: _safe_run(c),
        canonical_branch: str | None = None,
    ) -> None:
        # #2687 R2: identity resolves from the single governance profile when not
        # injected; no Huayan literal is embedded in the gate.
        self._repo = repository_profile.resolve_profile(repository=repo).repository
        self._gh = gh_cmd
        self._git = git_cmd
        self._canonical_branch = canonical_branch

    def _gh_json(self, *args: str, paginate: bool = False) -> tuple[Any | None, str | None]:
        cmd = ["gh", "api", *args]
        if paginate:
            # AI-L4-LEGACY-BOOTSTRAP-01 (#2318): use the standard `gh api
            # --paginate` contract. We intentionally do NOT pass `--slurp`:
            # current gh CLI rejects `--slurp` combined with `--jq`/`--template`
            # (the production defect this task fixes). Aggregation of the
            # multi-page JSON stream is deterministic in `_parse_paginated_json`.
            cmd.extend(["--paginate"])
        cmd.extend(["--jq", "."])
        rc, out, err = self._gh(cmd)
        if rc != 0:
            return None, (err or "gh failed").strip() or "gh non-zero exit"
        try:
            return _parse_paginated_json(out), None
        except json.JSONDecodeError as exc:
            return None, f"gh JSON invalid: {exc}"

    def resolve(self, issue: int | None = None, pr: int | None = None) -> WorkState:
        errors: list[str] = []
        issue_body: str | None = None
        comments: list[str] = []
        pr_body: str | None = None
        pr_comments: list[str] = []
        active_branch: str | None = None
        head_sha: str | None = None

        if issue is not None:
            data, err = self._gh_json(f"repos/{self._repo}/issues/{issue}")
            if err is not None:
                errors.append(f"issue:{err}")
            elif isinstance(data, dict):
                gh_state = data.get("state")
                status = "active" if gh_state == "open" else "completed"
                issue_body = data.get("body") if isinstance(data.get("body"), str) else ""
                # comments
                cdata, cerr = self._gh_json(
                    f"repos/{self._repo}/issues/{issue}/comments", paginate=True)
                if cerr is not None:
                    errors.append(f"issue_comments:{cerr}")
                elif isinstance(cdata, list):
                    comments = [c.get("body", "") for c in cdata if isinstance(c, dict)]
                # Issue-comment Coordinator record may carry active_branch / pr.
                coord = _latest_effective(comments)
                if coord.get("active_branch"):
                    active_branch = coord["active_branch"]

        if pr is not None:
            pdata, perr = self._gh_json(f"repos/{self._repo}/pulls/{pr}")
            if perr is not None:
                errors.append(f"pr:{perr}")
            elif isinstance(pdata, dict):
                pbody = pdata.get("body") if isinstance(pdata.get("body"), str) else ""
                pr_body = pbody
                head = pdata.get("head")
                if isinstance(head, dict) and isinstance(head.get("sha"), str):
                    head_sha = head["sha"]
                # PR reviews carry the Final Review decision.
                rdata, rerr = self._gh_json(
                    f"repos/{self._repo}/pulls/{pr}/reviews", paginate=True)
                if rerr is None and isinstance(rdata, list):
                    pr_comments = [
                        r.get("body", "") for r in rdata if isinstance(r, dict)
                    ]

        rc, out, err = self._git(["git", "rev-parse", "--abbrev-ref", "HEAD"])
        git_branch = out.strip() if rc == 0 and out.strip() else None
        # Local git is compatibility context only. Machine-authority mutation
        # decisions bind the branch/head from the structured GitHub carrier.
        active_branch = active_branch or git_branch

        ws = _resolve_work_state(
            issue_body=issue_body, comments=comments,
            pr_body=pr_body, pr_comments=pr_comments,
            active_branch=active_branch, active_pr=(pr if pr is not None else None),
            head_sha=head_sha, canonical_branch=self._canonical_branch,
            issue=issue, pr=pr,
            require_machine_authority=True,
        )

        # --- #2333 B1: mechanically collect competing-occupancy facts. ------
        # Channels reuse the SAME authority surfaces (gh api + git ls-remote);
        # no second query framework. The task's OWN binding set is excluded so
        # its canonical branch / open PR never count as foreign.
        occupancy_error: str | None = None
        open_pr_heads: set[str] = set()
        pulls, perr = self._gh_json(
            f"repos/{self._repo}/pulls?state=open&per_page=100", paginate=True)
        if perr is not None:
            occupancy_error = f"open PR heads unreadable: {perr}"
        elif isinstance(pulls, list):
            for item in pulls:
                if not isinstance(item, dict):
                    continue
                head = item.get("head")
                if isinstance(head, dict) and isinstance(head.get("ref"), str):
                    open_pr_heads.add(head["ref"])
        else:
            occupancy_error = "open PR heads payload not a list"

        remote_heads: set[str] = set()
        rc, out, err = self._git(
            ["git", "ls-remote", "--heads", "origin"])
        if rc != 0:
            occupancy_error = occupancy_error or f"remote heads unreadable: {(err or 'git failed').strip()}"
        else:
            for line in out.splitlines():
                parts = line.split()
                if len(parts) == 2 and parts[1].startswith("refs/heads/"):
                    remote_heads.add(parts[1][len("refs/heads/"):])

        own = {b for b in (
            ws.canonical_branch, self._canonical_branch, ws.active_branch,
            *ws.existing_branches) if b}
        # The default branch is never a "task branch" (GATE152 owns the
        # default-branch rule); excluding it keeps the foreign set semantic.
        foreign_pr_heads = tuple(sorted(open_pr_heads - own - {"main"}))
        foreign_tasks = tuple(
            sorted(remote_heads - own - open_pr_heads - {"main"}))

        if errors or occupancy_error is not None:
            ws = WorkState(
                issue=ws.issue, pr=ws.pr, status=ws.status, work_goal_id=ws.work_goal_id,
                allowed_next_actions=ws.allowed_next_actions,
                forbidden_actions=ws.forbidden_actions,
                in_scope_ids=ws.in_scope_ids, dod_identity=ws.dod_identity,
                current_round=ws.current_round, max_rounds=ws.max_rounds,
                convergence=ws.convergence, active_branch=ws.active_branch,
                active_pr=ws.active_pr, canonical_branch=ws.canonical_branch,
                blocker_causality_verified=ws.blocker_causality_verified,
                blocker_causality_pointer=ws.blocker_causality_pointer,
                foreign_open_pr_head_branches=foreign_pr_heads,
                foreign_task_branches=foreign_tasks,
                occupancy_source_error=occupancy_error,
                source_errors=tuple(set(ws.source_errors) | set(errors)),
                schema_version=ws.schema_version,
                state_fingerprint=ws.state_fingerprint,
                route=ws.route, head_sha=ws.head_sha,
                scope_identity=ws.scope_identity,
                machine_authority_verified=ws.machine_authority_verified,
            )
        else:
            ws = WorkState(
                issue=ws.issue, pr=ws.pr, status=ws.status, work_goal_id=ws.work_goal_id,
                allowed_next_actions=ws.allowed_next_actions,
                forbidden_actions=ws.forbidden_actions,
                in_scope_ids=ws.in_scope_ids, dod_identity=ws.dod_identity,
                current_round=ws.current_round, max_rounds=ws.max_rounds,
                convergence=ws.convergence, active_branch=ws.active_branch,
                active_pr=ws.active_pr, canonical_branch=ws.canonical_branch,
                blocker_causality_verified=ws.blocker_causality_verified,
                blocker_causality_pointer=ws.blocker_causality_pointer,
                foreign_open_pr_head_branches=foreign_pr_heads,
                foreign_task_branches=foreign_tasks,
                occupancy_source_error=None,
                source_errors=ws.source_errors,
                schema_version=ws.schema_version,
                state_fingerprint=ws.state_fingerprint,
                route=ws.route, head_sha=ws.head_sha,
                scope_identity=ws.scope_identity,
                machine_authority_verified=ws.machine_authority_verified,
            )
        return ws


# ---------------------------------------------------------------------------
# Pure-function gate evaluators. Each consumes an already-resolved WorkState.
# ---------------------------------------------------------------------------
def _fail_on_source_error(ws: WorkState, action: str) -> GateDecision | None:
    if ws.has_source_error():
        authority_error = next(
            (err for err in ws.source_errors if err.startswith(f"{GATE146}:")), None)
        non_authority_error = next(
            (err for err in ws.source_errors if not err.startswith(f"{GATE146}:")), None)
        return GateDecision(
            ok=False, code=GATE146 if authority_error and not non_authority_error else GATE144,
            reason=("canonical machine authority invalid; fail-closed"
                    if authority_error and not non_authority_error else
                    "canonical source unreadable/ambiguous; fail-closed"),
            evidence={"source_errors": list(ws.source_errors), "action": action},
        )
    return None


def _check_round_and_convergence(ws: WorkState) -> GateDecision | None:
    """F2: built-in, NON-BYPASSABLE Round / Convergence gate for dispatch-round."""
    if ws.current_round is None or ws.max_rounds is None:
        return GateDecision(
            ok=False, code=GATE131,
            reason="round/max not resolved from canonical facts (fail-closed)",
            evidence={"current_round": ws.current_round, "max_rounds": ws.max_rounds},
        )
    if ws.current_round >= ws.max_rounds:
        # Exhausted: only a valid Convergence Review allowing continuation saves it.
        conv = ws.convergence
        if not conv.exists or conv.decision != "continue":
            return GateDecision(
                ok=False, code=GATE131,
                reason="rounds exhausted without valid Convergence Review (continue)",
                evidence={"current_round": ws.current_round, "max_rounds": ws.max_rounds,
                          "convergence": conv.as_dict() if hasattr(conv, "as_dict") else None},
            )
        return GateDecision(
            ok=True, code=GATE_OK,
            reason="rounds exhausted but valid Convergence Review allows continuation",
            evidence={"decision": conv.decision, "evidence": conv.evidence,
                      "rounds_from_record": conv.rounds_from_record},
        )
    return None


def evaluate_dispatch_round(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if ws.status not in ACTIVE_STATUSES:
        return GateDecision(
            ok=False, code=GATE101,
            reason=f"work status not in executable state: {ws.status!r}",
            evidence={"status": ws.status},
        )
    if ws.work_goal_id is None:
        return GateDecision(
            ok=False, code=GATE102,
            reason="canonical work_goal_id unresolved",
            evidence={"work_goal_id": ws.work_goal_id},
        )
    # F2: built-in round/convergence gate (NOT optional / bypassable).
    round_gate = _check_round_and_convergence(ws)
    if round_gate is not None:
        return round_gate
    # An empty allowed_next_actions means the canonical text did NOT enumerate
    # a next-action whitelist; in that case the other gate rules (status / round
    # / convergence / target / scope) decide — we must NOT fail-open by treating
    # "absent whitelist" as "forbid everything" (K1: do not invent facts, and do
    # not over-block). The whitelist only constrains when it is explicitly set.
    if ws.allowed_next_actions and req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE111,
            reason="dispatch-round not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    return GateDecision(ok=True, code=GATE_OK, reason="dispatch-round allowed",
                        evidence={"status": ws.status, "round": ws.current_round,
                                  "max": ws.max_rounds})


def evaluate_switch_work(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action in ws.forbidden_actions:
        return GateDecision(
            ok=False, code=GATE112,
            reason="switch-work forbidden by canonical forbidden_actions",
            evidence={"forbidden": sorted(ws.forbidden_actions)},
        )
    # See dispatch-round: an empty whitelist does not forbid the action (K1).
    if ws.allowed_next_actions and req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE111,
            reason="switch-work not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    # K2 (fail-closed): a switch-work request MUST carry a complete target.
    # A missing target is ambiguous and must BLOCK — the gate must never infer
    # "same goal" from an absent selector (that is fail-open).
    if req.target_work_goal is None:
        return GateDecision(
            ok=False, code=GATE113,
            reason="switch-work target required; missing target is ambiguous (K2 fail-closed)",
            evidence={"current": ws.work_goal_id, "status": ws.status},
        )
    # F2 case 4 vs case 5: an ACTIVE current goal blocks an unrelated switch;
    # once the current goal reaches an EXIT status, switching to a new goal is
    # allowed (the goal has been left, not abandoned mid-flight).
    if req.target_work_goal != ws.work_goal_id:
        if ws.status in ACTIVE_STATUSES:
            return GateDecision(
                ok=False, code=GATE113,
                reason="active Work Goal: unrelated switch-work blocked (case 4)",
                evidence={"target": req.target_work_goal, "current": ws.work_goal_id,
                          "status": ws.status},
            )
        if ws.status in EXIT_STATUSES:
            return GateDecision(
                ok=True, code=GATE_OK,
                reason="current Work Goal in exit status; switch to new goal allowed (case 5)",
                evidence={"target": req.target_work_goal, "current": ws.work_goal_id,
                          "status": ws.status},
            )
        return GateDecision(
            ok=False, code=GATE113,
            reason="switch-work to different Work Goal blocked (status not exit)",
            evidence={"target": req.target_work_goal, "current": ws.work_goal_id,
                      "status": ws.status},
        )
    return GateDecision(ok=True, code=GATE_OK, reason="switch-work allowed (same goal)",
                        evidence={"work_goal_id": ws.work_goal_id})


def evaluate_create_branch(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action in ws.forbidden_actions:
        return GateDecision(
            ok=False, code=GATE121,
            reason="create-branch forbidden by canonical forbidden_actions (reuse policy)",
            evidence={"forbidden": sorted(ws.forbidden_actions)},
        )
    # K2 (fail-closed): a create-branch request MUST carry a complete target.
    # A missing / None target is ambiguous and must BLOCK — the gate must never
    # infer "reuse the active branch" from an absent selector (that is fail-open).
    if req.target_branch is None:
        return GateDecision(
            ok=False, code=GATE121,
            reason="create-branch target required; missing target is ambiguous (K2 fail-closed)",
            evidence={"active_branch": ws.active_branch},
        )
    # Correction reuse: branch may be (re)used only when target == active branch.
    if ws.active_branch is not None:
        if req.target_branch != ws.active_branch:
            return GateDecision(
                ok=False, code=GATE121,
                reason="create-branch target differs from active branch (replacement not permitted, case 6)",
                evidence={"target": req.target_branch, "active": ws.active_branch},
            )
        return GateDecision(ok=True, code=GATE_OK,
                            reason="create-branch allowed (correction reuse of active branch, case 8)",
                            evidence={"active_branch": ws.active_branch})
    # Fresh task (no active branch yet): only the canonical branch is permitted,
    # and only exactly once. A canonical branch already created for this task is a
    # replacement and BLOCKs (GATE121). When no canonical branch is known, no
    # branch may be created (fail-closed).
    if ws.canonical_branch is None:
        return GateDecision(
            ok=False, code=GATE121,
            reason="fresh task has no canonical branch; cannot authorize branch creation (fail-closed)",
            evidence={"canonical_branch": None},
        )
    if req.target_branch != ws.canonical_branch:
        return GateDecision(
            ok=False, code=GATE121,
            reason="create-branch target is not the canonical branch (replacement not permitted)",
            evidence={"target": req.target_branch, "canonical": ws.canonical_branch},
        )
    if ws.canonical_branch in (ws.existing_branches or ()):
        return GateDecision(
            ok=False, code=GATE121,
            reason="canonical branch already exists for this task (replacement/duplicate not permitted, exactly-once)",
            evidence={"canonical": ws.canonical_branch,
                      "existing": list(ws.existing_branches or ())},
        )
    return GateDecision(ok=True, code=GATE_OK,
                        reason="fresh first branch ALLOW (exactly-once canonical branch)",
                        evidence={"canonical_branch": ws.canonical_branch})


def evaluate_create_pr(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action in ws.forbidden_actions:
        return GateDecision(
            ok=False, code=GATE122,
            reason="create-pr forbidden by canonical forbidden_actions (reuse policy)",
            evidence={"forbidden": sorted(ws.forbidden_actions)},
        )
    # K2 (fail-closed): a create-pr request MUST carry a complete target branch.
    # A missing / None target is ambiguous and must BLOCK — the gate must never
    # fall through to "reuse" from an absent selector (that is fail-open).
    if req.target_branch is None:
        return GateDecision(
            ok=False, code=GATE122,
            reason="create-pr target branch required; missing target is ambiguous (K2 fail-closed)",
            evidence={"active_branch": ws.active_branch},
        )
    # Correction reuse: PR must target the active branch (case 7/8).
    if ws.active_branch is not None:
        if req.target_branch != ws.active_branch:
            return GateDecision(
                ok=False, code=GATE122,
                reason="create-pr would target a different branch than the active one (replacement not permitted, case 7)",
                evidence={"pr": ws.active_pr, "target": req.target_branch,
                          "active": ws.active_branch},
            )
        return GateDecision(ok=True, code=GATE_OK,
                            reason="create-pr allowed (correction reuse of active branch, case 8)",
                            evidence={"pr": ws.active_pr, "active_branch": ws.active_branch})
    # Fresh task (no active branch yet): the first PR for the canonical branch is
    # ALLOWed exactly once. A second PR (open_prs_for_canonical > 0) is a
    # replacement and BLOCKs (GATE122). No canonical branch => fail-closed. The
    # canonical branch MUST already exist in live remote branch facts (C3): a PR
    # cannot be opened before its branch is created (branch absent => BLOCK).
    if ws.canonical_branch is None:
        return GateDecision(
            ok=False, code=GATE122,
            reason="fresh task has no canonical branch; cannot authorize PR creation (fail-closed)",
            evidence={"canonical_branch": None},
        )
    if not ws.canonical_branch_exists:
        return GateDecision(
            ok=False, code=GATE122,
            reason="canonical branch does not exist in live remote facts; "
                   "first PR BLOCK until branch is created (C3)",
            evidence={"canonical_branch": ws.canonical_branch,
                      "canonical_branch_exists": ws.canonical_branch_exists},
        )
    if req.target_branch != ws.canonical_branch:
        return GateDecision(
            ok=False, code=GATE122,
            reason="create-pr target is not the canonical branch (replacement not permitted)",
            evidence={"target": req.target_branch, "canonical": ws.canonical_branch},
        )
    if (ws.open_prs_for_canonical or 0) > 0:
        return GateDecision(
            ok=False, code=GATE122,
            reason="a PR already exists for the canonical branch (replacement/duplicate not permitted, exactly-once)",
            evidence={"canonical": ws.canonical_branch,
                      "open_prs": ws.open_prs_for_canonical},
        )
    return GateDecision(ok=True, code=GATE_OK,
                        reason="fresh first PR ALLOW (exactly-once canonical branch)",
                        evidence={"canonical_branch": ws.canonical_branch,
                                  "open_prs": ws.open_prs_for_canonical})


def evaluate_scope_mutation(ws: WorkState, req: ActionRequest) -> GateDecision:
    """F3: gate a proposed scope mutation against canonical In Scope / DoD.

    A new scope item is BLOCKed by default. It is allowed ONLY when it is a
    blocker AND the resolver verified a canonical causality evidence pointer
    (``blocker_causality_verified``). A same-WG unrelated addition is rejected
    by a negative oracle (GATE142). Caller free-text is NOT authorization.
    """
    if err := _fail_on_source_error(ws, req.action):
        return err
    # See dispatch-round: an empty whitelist does not forbid the action (K1).
    if ws.allowed_next_actions and req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE141,
            reason="scope-mutation not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    proposed = set(req.proposed_scope_ids)
    known = set(ws.in_scope_ids)
    dod = {ws.dod_identity} if ws.dod_identity else set()
    unrelated = proposed - known - dod
    if unrelated:
        # F3: a genuinely new blocker id is accepted ONLY via the verified
        # canonical causality pointer -- never via caller free-text.
        if req.mutation_is_blocker and ws.blocker_causality_verified:
            return GateDecision(
                ok=True, code=GATE_OK,
                reason="new blocker accepted via verified canonical causality pointer",
                evidence={"unrelated": sorted(unrelated),
                          "pointer": ws.blocker_causality_pointer},
            )
        return GateDecision(
            ok=False, code=GATE142,
            reason="scope mutation adds unrelated same-WG items (negative oracle)",
            evidence={"unrelated": sorted(unrelated), "in_scope": sorted(known),
                      "blocker_verified": ws.blocker_causality_verified},
        )
    # proposed items are all within canonical In Scope / DoD identity.
    if req.mutation_is_blocker and not ws.blocker_causality_verified:
        # a self-asserted blocker with no verified canonical evidence is rejected.
        return GateDecision(
            ok=False, code=GATE143,
            reason="new blocker scope mutation lacks verified canonical causality evidence",
            evidence={"proposed": sorted(proposed)},
        )
    return GateDecision(
        ok=True, code=GATE_OK, reason="scope-mutation allowed (within canonical In Scope/DoD)",
        evidence={"proposed": sorted(proposed)},
    )


def evaluate_convergence(ws: WorkState, req: ActionRequest) -> GateDecision:
    """R4 / F1: gate on the canonical Convergence Review record."""
    if err := _fail_on_source_error(ws, req.action):
        return err
    conv = ws.convergence
    if not conv.exists or not conv.decision:
        return GateDecision(
            ok=False, code=GATE131,
            reason="no canonical Convergence Review record (fail-closed)",
            evidence={"convergence": conv.as_dict() if hasattr(conv, "as_dict") else None},
        )
    if conv.decision != "continue":
        return GateDecision(
            ok=False, code=GATE132,
            reason=f"convergence decision is {conv.decision!r}, not 'continue'",
            evidence={"decision": conv.decision, "evidence": conv.evidence},
        )
    return GateDecision(
        ok=True, code=GATE_OK,
        reason="convergence review allows continuation",
        evidence={"decision": conv.decision, "evidence": conv.evidence,
                  "rounds_from_record": conv.rounds_from_record},
    )


def evaluate_enter_task(ws: WorkState, req: ActionRequest) -> GateDecision:
    """#2333 unified Workspace/Branch Entry Gate evaluator.

    Consumes mechanically collected ``WorkspaceFacts`` (never self-report) and
    the canonical task-branch binding from the resolver-produced WorkState.
    Fail-closed by construction: missing facts / collection errors BLOCK.
    """
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action in ws.forbidden_actions:
        return GateDecision(
            ok=False, code=GATE158,
            reason="enter-task forbidden by canonical forbidden_actions",
            evidence={"forbidden": sorted(ws.forbidden_actions)},
        )
    if req.workspace_facts_error:
        return GateDecision(
            ok=False, code=GATE151,
            reason="workspace fact collection failed; entry blocked (fail-closed)",
            evidence={"collection_error": req.workspace_facts_error},
        )
    # #2333 B1: competing-occupancy channels are mechanical production facts.
    # A read failure means the gate CANNOT prove the workspace is free of
    # another active task/PR -> fail closed (no exemption).
    if ws.occupancy_source_error:
        return GateDecision(
            ok=False, code=GATE151,
            reason="competing-occupancy facts unreadable; cannot prove the "
                   "workspace is free of another active task/PR (fail-closed)",
            evidence={"occupancy_source_error": ws.occupancy_source_error},
        )
    from agent_governance.workspace_entry import evaluate_workspace_entry

    # Canonical task-branch binding fallback chain, all resolver-verified
    # facts only (never self-report): explicit canonical_branch from the
    # GitHub resolver, else the machine-state bound active_branch, else the
    # explicit request target. A missing binding for a non-main checkout is
    # still GATE158 in the pure evaluator.
    canonical_binding = (
        ws.canonical_branch or ws.active_branch or req.target_branch)
    raw = evaluate_workspace_entry(
        getattr(req, "workspace_facts", None),
        phase=req.workspace_phase or "pre-write",
        mode=req.workspace_mode or "primary",
        canonical_branch=canonical_binding,
        isolation_reason=req.isolation_reason,
        # B1: production occupancy facts come from the resolver-produced
        # WorkState (live remote branch/PR channels), never caller injection.
        other_open_pr_head_branches=tuple(ws.foreign_open_pr_head_branches),
        other_active_task_branches=tuple(ws.foreign_task_branches),
    )
    return GateDecision(
        ok=bool(raw["ok"]), code=raw["code"], reason=raw["reason"],
        evidence=raw.get("evidence") or {},
    )


_EVALUATORS = {
    ACTION_DISPATCH_ROUND: evaluate_dispatch_round,
    ACTION_SWITCH_WORK: evaluate_switch_work,
    ACTION_CREATE_BRANCH: evaluate_create_branch,
    ACTION_CREATE_PR: evaluate_create_pr,
    ACTION_SCOPE_MUTATION: evaluate_scope_mutation,
    ACTION_ENTER_TASK: evaluate_enter_task,
}


def compute_request_fingerprint(req: ActionRequest) -> str:
    """Bind a receipt to the exact selector and mutation target request."""
    canon = {
        "action": req.action,
        "issue": req.issue,
        "pr": req.pr,
        "target_branch": req.target_branch,
        "target_work_goal": req.target_work_goal,
        "proposed_scope_ids": sorted(req.proposed_scope_ids),
        "mutation_is_blocker": req.mutation_is_blocker,
        # #2333: bind the entry receipt to its phase/mode selectors AND to the
        # deterministic fingerprint of the mechanically collected workspace
        # scene (B2). The raw facts object stays out (evidence, not identity);
        # its fingerprint IS freshness authority.
        "workspace_phase": req.workspace_phase,
        "workspace_mode": req.workspace_mode,
        "isolation_reason": req.isolation_reason,
        "workspace_facts_fingerprint": req.workspace_facts_fingerprint,
    }
    blob = json.dumps(canon, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    return "sha256:" + hashlib.sha256(blob.encode("utf-8")).hexdigest()[:24]


def resolve_runtime_gate(req: ActionRequest, ws: WorkState) -> GateReceipt:
    """Single shared entry point (consumed by the CLI and by R3/R4 wiring)."""
    evaluator = _EVALUATORS.get(req.action)
    if evaluator is None:
        decision = GateDecision(
            ok=False, code=GATE144,
            reason=f"unknown action: {req.action!r}",
            evidence={"known_actions": sorted(KNOWN_ACTIONS)},
        )
    else:
        decision = evaluator(ws, req)
    # #2297: bind the receipt to the canonical state fingerprint + active branch
    # so a mutation boundary can reject stale / replayed / hand-crafted receipts.
    fingerprint = compute_state_fingerprint(ws)
    return GateReceipt(
        action=req.action, decision=decision, work_state=ws,
        state_fingerprint=fingerprint, active_branch=ws.active_branch,
        request_fingerprint=compute_request_fingerprint(req),
        work_goal_id=ws.work_goal_id, issue=ws.issue, pr=ws.pr,
        head_sha=ws.head_sha,
        workspace_facts_fingerprint=getattr(req, "workspace_facts_fingerprint", None),
    )


def require_gate_receipt(
    receipt: GateReceipt | None, *, context: str = "", current: WorkState | None = None,
    request: ActionRequest | None = None,
    current_workspace_facts: Any = None,
    current_workspace_binding: str | None = None,
) -> GateReceipt:
    """F4 shared pre-check: fail closed when no valid ALLOW receipt is present.

    Adapter/projection/relay/Preflight callers invoke this before accepting or
    progressing a mutation. A None receipt or a BLOCK decision raises
    ``RuntimeGateBlocked`` so the caller cannot silently proceed.

    #2297 (Trusted Receipt freshness): when the caller also supplies the
    ``current`` WorkState it intends to mutate, the receipt must be bound to the
    SAME canonical state (``state_fingerprint`` + ``active_branch``). A stale or
    mismatched receipt — e.g. a hand-crafted ``GateReceipt(ok=True)`` whose
    fingerprint does not match the live canonical state — fails closed. The
    mutation boundary ALWAYS re-derives the fingerprint from ``current``; a
    caller-supplied receipt can never widen authorization.

    #2333 B2 (workspace-scene freshness): ``enter-task``/write callers may pass
    ``current_workspace_facts`` (freshly re-collected ``WorkspaceFacts``) plus
    the canonical binding; the receipt's ``workspace_facts_fingerprint`` must
    match the re-derived scene fingerprint. An ALLOW receipt does NOT survive a
    branch switch, new dirty file, base movement, HEAD advance, or rebinding.
    """
    if receipt is None:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE144,
                         reason=f"missing runtime gate receipt ({context})"),
            context=context,
        )
    if not receipt.ok:
        raise RuntimeGateBlocked(receipt.decision, context=context)
    if current is not None:
        cur_fp = compute_state_fingerprint(current)
        expected_request_fp = compute_request_fingerprint(request) if request is not None else None
        mismatches = {
            "state_fingerprint": (receipt.state_fingerprint, cur_fp),
            "active_branch": (receipt.active_branch, current.active_branch),
            "work_goal_id": (receipt.work_goal_id, current.work_goal_id),
            "issue": (receipt.issue, current.issue),
            "pr": (receipt.pr, current.pr),
            "head_sha": (receipt.head_sha, current.head_sha),
        }
        if request is not None:
            mismatches["action"] = (receipt.action, request.action)
            mismatches["request_fingerprint"] = (
                receipt.request_fingerprint, expected_request_fp)
        unequal = {key: values for key, values in mismatches.items()
                   if values[0] != values[1]}
        if unequal:
            raise RuntimeGateBlocked(
                GateDecision(
                    ok=False, code=GATE145,
                    reason="stale, incomplete, or mismatched Trusted Receipt binding "
                           f"({context})",
                    evidence={"mismatches": unequal},
                ),
                context=context,
            )
    if current_workspace_facts is not None:
        from agent_governance.workspace_entry import (
            compute_workspace_facts_fingerprint,
        )
        scene_fp = compute_workspace_facts_fingerprint(
            current_workspace_facts, canonical_binding=current_workspace_binding)
        if receipt.workspace_facts_fingerprint != scene_fp:
            raise RuntimeGateBlocked(
                GateDecision(
                    ok=False, code=GATE145,
                    reason="stale workspace scene: the ALLOW receipt was issued "
                           "for a different mechanical workspace state "
                           f"({context}); re-collect and re-evaluate before write",
                    evidence={
                        "receipt_scene": receipt.workspace_facts_fingerprint,
                        "current_scene": scene_fp,
                    },
                ),
                context=context,
            )
    return receipt


class RuntimeGateBlocked(Exception):
    """Raised by F4 wiring when a mutation/progression lacks a valid ALLOW receipt."""

    def __init__(self, decision: GateDecision, *, context: str = "") -> None:
        self.decision = decision
        self.context = context
        super().__init__(f"[{decision.code}] {decision.reason} ({context})")


# ---------------------------------------------------------------------------
# #2297: Canonical machine-state v1 + deterministic fingerprint + authority.
# ---------------------------------------------------------------------------
# Trust boundary (recorded, NOT a code defect): all Agents and the Coordinator
# in this repo currently share ONE GitHub credential. True cross-identity
# cryptographic anti-forgery would require an external GitHub App / separate
# identity / signed commit trail — out of scope for #2297. The machine-state
# record therefore proves STRUCTURE + FRESHNESS + SINGLE-PROCESS re-evaluation:
# the same executing process can never authorize a mutation by forging a Python
# receipt, because every mutation boundary re-derives canonical state from the
# resolver and rejects any receipt whose fingerprint/branch does not match. We do
# NOT introduce HMAC / repo-internal secret / self-signed schemes to fake it.
_TRUST_BOUNDARY_NOTE = (
    "single GitHub credential: cross-identity crypto-forgery not addressed here; "
    "mitigated by mandatory mutation-boundary re-evaluation + freshness binding"
)


def compute_state_fingerprint(ws: WorkState) -> str:
    """Deterministic fingerprint of the canonical Work State (#2297).

    Stable across runs for the same canonical facts; changes whenever any
    authoritative field changes (so a stale receipt is detectable). Free-form
    Markdown is intentionally excluded — only structured machine fields count.
    """
    canon = {
        "schema_version": ws.schema_version,
        "work_goal_id": ws.work_goal_id,
        "issue": ws.issue,
        "pr": ws.pr,
        "status": ws.status,
        "active_branch": ws.active_branch,
        "active_pr": ws.active_pr,
        "current_round": ws.current_round,
        "max_rounds": ws.max_rounds,
        "allowed_next_actions": sorted(ws.allowed_next_actions),
        "forbidden_actions": sorted(ws.forbidden_actions),
        "in_scope_ids": sorted(ws.in_scope_ids),
        "dod_identity": ws.dod_identity,
        "convergence": ws.convergence.as_dict() if hasattr(ws.convergence, "as_dict") else None,
        "blocker_causality_verified": ws.blocker_causality_verified,
        "blocker_causality_pointer": ws.blocker_causality_pointer,
        # #2333 B1: occupancy facts participate in state freshness so an
        # ALLOW receipt cannot outlive a competing PR/task appearing.
        "foreign_open_pr_head_branches": sorted(ws.foreign_open_pr_head_branches),
        "foreign_task_branches": sorted(ws.foreign_task_branches),
        "occupancy_source_error": ws.occupancy_source_error,
        "source_errors": list(ws.source_errors),
        "route": ws.route,
        "head_sha": ws.head_sha,
        "scope_identity": ws.scope_identity,
        "machine_authority_verified": ws.machine_authority_verified,
    }
    blob = json.dumps(canon, ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    return "sha256:" + hashlib.sha256(blob.encode("utf-8")).hexdigest()[:24]


@dataclass(frozen=True)
class MachineStateRecord:
    """Structured, strictly-parsed canonical Work State record (#2297).

    Carried inside Issue/PR bodies as a fenced block led by
    ``<!-- machine-state/v1 -->``. Free-form Markdown is only human-readable
    context and MUST NOT override this record. A missing / malformed / version-
    mismatched / duplicated-conflicting record fails closed (stable GATE code).
    """

    schema_version: str
    work_goal_id: str | None
    carrier_issue: int | None
    route: str | None
    status: str | None
    current_round: int | None
    max_rounds: int | None
    active_branch: str | None
    active_pr: int | None
    head_sha: str | None
    scope_identity: str | None
    dod_identity: str | None
    convergence_decision: str | None
    allowed_actions: frozenset[str] = field(default_factory=frozenset)
    forbidden_actions: frozenset[str] = field(default_factory=frozenset)
    source_errors: tuple[str, ...] = ()

    def as_dict(self) -> dict[str, Any]:
        return {
            "schema_version": self.schema_version,
            "work_goal_id": self.work_goal_id,
            "carrier_issue": self.carrier_issue,
            "route": self.route,
            "status": self.status,
            "current_round": self.current_round,
            "max_rounds": self.max_rounds,
            "active_branch": self.active_branch,
            "active_pr": self.active_pr,
            "head_sha": self.head_sha,
            "scope_identity": self.scope_identity,
            "dod_identity": self.dod_identity,
            "convergence_decision": self.convergence_decision,
            "allowed_actions": sorted(self.allowed_actions),
            "forbidden_actions": sorted(self.forbidden_actions),
            "source_errors": list(self.source_errors),
        }


_MSR_RE = re.compile(
    r"<!--\s*machine-state/v1\s*-->.*?```(?:json)?\s*(.*?)```",
    re.DOTALL,
)
_REQUIRED_MSR_KEYS = (
    "schema_version", "work_goal_id", "carrier_issue", "route", "status",
    "current_round", "max_rounds", "active_branch", "active_pr", "head_sha",
    "scope_identity", "dod_identity", "convergence_decision",
    "allowed_actions", "forbidden_actions",
)


def parse_machine_state_record(text: str) -> MachineStateRecord | None:
    """Parse the first canonical machine-state/v1 block from text.

    Returns None when no valid structured record is present (free-form Markdown
    alone is NOT a machine record). Raises ``RuntimeGateBlocked`` (stable
    GATE146) on a malformed / version-mismatched / schema-invalid record so the
    caller fails closed rather than silently falling back to Markdown guessing.
    """
    if not text:
        return None
    matches = _MSR_RE.findall(text)
    marker_count = len(re.findall(r"<!--\s*machine-state/v1\s*-->", text))
    if marker_count == 0:
        return None
    if marker_count != 1 or len(matches) != 1:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason="canonical carrier must contain exactly one complete "
                                "machine-state/v1 record"),
            context="parse_machine_state_record",
        )
    try:
        data = json.loads(matches[0])
    except json.JSONDecodeError as exc:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason=f"machine-state record JSON invalid: {exc}"),
            context="parse_machine_state_record",
        )
    if not isinstance(data, dict):
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason="machine-state record must be a JSON object"),
            context="parse_machine_state_record",
        )
    if data.get("schema_version") != MACHINE_STATE_SCHEMA_VERSION:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason=f"machine-state schema_version must be "
                                f"{MACHINE_STATE_SCHEMA_VERSION!r}, got "
                                f"{data.get('schema_version')!r}"),
            context="parse_machine_state_record",
        )
    missing = [k for k in _REQUIRED_MSR_KEYS if k not in data]
    if missing:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason=f"machine-state record missing keys: {missing}"),
            context="parse_machine_state_record",
        )
    if not isinstance(data.get("carrier_issue"), int) or isinstance(data.get("carrier_issue"), bool):
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146, reason="carrier_issue must be an integer"),
            context="parse_machine_state_record",
        )
    for key in ("work_goal_id", "route", "status", "active_branch",
                "scope_identity", "dod_identity"):
        if not isinstance(data.get(key), str) or not data[key]:
            raise RuntimeGateBlocked(
                GateDecision(ok=False, code=GATE146,
                             reason=f"machine-state {key} must be non-empty text"),
                context="parse_machine_state_record",
            )
    if data.get("head_sha") is not None and not isinstance(data.get("head_sha"), str):
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason="machine-state head_sha must be text or null"),
            context="parse_machine_state_record",
        )
    for key in ("current_round", "max_rounds"):
        if not isinstance(data.get(key), int) or isinstance(data.get(key), bool):
            raise RuntimeGateBlocked(
                GateDecision(ok=False, code=GATE146,
                             reason=f"machine-state {key} must be an integer"),
                context="parse_machine_state_record",
            )
    for key in ("allowed_actions", "forbidden_actions"):
        value = data.get(key)
        if (not isinstance(value, list) or
                any(not isinstance(action, str) or action not in KNOWN_ACTIONS for action in value)):
            raise RuntimeGateBlocked(
                GateDecision(ok=False, code=GATE146,
                             reason=f"machine-state {key} contains an illegal action"),
                context="parse_machine_state_record",
            )
    return MachineStateRecord(
        schema_version=data["schema_version"],
        work_goal_id=data.get("work_goal_id"),
        carrier_issue=data.get("carrier_issue"),
        route=data.get("route"),
        status=data.get("status"),
        current_round=data.get("current_round"),
        max_rounds=data.get("max_rounds"),
        active_branch=data.get("active_branch"),
        active_pr=data.get("active_pr"),
        head_sha=data.get("head_sha"),
        scope_identity=data.get("scope_identity"),
        dod_identity=data.get("dod_identity"),
        convergence_decision=data.get("convergence_decision"),
        allowed_actions=frozenset(data.get("allowed_actions", []) or []),
        forbidden_actions=frozenset(data.get("forbidden_actions", []) or []),
    )


def _latest_machine_state_record(carriers: Sequence[str]) -> MachineStateRecord | None:
    """Return the record from the latest eligible canonical carrier.

    GitHub supplies carriers in deterministic timeline order. A carrier without
    the v1 marker is human-only context. A marked carrier must contain exactly
    one valid record; malformed or duplicate records fail closed instead of
    falling back to an older Markdown-derived state.
    """
    for carrier in reversed(list(carriers)):
        if re.search(r"<!--\s*machine-state/v1\s*-->", carrier or ""):
            return parse_machine_state_record(carrier)
    return None


def serialize_machine_state_record(rec: MachineStateRecord) -> str:
    """Render a machine-state/v1 block (to be embedded in Issue/PR bodies)."""
    return (
        f"{_MACHINE_STATE_MARKER}\n```json\n"
        + json.dumps(rec.as_dict(), ensure_ascii=False, indent=2)
        + "\n```\n"
    )


def verify_machine_state_authority(
    text: str, *, expect_work_goal_id: str | None = None
) -> MachineStateRecord:
    """Authority gate for a machine-state record (#2297 case 4/5).

    A canonical machine record is REQUIRED for any mutation authorization. Free-
    form Coordinator/Convergence Markdown WITHOUT a valid machine record is NOT
    authority (case 5). Missing/illegal/conflicting record fails closed.
    """
    rec = parse_machine_state_record(text)
    if rec is None:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason="no canonical machine-state/v1 record present; "
                                "free-form Markdown is not authority"),
            context="verify_machine_state_authority",
        )
    if expect_work_goal_id is not None and rec.work_goal_id != expect_work_goal_id:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE146,
                         reason="machine-state work_goal_id mismatch",
                         evidence={"record": rec.work_goal_id,
                                   "expected": expect_work_goal_id}),
            context="verify_machine_state_authority",
        )
    return rec


# ---------------------------------------------------------------------------
# AI-L4-LEGACY-BOOTSTRAP-01 (#2318): explicit legacy active-work bootstrap.
# ---------------------------------------------------------------------------
# A pre-#2297 in-flight Issue (one created before the machine-state/v1 rollout)
# carries NO canonical machine-state record in its timeline. The normal Runtime
# Action Gate correctly keeps GATE146 fail-closed for such an Issue — there is
# NEVER an implicit Markdown fallback. This explicit bootstrap channel builds a
# strict machine-state/v1 *candidate* ONLY from mechanically verifiable
# GitHub/git/existing-Authority facts, so a Coordinator can review and land it.
#
# Rules (hard) — Round 2 / Review 5036018815 (B1..B4):
#   * B1 — Rollout provenance cutoff: only an Issue CREATED strictly before the
#     machine-state/v1 rollout (AI-L4-AUTHORITY-RECEIPT-01, #2297) is eligible.
#     A post-rollout Issue that is merely missing its record is a defect, not a
#     legacy candidate, and BLOCKs. No caller `legacy=true` self-report.
#   * Eligibility also requires NO machine-state/v1 record already present — a
#     new task that already carries a record is NOT eligible (B1 continuation).
#   * B2 — PR selector binds live PR facts: when `pr` is given, candidate
#     active_pr / active_branch / head_sha MUST come from the live
#     repos/.../pulls/{pr} head.ref + head.sha; a parsed branch that differs
#     from the live PR head BLOCKs. head_sha is NEVER the bootstrap workspace
#     `git HEAD`; without a PR it comes from the remote branch head (ls-remote)
#     or stays null — no guessing.
#   * B3 — Strict legacy authority: only a comment carrying a canonical
#     Coordinator/Owner record marker may feed machine fields; ordinary Agent
#     reports / free prose are evidence only and can never override. Every
#     field must resolve to a SINGLE distinct candidate value across authority
#     sources; a conflict BLOCKs (no last-wins).
#   * B4 — No guessing: status is NOT derived from Issue=open; missing action
#     policy is NOT turned into a permissive empty set. status / allowed_actions
#     / forbidden_actions must be uniquely resolved by Authority or BLOCK.
#   * Free-form Markdown cannot override machine facts; no caller-supplied field
#     value is accepted (only the issue/pr selectors are taken from the caller).
#   * The candidate uses the SAME MachineStateRecord/parser/schema as the normal
#     path (no second schema) and is round-trip validated.
#   * This function NEVER writes to GitHub. It returns a candidate for review.


# B1: the machine-state/v1 rollout became live when #2297 (AI-L4-AUTHORITY-
# RECEIPT-01) was closed. Any Issue created at/after this instant is a
# post-rollout task; a missing record there is a defect and is NOT bootstrappable.
MACHINE_STATE_ROLLOUT_TIMESTAMP = "2026-08-26T08:03:48Z"  # #2297 closed_at
_ROLLOUT_CUTOFF_DT = datetime.fromisoformat(
    MACHINE_STATE_ROLLOUT_TIMESTAMP.replace("Z", "+00:00"))


# B3: a legacy migration may only consume fields from a canonical Coordinator/
# Owner record comment. This marker line mechanically identifies such a record.
# Ordinary Agent reports / free prose (no marker) are evidence only.
# Precise canonical legacy-migration AUTHORITY record kinds (B2-PROD / Review
# 5036464740). Only an EXPLICIT, anchored record-kind marker qualifies as
# machine authority. Ordinary prose that merely *mentions* Coordinator / Owner
# / legacy MUST NOT become authority. The marker must appear at a line start
# (optionally as a markdown heading), matched as a whole canonical kind token
# — not as a free-text substring buried in narrative.
_LEGACY_AUTHORITY_MARKER_RE = re.compile(
    r"(?im)^\s*(?:#{1,6}\s*)?"
    r"(?:legacy[-_ ]migration[-_ ]authority"
    r"|canonical[-_ ]legacy[-_ ]record"
    r"|coordinator[-_ ]record"
    r"|owner[-_ ]authorized[-_ ]bootstrap[-_ ]record)\b",
)
# B3 sentinel marking a field with two DISTINCT Authority candidate values.
_CONFLICT = object()


def _parse_iso_datetime(text: Any) -> datetime | None:
    if not isinstance(text, str) or not text:
        return None
    try:
        return datetime.fromisoformat(text.replace("Z", "+00:00"))
    except ValueError:
        return None


def _collect_legacy_authority(comments: Sequence[Any]) -> tuple[dict[str, Any], tuple[str, ...]]:
    """Strict legacy migration authority resolution (B3, no last-wins).

    Only comments carrying the canonical Coordinator/Owner record marker
    contribute machine fields. For every field, if two eligible records disagree,
    the field is a CONFLICT and the bootstrap must BLOCK — a later free comment
    can never silently override an earlier Authority. Returns
    ``(merged_unique_facts, conflict_fields)``.
    """
    merged: dict[str, Any] = {}
    for c in comments or ():
        # Accept either a GitHub comment dict ({"body": ...}) or a bare string
        # body. The bootstrap passes the parsed string list; callers with raw
        # payloads pass dicts. Both must resolve (see #2321/#2324 H4: no-PR
        # authority binding must be reachable).
        if isinstance(c, dict):
            body = c.get("body", "")
        elif isinstance(c, str):
            body = c
        else:
            body = ""
        if not isinstance(body, str) or not _LEGACY_AUTHORITY_MARKER_RE.search(body):
            continue
        facts = _parse_coordinator_comment(body)
        for key, value in facts.items():
            if key not in merged:
                merged[key] = value
            elif merged[key] != value:
                # distinct conflicting value: mark unresolvable (never last-wins)
                merged[key] = _CONFLICT  # noqa: F821  (defined below)
    conflicts = sorted(
        key for key, value in merged.items() if value is _CONFLICT)
    return ({k: v for k, v in merged.items() if v is not _CONFLICT}, tuple(conflicts))


# B3 (Round 2/2, Review 5036367328) + #2321/#2324 H1: a canonical, explicitly
# labeled `Max Rounds:` field is an exact machine fact already present in
# GitHub comments (e.g. #2291 comment 5421111596 records "Max Rounds: 5").
#
# #2321 H1 (post-merge correction): the label MUST be read ONLY from marker
# lines (a line beginning with the `Max Rounds：` marker) inside a STRICT legacy
# Authority comment. Non-marker free comments MUST NOT be able to set
# machine-state `max_rounds`. The previous implementation scanned the entire
# body of *every* comment with a loose regex (no marker requirement), letting a
# stray "Max Rounds: 9" inside any free comment influence `max_rounds`. We now
# require the canonical Authority marker and constrain the scan to marker lines
# only. `current_round` / `work_goal_id` / `dod_identity` remain marker/body-bound
# and are NEVER inferred from labels. Conflicts across marker lines still BLOCK
# via `_req` (fail-closed).
_MAX_ROUNDS_MARKER = "Max Rounds："
_MAX_ROUNDS_LABEL_RE = re.compile(r"\*{0,2}(\d+)\*{0,2}\s*$")


def _collect_max_rounds_labels(comments: Sequence[Any]) -> list[int]:
    """Harvest explicit `Max Rounds:` values from STRICT legacy Authority comments only.

    #2321/#2324 H1 (post-merge correction): a non-Authority comment must NOT
    become machine authority. `max_rounds` is accepted ONLY when the comment is
    a strict allowed legacy Authority record (it carries the canonical Authority
    marker). An ordinary `Round 2/3` comment containing `Max Rounds：5` is
    ignored. Missing/conflicting values remain GATE147 (handled by `_req`).
    """
    out: list[int] = []
    for c in comments or ():
        if isinstance(c, dict):
            body = c.get("body", "")
        elif isinstance(c, str):
            body = c
        else:
            body = ""
        if not isinstance(body, str):
            continue
        # Strict Authority gate: the comment must be a recognized legacy Authority
        # record, otherwise it cannot contribute machine-state facts.
        if not _LEGACY_AUTHORITY_MARKER_RE.search(body):
            continue
        for line in body.splitlines():
            stripped = line.strip()
            if not stripped.startswith(_MAX_ROUNDS_MARKER):
                continue
            m = _MAX_ROUNDS_LABEL_RE.search(stripped)
            if m:
                out.append(int(m.group(1)))
            break
    return out


@dataclass(frozen=True)
class LegacyBootstrapResult:
    """Deterministic outcome of a legacy machine-state bootstrap (#2318)."""

    ok: bool
    block_code: str | None = None
    diagnostics: tuple[str, ...] = ()
    unresolved_fields: tuple[str, ...] = ()
    candidate: MachineStateRecord | None = None
    candidate_text: str | None = None

    def as_dict(self) -> dict[str, Any]:
        return {
            "ok": self.ok,
            "block_code": self.block_code,
            "diagnostics": list(self.diagnostics),
            "unresolved_fields": list(self.unresolved_fields),
            "candidate": self.candidate.as_dict() if self.candidate is not None else None,
            "candidate_text": self.candidate_text,
        }


def bootstrap_legacy_machine_state(
    issue: int | None = None,
    pr: int | None = None,
    *,
    gh_cmd: Callable[[Sequence[str]], tuple[int, str, str]] | None = None,
    git_cmd: Callable[[Sequence[str]], tuple[int, str, str]] | None = None,
    repo: str | None = None,
) -> LegacyBootstrapResult:
    """Explicit, fail-closed legacy active-work bootstrap (#2318).

    Builds a machine-state/v1 *candidate* for a pre-#2297 Issue that has no
    machine-state record, using only the canonical GitHub + local git facts the
    normal resolver already consumes. Fields that cannot be uniquely resolved
    BLOCK (GATE147) with a stable unresolved-field list. This is a read-only
    candidate generator — it never writes to GitHub and never authorizes a
    mutation; the Coordinator reviews and (separately) lands the record.
    """
    gh = gh_cmd if gh_cmd is not None else lambda c: _safe_run(c)
    git = git_cmd if git_cmd is not None else lambda c: _safe_run(c)
    # #2687 R2: identity resolves from the single governance profile.
    repo = repository_profile.resolve_profile(repository=repo).repository

    def _gh_json_local(*cmd: str) -> tuple[Any | None, str | None]:
        """Local gh JSON read sharing the production pagination aggregation."""
        rc, out, err = gh(["gh", "api", *cmd])
        if rc != 0:
            return None, (err or "gh failed").strip() or "gh non-zero exit"
        try:
            return _parse_paginated_json(out), None
        except json.JSONDecodeError as exc:
            return None, f"gh JSON invalid: {exc}"

    if issue is None:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE147,
            diagnostics=("bootstrap requires an --issue selector",),
            unresolved_fields=("carrier_issue",),
        )

    # --- 1. Read the canonical Issue timeline (body + comments). -------------
    data, err = _gh_json_local(f"repos/{repo}/issues/{issue}")
    if err is not None or not isinstance(data, dict):
        return LegacyBootstrapResult(
            ok=False, block_code=GATE146,
            diagnostics=(f"issue read failed: {err or 'not a dict'}",),
            unresolved_fields=("issue",),
        )
    if data.get("state") != "open":
        return LegacyBootstrapResult(
            ok=False, block_code=GATE147,
            diagnostics=(f"issue {issue} is not active (state={data.get('state')!r}); "
                         "legacy bootstrap only targets active work",),
            unresolved_fields=("status",),
        )
    issue_body = data.get("body") if isinstance(data.get("body"), str) else ""
    cdata, cerr = _gh_json_local(
        f"repos/{repo}/issues/{issue}/comments", "--paginate")
    if cerr is not None:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE146,
            diagnostics=(f"issue comments read failed: {cerr}",),
            unresolved_fields=("issue_comments",),
        )
    comments: list[str] = []
    if isinstance(cdata, list):
        comments = [c.get("body", "") for c in cdata if isinstance(c, dict)]

    # --- 2. Legacy eligibility: the timeline must have NO machine-state/v1. ---
    # If a record already exists, this is NOT a legacy task (new tasks carry a
    # record from creation) and must not be re-bootstrapped.
    try:
        existing = _latest_machine_state_record([issue_body or "", *comments])
    except RuntimeGateBlocked as exc:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE146,
            diagnostics=(f"existing machine-state record is malformed/conflicting: "
                         f"{exc.decision.reason}",),
            unresolved_fields=("machine_state",),
        )
    if existing is not None:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE147,
            diagnostics=("issue already carries a machine-state/v1 record; "
                         "not a legacy bootstrap candidate (new tasks do not "
                         "auto-enter this channel)",),
            unresolved_fields=(),
        )

    # --- 3. Strict legacy Authority (B3/B4) — no last-wins, no guessing. ----
    # The body is parsed with the existing canonical parser (candidate route /
    # prose In Scope are no longer promoted). Comments contribute machine fields
    # ONLY when they carry the canonical Coordinator/Owner record marker; an
    # ordinary Agent report / free prose is evidence only. Every field must
    # resolve to a SINGLE distinct value across all Authority sources; a
    # conflict or a missing value BLOCKs (GATE147).
    body_facts = _parse_body_facts(issue_body or "")
    # #2321/#2324 H4: canonical Authority MUST be harvested from the *parsed
    # comment bodies* (string list), not the raw GitHub payload (dict list).
    # Passing the raw dict list made `_collect_legacy_authority` skip every
    # comment, so the no-PR active_branch could never resolve and the head_sha
    # verification below was dead code.
    coord, conflicts = _collect_legacy_authority(comments)
    unresolved: list[str] = []

    def _req(label: str, values: list[Any]) -> Any:
        """Resolve a scalar field to its single distinct Authority value."""
        distinct = {v for v in values if v is not None}
        if len(distinct) > 1:
            unresolved.append(f"{label}:conflict")
            return None
        if not distinct:
            unresolved.append(label)
            return None
        return next(iter(distinct))

    def _req_set(label: str, values: list[Any]) -> frozenset[str]:
        """Resolve an action-policy set to its single distinct Authority value."""
        distinct = {frozenset(v) for v in values if v is not None}
        if len(distinct) > 1:
            unresolved.append(f"{label}:conflict")
            return frozenset()
        if not distinct:
            # B4: a missing action policy must NOT become a permissive empty set.
            unresolved.append(label)
            return frozenset()
        return next(iter(distinct))

    # B1 provenance cutoff: the Issue MUST have been created strictly before the
    # machine-state/v1 rollout (#2297). A post-rollout missing-record issue is a
    # defect, not a legacy candidate.
    created_dt = _parse_iso_datetime(data.get("created_at"))
    if created_dt is None:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE147,
            diagnostics=("issue created_at unreadable; cannot verify pre-#2297 "
                         "rollout provenance (fail-closed)",),
            unresolved_fields=("created_at",),
        )
    if created_dt >= _ROLLOUT_CUTOFF_DT:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE147,
            diagnostics=(f"issue {issue} created at/after the machine-state/v1 "
                         f"rollout ({MACHINE_STATE_ROLLOUT_TIMESTAMP}, #2297); "
                         "a missing record here is a post-rollout defect, NOT a "
                         "legacy bootstrap candidate (fail-closed)",),
            unresolved_fields=("status",),
        )
    if conflicts:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE147,
            diagnostics=(f"legacy Authority has conflicting values for: "
                         f"{', '.join(conflicts)}; no last-wins override",),
            unresolved_fields=tuple(conflicts),
        )

    # Scalar machine fields (each must resolve to exactly one Authority value).
    work_goal_id = _req("work_goal_id",
                        [body_facts.get("work_goal_id"), coord.get("work_goal_id")])
    route = _req("route", [body_facts.get("route"), coord.get("route")])
    # B4: status must be uniquely determined by Authority; NEVER guessed from
    # Issue=open.
    status = _req("status", [body_facts.get("status"), coord.get("status")])
    current_round = _req("current_round",
                         [body_facts.get("current_round"), coord.get("current_round")])
    max_rounds = _req("max_rounds",
                      [body_facts.get("max_rounds"), coord.get("max_rounds"),
                       *_collect_max_rounds_labels(comments)])
    # scope_identity comes from an explicit stable identity only; prose
    # `In Scope` is never promoted (B3).
    scope_identity = _req("scope_identity",
                          [body_facts.get("scope_identity"), coord.get("scope_identity")])
    dod_identity = _req("dod_identity",
                        [body_facts.get("dod_identity"), coord.get("dod_identity")])

    # B4: action policy must be uniquely resolved; missing policy BLOCKs.
    allowed = _req_set("allowed_actions",
                       [body_facts.get("allowed_next_actions"),
                        coord.get("allowed_next_actions")])
    forbidden = _req_set("forbidden_actions",
                         [body_facts.get("forbidden_actions"),
                          coord.get("forbidden_actions")])

    # B2-PROD: active_branch is NOT resolved from Authority prose up-front; it
    # is bound to the live canonical PR (active_pr + head_sha) below. A bare
    # authority branch is only a fallback and must never leave a STALE
    # `unresolved` flag once PR facts fill it.
    authority_branch = body_facts.get("active_branch") or coord.get("active_branch")

    # Optional / nullable field: convergence decision.
    convergence = body_facts.get("convergence") or coord.get("convergence")
    conv_decision = convergence.decision if (
        hasattr(convergence, "decision") and convergence.decision) else None

    # --- 4. B2: PR selector binds LIVE PR facts (number / head.ref / head.sha). ---
    # head_sha is NEVER the bootstrap workspace `git HEAD`. With a `pr` selector
    # the candidate binds active_pr/active_branch/head_sha to the live PR; a
    # parsed branch that differs from the live PR head BLOCKs. Without a `pr`,
    # head_sha comes from the remote branch head (ls-remote) or stays null.
    active_pr: int | None = None
    head_sha: str | None = None
    if pr is not None:
        pdata, perr = _gh_json_local(f"repos/{repo}/pulls/{pr}")
        if perr is not None or not isinstance(pdata, dict):
            return LegacyBootstrapResult(
                ok=False, block_code=GATE146,
                diagnostics=(f"pr read failed: {perr or 'not a dict'}",),
                unresolved_fields=("pr",),
            )
        phead = pdata.get("head") if isinstance(pdata.get("head"), dict) else {}
        head_ref = phead.get("ref")
        head_sha_live = phead.get("sha")
        # B2-PROD: live PR facts must be a VALID canonical PR: OPEN (not
        # merged/closed), with a readable base, and unambiguously targeting the
        # bootstrap Issue. Any OPEN/base/canonical mismatch BLOCKS.
        pstate = pdata.get("state")
        pbase = pdata.get("base") if isinstance(pdata.get("base"), dict) else {}
        pbase_ref = pbase.get("ref")
        ptitle = pdata.get("title") or ""
        pbody = pdata.get("body") or ""
        # #2321/#2324 H3 (post-merge correction): the canonical-binding check MUST
        # be a STRICT exact match on mechanically provable real GitHub facts, NOT a
        # loose substring scan or a synthetic REST field. A real `pulls/{pr}`
        # object exposes its own `number`; the canonical task/closing relation is
        # the PR body's explicit `closes`/`fixes`/`resolves #<issue>` keyword
        # (word-boundary, so `#231` cannot match `#2318`). When strict Authority
        # already declares `active_pr`, it MUST exactly equal `pr`.
        #   (a) PR `number` (real fact) === `pr`;
        #   (b) canonical closing reference `closes|fixes|resolves #<issue>` present
        #       (word-boundary) in the PR body/title; and
        #   (c) PR OPEN with a readable base; and
        #   (d) if strict Authority declares `active_pr`, it must EXACTLY equal `pr`.
        # All must hold; any mismatch BLOCKS (fail-closed).
        _pr_number = pdata.get("number")
        _closing_re = re.compile(
            rf"(?<![\w#])(?:closes|fixes|resolves)\s+#{issue}(?![\w])", re.IGNORECASE)
        _closes_issue = bool(_closing_re.search(ptitle) or _closing_re.search(pbody))
        _strict_active_pr = coord.get("active_pr") or body_facts.get("active_pr")
        canonical_ok = (
            isinstance(pstate, str) and pstate.lower() == "open"
            and isinstance(pbase_ref, str) and bool(pbase_ref)
            and isinstance(_pr_number, int) and _pr_number == pr
            and _closes_issue
            and (_strict_active_pr is None or _strict_active_pr == pr)
        )
        if not canonical_ok:
            return LegacyBootstrapResult(
                ok=False, block_code=GATE147,
                diagnostics=(
                    f"pr {pr} is not a valid canonical OPEN PR for issue #{issue} "
                    f"(state={pstate!r}, base={pbase_ref!r}); cannot bind "
                    "candidate (fail-closed)",),
                unresolved_fields=("active_pr", "active_branch", "head_sha"),
            )
        if not isinstance(head_ref, str) or not head_ref or \
                not isinstance(head_sha_live, str) or not head_sha_live:
            return LegacyBootstrapResult(
                ok=False, block_code=GATE147,
                diagnostics=(f"pr {pr} live head.ref/head.sha unreadable; "
                             "cannot bind candidate (fail-closed)",),
                unresolved_fields=("pr_head", "active_branch", "head_sha"),
            )
        # B2-PROD: authority_branch (if any) MUST agree with the live PR head.ref.
        if authority_branch is not None and authority_branch != head_ref:
            return LegacyBootstrapResult(
                ok=False, block_code=GATE147,
                diagnostics=(f"parsed active_branch {authority_branch!r} differs "
                             f"from live PR {pr} head.ref {head_ref!r} "
                             "(fail-closed)",),
                unresolved_fields=("active_branch",),
            )
        active_branch = head_ref
        active_pr = pr
        head_sha = head_sha_live
    else:
        active_pr = coord.get("active_pr") or body_facts.get("active_pr")
        if authority_branch is None:
            unresolved.append("active_branch")
        else:
            active_branch = authority_branch
            # #2321/#2324 H4 (post-merge correction): frozen OR proof for the
            # canonical head identity.
            #   1. valid remote `refs/heads/<active_branch>` SHA => proven (PASS);
            #   2. ELSE exact local current branch == active_branch AND a valid local
            #      HEAD SHA (`git rev-parse HEAD`) => proven (PASS); a remote branch
            #      alone is sufficient proof, so a divergent local workspace does NOT
            #      reject when (1) already held;
            #   3. otherwise GATE147 (head_sha unresolved, fail-closed).
            rc, gout, _err = git(
                ["git", "ls-remote", "origin", f"refs/heads/{active_branch}"])
            if rc == 0 and gout.strip():
                head_sha = gout.split()[0]
            else:
                # Remote proof unavailable: fall back to the LOCAL workspace.
                _lrc, _lout, _lerr = git(["git", "rev-parse", "--abbrev-ref", "HEAD"])
                local_branch = _lout.strip() if _lrc == 0 else ""
                if local_branch == active_branch:
                    _hrc, _hout, _herr = git(["git", "rev-parse", "HEAD"])
                    if _hrc == 0 and _hout.strip():
                        head_sha = _hout.strip()
                if head_sha is None:
                    # Neither remote nor local proof: cannot bind candidate.
                    unresolved.append("head_sha")

    if unresolved:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE147,
            diagnostics=("legacy bootstrap cannot uniquely resolve all canonical "
                         "machine-state fields; fail-closed, no guessed values",),
            unresolved_fields=tuple(sorted(set(unresolved))),
        )

    candidate = MachineStateRecord(
        schema_version=MACHINE_STATE_SCHEMA_VERSION,
        work_goal_id=work_goal_id,
        carrier_issue=issue,
        route=route,
        status=status,
        current_round=current_round,
        max_rounds=max_rounds,
        active_branch=active_branch,
        active_pr=active_pr,
        head_sha=head_sha,
        scope_identity=scope_identity,
        dod_identity=dod_identity,
        convergence_decision=conv_decision,
        allowed_actions=frozenset(allowed),
        forbidden_actions=frozenset(forbidden),
        source_errors=(),
    )

    # --- 4. Round-trip validation with the existing parser/schema. ----------
    text = serialize_machine_state_record(candidate)
    try:
        reparsed = parse_machine_state_record(text)
    except RuntimeGateBlocked as exc:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE146,
            diagnostics=(f"candidate failed round-trip parse: {exc.decision.reason}",),
            unresolved_fields=tuple(candidate.as_dict().keys()),
        )
    if reparsed is None:
        return LegacyBootstrapResult(
            ok=False, block_code=GATE146,
            diagnostics=("candidate did not reparse as a machine-state/v1 record",),
            unresolved_fields=tuple(candidate.as_dict().keys()),
        )
    return LegacyBootstrapResult(
        ok=True,
        diagnostics=("legacy bootstrap candidate generated deterministically; "
                     "review before landing (this channel never writes to GitHub)",),
        unresolved_fields=(),
        candidate=reparsed,
        candidate_text=text,
    )
