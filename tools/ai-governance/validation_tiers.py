#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Q17 risk-proportional validation tiers (pure logic, IO-free).

Machine vocabulary (frozen by Owner Amendment `5474728475` / HR-04 packet
`5474932676`):

* ``focused``            -- the checks that directly cover the changed surface;
* ``impacted-profile``   -- checks over the impacted dependency neighbourhood;
* ``full-profile``       -- the complete governance catalog;
* ``production-acceptance`` -- controlled real-GitHub acceptance surface.

The default ordinary Atomic Task path is ``focused -> impacted-profile``.
``full-profile`` is allowed/required ONLY via an explicit escalation trigger;
"for safety" is never a trigger. ``required_checks`` in the Registry is a
catalog with per-task dispositions, never an always-run list.
"""
from __future__ import annotations

EXECUTION_TIERS = (
    "focused",
    "impacted-profile",
    "full-profile",
    "production-acceptance",
)
DEFAULT_ATOMIC_PATH = ("focused", "impacted-profile")

# explicit escalation triggers for full-profile
FULL_ESCALATION_TRIGGERS = (
    "hard-cutover",
    "production-control-plane-change",
    "release-acceptance",
    "final-hr05-gate",
    "shared-schema-change",
    "shared-contract-change",
    "security-change",
    "build-toolchain-change",
    "unbounded-cross-module-impact",
    "task-dod-requires-full",
    "evidence-gap",
)

# the five-proof rule for reusing an existing PASS ("already-covered")
ALREADY_COVERED_PROOFS = (
    "same-exact-head",
    "same-environment",
    "trustworthy-pass",
    "no-relevant-input-change",
    "traceable-evidence-pointer",
)


class ValidationError(Exception):
    """Raised on invalid tier/trigger/proof vocabulary (fail-closed)."""


def _validate_tiers(tiers) -> tuple[str, ...]:
    for tier in tiers:
        if tier not in EXECUTION_TIERS:
            raise ValidationError(f"unknown execution tier: {tier!r}")
    return tuple(tiers)


def select_tiers(*, triggers=(), dod_requires_full: bool = False,
                 evidence_gap: bool = False,
                 production_acceptance: bool = False) -> tuple[str, ...]:
    """Select the execution tiers for an ordinary Atomic Task.

    Default is ``focused -> impacted-profile``. ``full-profile`` is appended
    only when a mechanically-justified escalation trigger exists (explicit
    trigger tuple, task DoD, or a credible evidence gap). Generic triggers are
    normalized: ``hard-cutover`` implies ``production-control-plane-change``,
    ``release-acceptance`` implies ``final-hr05-gate``.
    """
    triggers = tuple(triggers or ())
    for trigger in triggers:
        if trigger not in FULL_ESCALATION_TRIGGERS:
            raise ValidationError(f"unknown escalation trigger: {trigger!r}")

    escalated = bool(triggers) or bool(dod_requires_full) or bool(evidence_gap)
    tiers = list(DEFAULT_ATOMIC_PATH)
    if escalated:
        tiers.append("full-profile")
    if production_acceptance:
        tiers.append("production-acceptance")
    return _validate_tiers(tiers)


def select_tiers_for_task(*, is_hard_cutover: bool = False,
                          is_production_control_plane: bool = False,
                          is_release_final_gate: bool = False,
                          shared_schema_or_contract: bool = False,
                          security_or_toolchain: bool = False,
                          unbounded_cross_module: bool = False,
                          dod_requires_full: bool = False,
                          evidence_gap: bool = False,
                          production_acceptance: bool = False) -> tuple[str, ...]:
    """Convenience mapping from task facts to escalation triggers.

    S2-B5: ``is_production_control_plane=True`` is now actually consumed and
    escalates to ``production-control-plane-change`` (previously the fact was
    accepted but silently ignored).
    """
    triggers: list[str] = []
    if is_hard_cutover:
        triggers += ["hard-cutover", "production-control-plane-change"]
    if is_release_final_gate:
        triggers += ["release-acceptance", "final-hr05-gate"]
    if is_production_control_plane:
        triggers.append("production-control-plane-change")
    if shared_schema_or_contract:
        triggers += ["shared-schema-change", "shared-contract-change"]
    if security_or_toolchain:
        triggers += ["security-change", "build-toolchain-change"]
    if unbounded_cross_module:
        triggers.append("unbounded-cross-module-impact")
    return select_tiers(triggers=triggers, dod_requires_full=dod_requires_full,
                        evidence_gap=evidence_gap,
                        production_acceptance=production_acceptance)


def correction_scope(*, affected_checks, dependency_checks=(), triggers=(),
                     dod_requires_full: bool = False,
                     evidence_gap: bool = False) -> tuple[str, ...]:
    """Correction rerun = affected checks + required dependency chain only;
    the literal tier ``full-profile`` is appended only via an explicit
    escalation trigger.

    Scope entries are CHECK identifiers (plus at most the ``full-profile``
    tier), so they are not validated against the tier vocabulary.

    Note (stale-evidence rule): after any semantic code change, prior full
    evidence that consumed the changed inputs is stale -- that is exactly the
    ``evidence_gap`` trigger, which callers must pass when they observe it.
    """
    affected = tuple(affected_checks or ())
    deps = tuple(c for c in (dependency_checks or ()) if c not in affected)
    tiers = select_tiers(triggers=triggers, dod_requires_full=dod_requires_full,
                         evidence_gap=evidence_gap)
    if "full-profile" in tiers:
        return affected + deps + ("full-profile",)
    return affected + deps


def already_covered_eligible(*, same_exact_head: bool,
                             same_environment: bool,
                             trustworthy_pass: bool,
                             no_relevant_input_change: bool,
                             evidence_pointer: str | None) -> tuple[bool, str]:
    """Five-proof reuse rule for an existing PASS on the same inputs."""
    proofs = {
        "same-exact-head": same_exact_head,
        "same-environment": same_environment,
        "trustworthy-pass": trustworthy_pass,
        "no-relevant-input-change": no_relevant_input_change,
        "traceable-evidence-pointer": bool(evidence_pointer),
    }
    for name, ok in proofs.items():
        if not ok:
            return False, f"already-covered proof missing: {name}"
    return True, "already-covered"


def heartbeat_interval_seconds_default() -> int:
    """Maximum silence between visible signals for long validations."""
    return 30


def heartbeat_line(index: int, total: int, check_id: str, elapsed: float) -> str:
    """Observability-only heartbeat line (never PASS/Authority, never ETA)."""
    return (f"[VALIDATION {index}/{total}] HEARTBEAT check={check_id} "
            f"elapsed={elapsed:.0f}s process=running")


def start_line(index: int, total: int, check_id: str) -> str:
    return f"[VALIDATION {index}/{total}] START {check_id}"


def result_line(index: int, total: int, check_id: str, outcome: str,
                elapsed: float) -> str:
    if outcome not in ("PASS", "FAIL", "BLOCK"):
        raise ValidationError(f"unknown validation outcome: {outcome!r}")
    return (f"[VALIDATION {index}/{total}] {outcome} {check_id} "
            f"elapsed={elapsed:.0f}s")
