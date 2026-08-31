"""Pure Owner-side Native-v2 transition / optimistic revision guard logic.

No network or subprocess side effects live here. A production adapter must:
1. fresh-read the Issue body;
2. call these guards/transitions with the expected fingerprint/revision/dispatch;
3. perform one Owner-only PATCH;
4. exact-read back the resulting body/control.

GitHub Issue PATCH has no documented atomic conditional-write precondition, so
this is explicitly optimistic revision guarding rather than pretending a strong
atomic compare-and-swap exists on the Issue carrier.
"""
from __future__ import annotations

import hashlib
import re
import uuid
from dataclasses import dataclass, replace
from datetime import datetime, timezone
from typing import Any

from . import work_control_v2 as wc

_BLOCK_RE = re.compile(
    r"<!--\s*huayan-work-control:v2\s*-->\s*```(?:json)?\s*\{.*?\}\s*```",
    re.DOTALL,
)
_SHA_RE = re.compile(r"^[0-9a-fA-F]{40}$")


class OwnerTransitionError(Exception):
    pass


@dataclass(frozen=True)
class ExpectedAuthority:
    body_fingerprint: str
    revision: int | None
    dispatch_id: str | None


@dataclass(frozen=True)
class PreparedMutation:
    new_body: str
    new_control: wc.WorkControlV2
    before_fingerprint: str
    after_fingerprint: str


def body_fingerprint(body: str) -> str:
    return hashlib.sha256(body.encode("utf-8")).hexdigest()


def current_control(body: str) -> wc.WorkControlV2 | None:
    control, code, diagnosis = wc.parse_work_control(body)
    if code == wc.WC2_MISSING:
        return None
    if control is None:
        raise OwnerTransitionError(
            f"current Work Control invalid [{code}]: {diagnosis}")
    return control


def assert_expected_authority(body: str, expected: ExpectedAuthority,
                              *, allow_absent: bool = False) -> wc.WorkControlV2 | None:
    if body_fingerprint(body) != expected.body_fingerprint:
        raise OwnerTransitionError("stale body fingerprint")
    control = current_control(body)
    if control is None:
        if not allow_absent:
            raise OwnerTransitionError("expected existing Work Control but none is present")
        if expected.revision is not None or expected.dispatch_id is not None:
            raise OwnerTransitionError("absent Work Control requires null expected revision/dispatch")
        return None
    if expected.revision is None or not expected.dispatch_id:
        raise OwnerTransitionError("existing Work Control requires expected revision+dispatch")
    if control.revision != expected.revision or control.dispatch_id != expected.dispatch_id:
        raise OwnerTransitionError("stale Work Control revision/dispatch")
    return control


def replace_control_block(body: str, new_control: wc.WorkControlV2,
                          *, allow_absent: bool) -> str:
    count = body.count(wc.V2_MARKER)
    if count > 1:
        raise OwnerTransitionError(f"duplicate Work Control marker count={count}")
    rendered = wc.render_work_control(new_control)
    if count == 0:
        if not allow_absent:
            raise OwnerTransitionError("Work Control marker missing")
        return body.rstrip() + "\n\n" + rendered + "\n"
    if not _BLOCK_RE.search(body):
        raise OwnerTransitionError("existing Work Control block malformed")
    return _BLOCK_RE.sub(rendered, body, count=1)


