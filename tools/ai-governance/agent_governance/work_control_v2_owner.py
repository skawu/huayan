"""Pure Owner-side Native-v2 transition / optimistic revision guard logic.

GitHub Issue PATCH has no atomic conditional-write precondition. Production uses
Owner-only serialized optimistic revision guards: fresh read -> expected
fingerprint/revision/state/dispatch -> pre-write reread -> one PATCH -> exact
readback. No second lock/state carrier is introduced.
"""
from __future__ import annotations

import hashlib
import re
import uuid
from dataclasses import dataclass, replace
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
    state: str | None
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
        if any(v is not None for v in (expected.revision, expected.state, expected.dispatch_id)):
            raise OwnerTransitionError("absent Work Control requires null expected revision/state/dispatch")
        return None
    if expected.revision is None or expected.state is None or not expected.dispatch_id:
        raise OwnerTransitionError("existing Work Control requires expected revision/state/dispatch")
    if (control.revision != expected.revision or control.state != expected.state
            or control.dispatch_id != expected.dispatch_id):
        raise OwnerTransitionError("stale Work Control revision/state/dispatch")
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
                  executor_profile: str, dependencies: dict[str, Any],
                  max_rounds: int, planned_exit: str,
                  base_policy: str = "remote-main-at-claim",
                  owner_gate: str = "approved",
                  dispatch_id: str | None = None) -> PreparedMutation:
    existing = assert_expected_authority(body, expected, allow_absent=True)
    if existing is not None:
        raise OwnerTransitionError(
            "first Ready publication requires absent Work Control; use a same-carrier transition")
    control = wc.WorkControlV2(
        revision=1,
        work_goal_id=work_goal_id,
        issue=issue,
        package_id=package_id,
        state=wc.STATE_READY,
        dispatch_id=dispatch_id or str(uuid.uuid4()),
        round=1,
        max_rounds=max_rounds,
        mode=wc.MODE_FRESH,
        priority=priority,
        queue_order=queue_order,
        executor_profile=executor_profile,
        route=route,
        dependencies=dict(dependencies),
        base_policy=base_policy,
        owner_gate=owner_gate,
        planned_exit=planned_exit,
        correction=None,
    )
    # Render+parse validation proves the desired control satisfies the frozen
    # exact Authority surface before a production adapter can PATCH it.
    parsed, code, diagnosis = wc.parse_work_control(wc.render_work_control(control))
    if parsed != control or code != wc.WC2_OK:
        raise OwnerTransitionError(f"desired Ready Work Control invalid [{code}]: {diagnosis}")
    new_body = replace_control_block(body, control, allow_absent=True)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_correction(body: str, expected: ExpectedAuthority, *,
                       pr: int, reviewed_head: str, instruction_ref: str,
                       new_dispatch_id: str | None = None) -> PreparedMutation:
    current = assert_expected_authority(body, expected)
    assert current is not None
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError("correction requires current state=ready")
    if current.round >= current.max_rounds:
        raise OwnerTransitionError("correction would exceed max_rounds")
    head = reviewed_head.lower()
    if pr <= 0 or not _SHA_RE.fullmatch(head) or not instruction_ref.strip():
        raise OwnerTransitionError("correction requires PR, exact reviewed_head and instruction_ref")
    control = replace(
        current,
        revision=current.revision + 1,
        dispatch_id=new_dispatch_id or str(uuid.uuid4()),
        round=current.round + 1,
        mode=wc.MODE_CORRECTION,
        correction={"pr": pr, "reviewed_head": head,
                    "instruction_ref": instruction_ref.strip()},
    )
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_reclaim(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    """Health recovery is deliberately not a Work Control mutation.

    The frozen task-health model permits one same-dispatch Claim recovery. A new
    dispatch/revision here would create a second lifecycle concept and lose the
    original current-dispatch start_sha, so Owner mutation must fail closed.
    """
    assert_expected_authority(body, expected)
    raise OwnerTransitionError(
        "health/lease recovery is Claim-level on the same dispatch; no Work Control reclaim mutation")


def prepare_health_stop(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    """Second 48h health expiry: fence automatic execution for Owner action."""
    current = assert_expected_authority(body, expected)
    assert current is not None
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError("health stop requires current state=ready")
    control = replace(
        current,
        revision=current.revision + 1,
        state=wc.STATE_NEEDS_DECISION,
        mode=wc.MODE_RESUME,
        correction=None,
    )
    new_body = replace_control_block(body, control, allow_absent=False)
    return PreparedMutation(new_body, control, expected.body_fingerprint,
                            body_fingerprint(new_body))


def prepare_completed(body: str, expected: ExpectedAuthority) -> PreparedMutation:
    current = assert_expected_authority(body, expected)
    assert current is not None
    if current.state != wc.STATE_READY:
        raise OwnerTransitionError("completion requires current state=ready")
    control = replace(
        current,
        revision=current.revision + 1,
        state=wc.STATE_COMPLETED,
        mode=wc.MODE_COMPLETED,
        correction=None,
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
