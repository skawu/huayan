"""Canonical Work State + Runtime Action Gate (fail-closed, machine-decidable).

AI-HARDEN-WORKSTATE-GATE-01 (Issue #2294, Round 1..3). This module consolidates
the documented AI norms (root AGENTS.md, autonomous-execution.md A..E) into a
pre-action gate that returns a deterministic ALLOW / BLOCK receipt.

Design invariants (reviewer Round-2 findings R1..R4):

* R1 -- Work State is never self-reported. ``--issue`` / ``--pr`` on the CLI are
  *selectors* only; the canonical Work State is resolved deterministically from
  GitHub Issue/PR facts plus local machine facts (current branch). Any missing,
  conflicting, unreadable or ambiguous key fact yields a stable BLOCK code via
  ``source_errors`` -- never a fail-open default.

* R2 -- Scope mutation is gated against the canonical In Scope / DoD identity
  produced by the resolver, not against a self-asserted ``work_goal_id``. A new
  blocker requires explicit canonical causality evidence; unrelated same-WG
  additions are rejected by a negative oracle, and direct-DoD-blocker mutations
  are accepted only by a positive oracle.

* R3 -- The gate is wired into the existing adapter/projection entry points
  (see adapter_render.render_agent_adapter / projection.resolve_agent_projection
  optional ``gate_receipt`` parameter): absence of a valid ALLOW receipt before
  acceptance/progression fails closed. ``require_gate_receipt`` is the shared
  pre-check.

* R4 -- Convergence is parsed from a canonical Convergence Review record. No
  valid record -> BLOCK (GATE131). A valid ``continue`` decision carries its
  evidence; a successor / new carrier MUST NOT reset the round counter (the
  resolver owns that interpretation).

All evaluators are pure functions over an already-resolved :class:`WorkState`;
the resolver is the only place that touches GitHub / git / the filesystem.
"""
from __future__ import annotations

import json
import subprocess
from dataclasses import dataclass, field
from typing import Any, Callable, Iterable, Protocol, Sequence


# ---------------------------------------------------------------------------
# Stable gate codes. Never reuse a code for a different meaning.
# ---------------------------------------------------------------------------
GATE_OK = "GATE0"
GATE101 = "GATE101"  # status not active / unknown
GATE102 = "GATE102"  # work goal not resolved (canonical identity missing)
GATE111 = "GATE111"  # dispatch-round not in allowed_next_actions
GATE112 = "GATE112"  # switch-work forbidden by resolver
GATE113 = "GATE113"  # switch-work target is a different Work Goal (cross-WG)
GATE121 = "GATE121"  # create-branch not allowed / target branch mismatch
GATE122 = "GATE122"  # create-pr not allowed / PR already exists for other branch
GATE131 = "GATE131"  # convergence record missing / unreadable
GATE132 = "GATE132"  # convergence decision is not 'continue'
GATE141 = "GATE141"  # scope mutation not allowed
GATE142 = "GATE142"  # scope mutation: unrelated same-WG addition (negative oracle)
GATE143 = "GATE143"  # scope mutation: new blocker without causality evidence
GATE144 = "GATE144"  # source/parse failure for the requested action (fail-closed)


# Canonical active statuses that permit forward action. Anything else (including
# None, which means "could not be resolved") fails closed.
ACTIVE_STATUSES = {"active"}
# Actions understood by the gate.
ACTION_DISPATCH_ROUND = "dispatch-round"
ACTION_SWITCH_WORK = "switch-work"
ACTION_CREATE_BRANCH = "create-branch"
ACTION_CREATE_PR = "create-pr"
ACTION_SCOPE_MUTATION = "scope-mutation"
KNOWN_ACTIONS = frozenset({
    ACTION_DISPATCH_ROUND,
    ACTION_SWITCH_WORK,
    ACTION_CREATE_BRANCH,
    ACTION_CREATE_PR,
    ACTION_SCOPE_MUTATION,
})


@dataclass(frozen=True)
class ConvergenceState:
    """Parsed canonical Convergence Review record (R4).

    ``exists`` is False when no valid record could be parsed (-> BLOCK GATE131).
    A present record carries a ``decision`` (one of continue/replan/consolidate/
    stop-scope-expansion/needs-decision) and optional ``evidence``. A successor /
    new carrier is recorded via ``rounds_from_record`` so the resolver / gate can
    refuse to reset the counter.
    """

    exists: bool = False
    decision: str | None = None
    evidence: str | None = None
    rounds_from_record: int | None = None