def prepare_ready(body: str, expected: ExpectedAuthority, *,
                  issue: int, work_goal_id: str, package_id: str,
                  priority: str, queue_order: int, route: str,
                  executor_profile: str, ordered_children: list[int],
                  dependencies: dict[str, Any], owner_gate: str = "approved",
                  ready_epoch: str | None = None,
                  dispatch_id: str | None = None) -> PreparedMutation:
    existing = assert_expected_authority(body, expected, allow_absent=True)
    if existing is not None:
        raise OwnerTransitionError(
            "first Ready publication requires absent Work Control; use correction/reclaim instead")
    if owner_gate.strip().lower() not in {"approved", "not-required"}:
        raise OwnerTransitionError("Owner Gate is not executable")
    control = wc.WorkControlV2(
        issue=issue,
        work_goal_id=work_goal_id,
        package_id=package_id,
        dispatch_id=dispatch_id or str(uuid.uuid4()),
        state=wc.STATE_READY,
        mode=wc.MODE_FRESH,
        revision=1,
        round=1,
        owner_gate=owner_gate,
        priority=priority,
        queue_order=queue_order,
        route=route,
        executor_profile=executor_profile,
        ready_epoch=ready_epoch or str(uuid.uuid4()),
        ordered_children=list(ordered_children),
        dependencies=dict(dependencies),
        base_policy="remote-main-at-claim",
    )
    new_body = replace_control_block(body, control, allow_absent=True)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_correction(body: str, expected: ExpectedAuthority, *,
                       pr: int, reviewed_head: str,
                       instruction_ref: str,
                       new_dispatch_id: str | None = None) -> PreparedMutation:
    current = assert_expected_authority(body, expected)
    assert current is not None
    head = reviewed_head.lower()
    if pr <= 0 or not _SHA_RE.fullmatch(head) or not instruction_ref.strip():
        raise OwnerTransitionError("correction requires PR, exact reviewed_head and instruction_ref")
    control = replace(
        current,
        dispatch_id=new_dispatch_id or str(uuid.uuid4()),
        state=wc.STATE_READY,
        mode=wc.MODE_CORRECTION,
        revision=current.revision + 1,
        round=current.round + 1,
        ready_epoch=str(uuid.uuid4()),
        correction={"pr": pr, "reviewed_head": head,
                    "instruction_ref": instruction_ref},
        completed_at=None,
    )
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_reclaim(body: str, expected: ExpectedAuthority, *,
                    new_dispatch_id: str | None = None,
                    ready_epoch: str | None = None) -> PreparedMutation:
    """First 48h timeout: fence the old Claim generation and re-ready same task.

    Timeout reclaim is not a review correction, so ``round`` does not change.
    A new dispatch_id fences all claims/results from the stale generation.
    """
    current = assert_expected_authority(body, expected)
    assert current is not None
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError("reclaim requires current state=ready")
    control = replace(
        current,
        dispatch_id=new_dispatch_id or str(uuid.uuid4()),
        state=wc.STATE_READY,
        mode=wc.MODE_RESUME,
        revision=current.revision + 1,
        ready_epoch=ready_epoch or str(uuid.uuid4()),
        correction=None,
        completed_at=None,
    )
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_health_stop(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    """Second 48h timeout: stop automatic execution on the same Authority."""
    current = assert_expected_authority(body, expected)
    assert current is not None
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError("health stop requires current state=ready")
    control = replace(
        current,
        state=wc.STATE_BLOCKED,
        mode=wc.MODE_RESUME,
        revision=current.revision + 1,
        correction=None,
        completed_at=None,
    )
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_completed(body: str, expected: ExpectedAuthority, *,
                      completed_at: str | None = None) -> PreparedMutation:
    current = assert_expected_authority(body, expected)
    assert current is not None
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError("completion requires current state=ready")
    control = replace(
        current,
        state=wc.STATE_COMPLETED,
        mode=wc.MODE_COMPLETED,
        revision=current.revision + 1,
        completed_at=completed_at or datetime.now(timezone.utc).isoformat(),
    )
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def verify_exact_readback(body: str, prepared: PreparedMutation) -> wc.WorkControlV2:
    if body_fingerprint(body) != prepared.after_fingerprint:
        raise OwnerTransitionError("post-write body fingerprint mismatch")
    control = current_control(body)
    if control is None or control != prepared.new_control:
        raise OwnerTransitionError("post-write Work Control exact readback mismatch")
    return control
