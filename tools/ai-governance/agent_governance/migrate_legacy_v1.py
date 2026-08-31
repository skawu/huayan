"""Pure one-time Owner migration from canonical v1 execution package to v2.

Migration is Owner bootstrap input only. It preserves exact legacy execution
identity/planning facts, removes executable v1 runtime Authority, and emits one
frozen Work Control v2 Authority in one final body.
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass
from typing import Any

from . import work_control_v2 as wc
from . import work_control_v2_owner as owner

V1_EXEC_MARKER = "<!-- huayan-execution:v1 -->"
V1_READY_MARKER = "<!-- ready-publication:v1 -->"
V1_MACHINE_MARKER = "<!-- machine-state/v1 -->"

_EXEC_RE = re.compile(
    r"<!--\s*huayan-execution:v1\s*-->\s*```(?:json)?\s*(\{.*?\})\s*```",
    re.DOTALL,
)
_READY_RE = re.compile(
    r"<!--\s*ready-publication:v1\s*-->\s*```(?:json)?\s*\{.*?\}\s*```",
    re.DOTALL,
)
_MACHINE_RE = re.compile(
    r"<!--\s*machine-state/v1\s*-->\s*```(?:json)?\s*\{.*?\}\s*```",
    re.DOTALL,
)


class LegacyMigrationError(Exception):
    pass


@dataclass(frozen=True)
class LegacyExecution:
    package_id: str
    work_goal_id: str
    priority: str
    queue_order: int
    executor_profile: str
    route: str
    dependencies: dict[str, Any]
    base_policy: str
    owner_gate: str
    max_rounds: int
    planned_exit: str


def parse_legacy_execution(body: str) -> LegacyExecution:
    matches = list(_EXEC_RE.finditer(body))
    if len(matches) != 1:
        raise LegacyMigrationError(
            f"expected exactly one canonical v1 execution block, found {len(matches)}")
    try:
        wrapper = json.loads(matches[0].group(1))
    except json.JSONDecodeError as exc:
        raise LegacyMigrationError(f"legacy execution JSON invalid: {exc}") from exc
    raw = wrapper.get("huayan_execution")
    if not isinstance(raw, dict):
        raise LegacyMigrationError("huayan_execution object missing")
    required = (
        "package_id", "work_goal_id", "priority", "queue_order", "executor_profile",
        "route", "dependencies", "base_policy", "owner_gate", "max_rounds",
        "planned_exit",
    )
    missing = [k for k in required if k not in raw or raw[k] in (None, "")]
    if missing:
        raise LegacyMigrationError("legacy identity/contract missing: " + ", ".join(missing))
    try:
        legacy = LegacyExecution(
            package_id=str(raw["package_id"]),
            work_goal_id=str(raw["work_goal_id"]),
            priority=str(raw["priority"]),
            queue_order=int(raw["queue_order"]),
            executor_profile=str(raw["executor_profile"]),
            route=str(raw["route"]),
            dependencies=dict(raw["dependencies"]),
            base_policy=str(raw["base_policy"]),
            owner_gate=str(raw["owner_gate"]),
            max_rounds=int(raw["max_rounds"]),
            planned_exit=str(raw["planned_exit"]),
        )
    except (TypeError, ValueError) as exc:
        raise LegacyMigrationError(f"legacy execution field coercion failed: {exc}") from exc
    if legacy.max_rounds <= 0 or legacy.max_rounds > 5:
        raise LegacyMigrationError("legacy max_rounds outside [1,5]")
    return legacy


def strip_executable_v1_authority(body: str) -> str:
    if len(list(_EXEC_RE.finditer(body))) != 1:
        raise LegacyMigrationError("legacy execution block missing/duplicate/malformed")
    for marker, pattern in (
        (V1_READY_MARKER, _READY_RE),
        (V1_MACHINE_MARKER, _MACHINE_RE),
    ):
        count = body.count(marker)
        matches = list(pattern.finditer(body))
        if count != len(matches):
            raise LegacyMigrationError(f"{marker} marker present but malformed/ambiguous")
        if len(matches) > 1:
            raise LegacyMigrationError(f"duplicate {marker} blocks")
    cleaned = _EXEC_RE.sub("", body, count=1)
    cleaned = _READY_RE.sub("", cleaned)
    cleaned = _MACHINE_RE.sub("", cleaned)
    return cleaned.rstrip() + "\n"


def prepare_migration(body: str, *, issue: int,
                      expected_body_fingerprint: str,
                      dispatch_id: str | None = None) -> owner.PreparedMutation:
    if wc.V2_MARKER in body:
        raise LegacyMigrationError("migration requires no existing v2 Work Control")
    if owner.body_fingerprint(body) != expected_body_fingerprint:
        raise LegacyMigrationError("stale body fingerprint before migration")
    legacy = parse_legacy_execution(body)
    cleaned = strip_executable_v1_authority(body)
    clean_expected = owner.ExpectedAuthority(
        owner.body_fingerprint(cleaned), None, None, None)
    prepared = owner.prepare_ready(
        cleaned,
        clean_expected,
        issue=issue,
        work_goal_id=legacy.work_goal_id,
        package_id=legacy.package_id,
        priority=legacy.priority,
        queue_order=legacy.queue_order,
        route=legacy.route,
        executor_profile=legacy.executor_profile,
        dependencies=legacy.dependencies,
        max_rounds=legacy.max_rounds,
        planned_exit=legacy.planned_exit,
        base_policy=legacy.base_policy,
        owner_gate=legacy.owner_gate,
        dispatch_id=dispatch_id,
    )
    return owner.PreparedMutation(
        new_body=prepared.new_body,
        new_control=prepared.new_control,
        before_fingerprint=expected_body_fingerprint,
        after_fingerprint=owner.body_fingerprint(prepared.new_body),
    )


def verify_migrated_body(body: str, prepared: owner.PreparedMutation,
                         legacy: LegacyExecution) -> wc.WorkControlV2:
    if V1_EXEC_MARKER in body or V1_READY_MARKER in body or V1_MACHINE_MARKER in body:
        raise LegacyMigrationError("executable legacy v1 Authority remains after migration")
    control = owner.verify_exact_readback(body, prepared)
    if (control.package_id != legacy.package_id
            or control.work_goal_id != legacy.work_goal_id
            or control.priority != legacy.priority
            or control.queue_order != legacy.queue_order
            or control.executor_profile != legacy.executor_profile
            or control.route != legacy.route
            or control.dependencies != legacy.dependencies
            or control.base_policy != legacy.base_policy
            or control.owner_gate != legacy.owner_gate
            or control.max_rounds != legacy.max_rounds
            or control.planned_exit != legacy.planned_exit):
        raise LegacyMigrationError("legacy execution identity/planning facts not preserved exactly")
    return control