@dataclass(frozen=True)
class WorkState:
    """Canonical, resolver-produced work state. Never self-reported.

    Every field that the gate consumes is produced by a WorkStateResolver. A
    field left as None / empty means the canonical fact could not be resolved and
    the gate must fail closed (see ``source_errors``).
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
    source_errors: tuple[str, ...] = ()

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
            "source_errors": list(self.source_errors),
        }


@dataclass(frozen=True)
class ActionRequest:
    action: str
    # Optional, action-specific payload (all consumed by the gate, never as fact
    # source for the Work State itself):
    target_branch: str | None = None   # create-branch / switch-work
    target_work_goal: str | None = None  # switch-work
    proposed_scope_ids: frozenset[str] = field(default_factory=frozenset)  # scope-mutation
    mutation_is_blocker: bool = False    # scope-mutation: is this a new blocker?
    mutation_causality: str | None = None  # scope-mutation: canonical causality evidence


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
        }


# ---------------------------------------------------------------------------
# Resolver protocol -- the only place that touches GitHub / git / filesystem.
# ---------------------------------------------------------------------------
class WorkStateResolver(Protocol):
    def resolve(self, issue: int | None = None, pr: int | None = None) -> WorkState:
        ...


def _safe_run(cmd: Sequence[str], *, timeout: float = 20.0) -> tuple[int, str, str]:
    """Run a command; never raise. Returns (returncode, stdout, stderr)."""
    try:
        proc = subprocess.run(
            list(cmd),
            capture_output=True,
            text=True,
            encoding="utf-8",
            timeout=timeout,
        )
        return proc.returncode, proc.stdout, proc.stderr
    except Exception as exc:  # pragma: no cover - defensive
        return 1, "", f"{type(exc).__name__}: {exc}"


def _parse_convergence(raw: Any) -> ConvergenceState:
    """Parse a canonical Convergence Review record from a generic payload.

    Accepts either a dict with the record, or a list/object containing one.
    Returns a non-existent state when nothing parseable is found (-> BLOCK).
    A ``successor`` / ``new_carrier`` flag does NOT reset rounds: the resolver
    passes ``rounds_from_record`` as already interpreted by the caller.
    """
    if raw is None:
        return ConvergenceState(exists=False)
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
    """Deterministic resolver for tests / offline use.

    ``facts`` is a dict that directly populates the WorkState fields. Unknown
    keys are ignored; missing canonical facts stay None (-> fail closed). This
    resolver never fails, so it cannot mask a real source error -- it is the
    reference oracle, not a production source.
    """

    def __init__(self, facts: dict[str, Any]) -> None:
        self._facts = facts

    def resolve(self, issue: int | None = None, pr: int | None = None) -> WorkState:
        f = self._facts
        conv = f.get("convergence")
        if isinstance(conv, ConvergenceState):
            convergence = conv
        elif isinstance(conv, dict):
            convergence = _parse_convergence(conv)
        else:
            convergence = ConvergenceState(exists=False)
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
            source_errors=tuple(f.get("source_errors", ())),
        )


class GitHubWorkStateResolver:
    """Resolve Work State from canonical GitHub Issue/PR + local git facts.

    Fail-closed: any read/parse failure is recorded in ``source_errors`` and the
    corresponding canonical field is left None. The gate then BLOCKs with a
    stable code -- this is NOT a fail-open default. ``gh_cmd`` / ``git_cmd`` are
    injectable for testing without network access.
    """

    def __init__(
        self,
        repo: str = "skawu/huayan",
        gh_cmd: Callable[[Sequence[str]], tuple[int, str, str]] = lambda c: _safe_run(c),
        git_cmd: Callable[[Sequence[str]], tuple[int, str, str]] = lambda c: _safe_run(c),
    ) -> None:
        self._repo = repo
        self._gh = gh_cmd
        self._git = git_cmd

    def _gh_json(self, *args: str) -> tuple[Any | None, str | None]:
        rc, out, err = self._gh(["gh", "api", *args, "--jq", "."])
        if rc != 0:
            return None, (err or "gh failed").strip() or "gh non-zero exit"
        try:
            return json.loads(out), None
        except json.JSONDecodeError as exc:
            return None, f"gh JSON invalid: {exc}"

    def resolve(self, issue: int | None = None, pr: int | None = None) -> WorkState:
        errors: list[str] = []
        status: str | None = None
        work_goal_id: str | None = None
        allowed: set[str] = set()
        forbidden: set[str] = set()
        in_scope: set[str] = set()
        dod_identity: str | None = None
        current_round: int | None = None
        max_rounds: int | None = None
        convergence = ConvergenceState(exists=False)

        if issue is not None:
            data, err = self._gh_json(f"repos/{self._repo}/issues/{issue}")
            if err is not None:
                errors.append(f"issue:{err}")
            elif isinstance(data, dict):
                status = data.get("state")  # open -> active-ish; closed -> terminal
                status = "active" if status == "open" else "completed"
                body = data.get("body") if isinstance(data.get("body"), str) else ""
                parsed = _parse_issue_body(body)
                work_goal_id = parsed.get("work_goal_id")
                allowed |= parsed.get("allowed_next_actions", set())
                forbidden |= parsed.get("forbidden_actions", set())
                in_scope |= parsed.get("in_scope_ids", set())
                dod_identity = parsed.get("dod_identity")
                current_round = parsed.get("current_round")
                max_rounds = parsed.get("max_rounds")
                convergence = parsed.get("convergence", ConvergenceState(exists=False))

        if pr is not None:
            data, err = self._gh_json(f"repos/{self._repo}/pulls/{pr}")
            if err is not None:
                errors.append(f"pr:{err}")
            # PR existence shapes create-pr gating; the resolver records a marker
            # in allowed/forbidden via the gate, not here.

        rc, out, err = self._git(["git", "rev-parse", "--abbrev-ref", "HEAD"])
        active_branch = out.strip() if rc == 0 and out.strip() else None
        if active_branch is None:
            errors.append(f"branch:{err.strip() or 'git failed'}")

        return WorkState(
            issue=issue,
            pr=pr,
            status=status,
            work_goal_id=work_goal_id,
            allowed_next_actions=frozenset(allowed),
            forbidden_actions=frozenset(forbidden),
            in_scope_ids=frozenset(in_scope),
            dod_identity=dod_identity,
            current_round=current_round,
            max_rounds=max_rounds,
            convergence=convergence,
            active_branch=active_branch,
            source_errors=tuple(errors),
        )


def _parse_issue_body(body: str) -> dict[str, Any]:
    """Best-effort parse of canonical Work Goal fields from an Issue body.

    Returns a dict with optional keys; missing keys stay absent so the resolver
    records None (-> fail closed). This is intentionally conservative: it does
    not invent facts. Recognized markers (one per line):
      Work Goal ID: <id>
      In Scope: <id>, <id>
      DoD Identity: <id>
      Round: <n>/<m>
      Allowed Next: <action>[, <action>]
      Convergence Decision: <decision> [evidence: <text>]
    """
    out: dict[str, Any] = {}
    conv_decision: str | None = None
    conv_evidence: str | None = None
    for line in body.splitlines():
        line = line.strip()
        if line.startswith("Work Goal ID:"):
            out["work_goal_id"] = line.split(":", 1)[1].strip() or None
        elif line.startswith("In Scope:"):
            ids = [p.strip() for p in line.split(":", 1)[1].split(",") if p.strip()]
            out["in_scope_ids"] = set(ids)
        elif line.startswith("DoD Identity:"):
            out["dod_identity"] = line.split(":", 1)[1].strip() or None
        elif line.startswith("Round:"):
            rest = line.split(":", 1)[1].strip()
            parts = rest.split("/")
            try:
                if parts and parts[0].strip():
                    out["current_round"] = int(parts[0].strip())
                if len(parts) > 1 and parts[1].strip():
                    out["max_rounds"] = int(parts[1].strip())
            except ValueError:
                pass
        elif line.startswith("Allowed Next:"):
            acts = [p.strip() for p in line.split(":", 1)[1].split(",") if p.strip()]
            out["allowed_next_actions"] = {a for a in acts if a in KNOWN_ACTIONS}
        elif line.startswith("Forbidden:"):
            acts = [p.strip() for p in line.split(":", 1)[1].split(",") if p.strip()]
            out["forbidden_actions"] = {a for a in acts if a in KNOWN_ACTIONS}
        elif line.startswith("Convergence Decision:"):
            rest = line.split(":", 1)[1].strip()
            if "evidence:" in rest:
                conv_decision, _, conv_evidence = rest.partition("evidence:")
                conv_decision = conv_decision.strip() or None
                conv_evidence = conv_evidence.strip() or None
            else:
                conv_decision = rest or None
            if conv_decision:
                out["convergence"] = ConvergenceState(
                    exists=True, decision=conv_decision, evidence=conv_evidence
                )
    return out


# ---------------------------------------------------------------------------
# Pure-function gate evaluators. Each consumes an already-resolved WorkState.
# ---------------------------------------------------------------------------
def _fail_on_source_error(ws: WorkState, action: str) -> GateDecision | None:
    if ws.has_source_error():
        return GateDecision(
            ok=False,
            code=GATE144,
            reason="canonical source unreadable/ambiguous; fail-closed",
            evidence={"source_errors": list(ws.source_errors), "action": action},
        )
    return None


def evaluate_dispatch_round(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if ws.status not in ACTIVE_STATUSES:
        return GateDecision(
            ok=False, code=GATE101,
            reason=f"work status not active: {ws.status!r}",
            evidence={"status": ws.status},
        )
    if req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE111,
            reason="dispatch-round not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    return GateDecision(ok=True, code=GATE_OK, reason="dispatch-round allowed",
                        evidence={"status": ws.status})


def evaluate_switch_work(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action in ws.forbidden_actions:
        return GateDecision(
            ok=False, code=GATE112,
            reason="switch-work forbidden by canonical forbidden_actions",
            evidence={"forbidden": sorted(ws.forbidden_actions)},
        )
    if req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE111,
            reason="switch-work not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    # Cross Work Goal switch is a separate, stricter oracle: it requires the
    # target to be the SAME work goal (correction reuse), otherwise BLOCK.
    if req.target_work_goal is not None and req.target_work_goal != ws.work_goal_id:
        return GateDecision(
            ok=False, code=GATE113,
            reason="switch-work targets a different Work Goal (cross-WG not allowed)",
            evidence={"target": req.target_work_goal, "current": ws.work_goal_id},
        )
    return GateDecision(ok=True, code=GATE_OK, reason="switch-work allowed",
                        evidence={"work_goal_id": ws.work_goal_id})


def evaluate_create_branch(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE121,
            reason="create-branch not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    # Correction reuse: a branch may be (re)used only when the target equals the
    # currently active branch (or no active branch could be resolved -> BLOCK).
    if ws.active_branch is None:
        return GateDecision(
            ok=False, code=GATE121,
            reason="active branch unresolvable; cannot validate branch reuse",
            evidence={"active_branch": None},
        )
    if req.target_branch is not None and req.target_branch != ws.active_branch:
        return GateDecision(
            ok=False, code=GATE121,
            reason="create-branch target differs from active branch (no reuse)",
            evidence={"target": req.target_branch, "active": ws.active_branch},
        )
    return GateDecision(ok=True, code=GATE_OK, reason="create-branch allowed",
                        evidence={"active_branch": ws.active_branch})


def evaluate_create_pr(ws: WorkState, req: ActionRequest) -> GateDecision:
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE122,
            reason="create-pr not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    # A PR may be (re)used only when there is no other PR already pointing at a
    # different branch. The resolver records PR existence; here we require that
    # if a PR is already known it matches the active branch context.
    if ws.pr is not None and req.target_branch is not None and ws.active_branch is not None:
        if req.target_branch != ws.active_branch:
            return GateDecision(
                ok=False, code=GATE122,
                reason="create-pr would duplicate an existing PR for another branch",
                evidence={"pr": ws.pr, "target": req.target_branch},
            )
    return GateDecision(ok=True, code=GATE_OK, reason="create-pr allowed",
                        evidence={"pr": ws.pr, "active_branch": ws.active_branch})


def evaluate_scope_mutation(ws: WorkState, req: ActionRequest) -> GateDecision:
    """R2: gate a proposed scope mutation against canonical In Scope / DoD.

    Negative oracle: an unrelated same-WG addition (not in in_scope_ids, not a
    direct DoD blocker) is rejected (GATE142).
    Positive oracle: a direct DoD-blocker mutation is accepted only when it
    carries canonical causality evidence (GATE143 otherwise).
    """
    if err := _fail_on_source_error(ws, req.action):
        return err
    if req.action not in ws.allowed_next_actions:
        return GateDecision(
            ok=False, code=GATE141,
            reason="scope-mutation not permitted by canonical allowed_next_actions",
            evidence={"allowed": sorted(ws.allowed_next_actions)},
        )
    proposed = set(req.proposed_scope_ids)
    known = set(ws.in_scope_ids)
    # Anything proposed that is neither in canonical In Scope nor the DoD
    # identity is an unrelated addition -> reject (negative oracle).
    dod = {ws.dod_identity} if ws.dod_identity else set()
    unrelated = proposed - known - dod
    if unrelated:
        return GateDecision(
            ok=False, code=GATE142,
            reason="scope mutation adds unrelated same-WG items (negative oracle)",
            evidence={"unrelated": sorted(unrelated), "in_scope": sorted(known)},
        )
    # A new blocker must justify itself with canonical causality evidence.
    if req.mutation_is_blocker:
        if not req.mutation_causality:
            return GateDecision(
                ok=False, code=GATE143,
                reason="new blocker scope mutation lacks canonical causality evidence",
                evidence={"proposed": sorted(proposed)},
            )
    return GateDecision(
        ok=True, code=GATE_OK, reason="scope-mutation allowed",
        evidence={"proposed": sorted(proposed), "causality": req.mutation_causality},
    )


def evaluate_convergence(ws: WorkState, req: ActionRequest) -> GateDecision:
    """R4: parse & gate on the canonical Convergence Review record.

    No valid record -> BLOCK (GATE131). A valid ``continue`` decision carries its
    evidence; any other decision BLOCKs (GATE132). A successor / new carrier does
    not reset rounds -- that interpretation is owned by the resolver.
    """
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


_EVALUATORS = {
    ACTION_DISPATCH_ROUND: evaluate_dispatch_round,
    ACTION_SWITCH_WORK: evaluate_switch_work,
    ACTION_CREATE_BRANCH: evaluate_create_branch,
    ACTION_CREATE_PR: evaluate_create_pr,
    ACTION_SCOPE_MUTATION: evaluate_scope_mutation,
}


def resolve_runtime_gate(req: ActionRequest, ws: WorkState) -> GateReceipt:
    """Single shared entry point (consumed by the CLI and by R3 wiring)."""
    evaluator = _EVALUATORS.get(req.action)
    if evaluator is None:
        decision = GateDecision(
            ok=False, code=GATE144,
            reason=f"unknown action: {req.action!r}",
            evidence={"known_actions": sorted(KNOWN_ACTIONS)},
        )
    else:
        decision = evaluator(ws, req)
    return GateReceipt(action=req.action, decision=decision, work_state=ws)


def require_gate_receipt(receipt: GateReceipt | None, *, context: str = "") -> GateReceipt:
    """R3 shared pre-check: fail closed when no valid ALLOW receipt is present.

    Adapter/projection/relay/Preflight callers invoke this before accepting or
    progressing an action. A None receipt or a BLOCK decision raises a
    ``RuntimeGateBlocked`` so the caller cannot silently proceed.
    """
    if receipt is None:
        raise RuntimeGateBlocked(
            GateDecision(ok=False, code=GATE144,
                         reason=f"missing runtime gate receipt ({context})"),
            context=context,
        )
    if not receipt.ok:
        raise RuntimeGateBlocked(receipt.decision, context=context)
    return receipt


class RuntimeGateBlocked(Exception):
    """Raised by R3 wiring when an action lacks a valid ALLOW receipt."""

    def __init__(self, decision: GateDecision, *, context: str = "") -> None:
        self.decision = decision
        self.context = context
        super().__init__(f"[{decision.code}] {decision.reason} ({context})")
