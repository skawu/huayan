from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_roles as roles
import owner_v2


BODY = "\n".join([
    "Primary Responsible Role: HR-06 体验设计负责人【AI】",
    "Execution Role: HR-DEV-01 高级开发工程师【AI Developer】",
    "Acceptance Role: HR-05 质量与发布负责人【AI】",
])


def test_hr06_static_ownership_is_canonical():
    ownership = roles.parse_static_ownership(BODY)
    assert ownership["primary_responsible_role"] == "HR-06"
    assert ownership["execution_role"] == "HR-DEV-01"
    assert ownership["acceptance_role"] == "HR-05"


def test_hr06_owns_review_and_decision_for_hr06_task():
    ownership = roles.parse_static_ownership(BODY)
    assert roles.action_authorized("HR-06", "review", ownership)
    assert roles.action_authorized("HR-06", "decision", ownership)
    assert not roles.action_authorized("HR-05", "review", ownership)
    assert not roles.action_authorized("HR-DEV-01", "review", ownership)


def test_hr05_retains_acceptance_authority():
    ownership = roles.parse_static_ownership(BODY)
    assert roles.action_authorized("HR-05", "acceptance", ownership)
    assert not roles.action_authorized("HR-06", "acceptance", ownership)


def test_hr06_pending_intake_routes_like_other_owners():
    item = owner_v2.OwnerItem(
        issue=1,
        work_goal_id="UX-WG",
        package_id="UX-PKG",
        dispatch_id="a" * 32,
        state="ready",
        primary_responsible_role="HR-06",
        acceptance_role="HR-05",
        execution_role="HR-DEV-01",
        pending_action="review",
        pending_reason="waiting-review without decision",
    )
    assert owner_v2.pending_intake("HR-06", [item]) == [item]
    assert owner_v2.pending_intake("HR-05", [item]) == []
    assert owner_v2.pending_intake("HR-DEV-01", [item]) == []
