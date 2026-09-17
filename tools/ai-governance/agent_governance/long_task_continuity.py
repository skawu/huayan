"""ADS V4.0 long-task continuity contract.

This module is a pure contract/projection layer for R5C (#2776). It does not
create a queue, scheduler, lifecycle store, Claim path, or second authority.
The existing Owner Orchestrator remains the only component that advances work.
"""

from __future__ import annotations

from dataclasses import asdict, dataclass
import json
import re
from typing import Any, Mapping

# Frozen capability classes. A role may use only one effective class per run.
LONG_TASK_NATIVE = "LONG_TASK_NATIVE"
CHECKPOINT_RESUME_REQUIRED = "CHECKPOINT_RESUME_REQUIRED"
LOCAL_EXECUTION_DELEGATION_REQUIRED = "LOCAL_EXECUTION_DELEGATION_REQUIRED"
EXTERNAL_CAPABILITY_BLOCKED = "EXTERNAL_CAPABILITY_BLOCKED"
CAPABILITY_CLASSES = (
    LONG_TASK_NATIVE,
    CHECKPOINT_RESUME_REQUIRED,
    LOCAL_EXECUTION_DELEGATION_REQUIRED,
    EXTERNAL_CAPABILITY_BLOCKED,
)

# Frozen legal stop reasons from V4-R5C.
TERMINAL_COMPLETE = "TERMINAL_COMPLETE"
HUMAN_DECISION_REQUIRED = "HUMAN_DECISION_REQUIRED"
OWNER_AUTHORITY_HANDOFF = "OWNER_AUTHORITY_HANDOFF"
LOCAL_EXECUTION_ACTIVE = "LOCAL_EXECUTION_ACTIVE"
EXTERNAL_BLOCK = "EXTERNAL_CAPABILITY_BLOCKED"
HARD_FAIL_CLOSED = "HARD_FAIL_CLOSED"
BOUNDED_DEADLINE_OR_LIVENESS_FAIL = "BOUNDED_DEADLINE_OR_LIVENESS_FAIL"
LEGAL_STOP_REASONS = (
    TERMINAL_COMPLETE,
    HUMAN_DECISION_REQUIRED,
    OWNER_AUTHORITY_HANDOFF,
    LOCAL_EXECUTION_ACTIVE,
    EXTERNAL_BLOCK,
    HARD_FAIL_CLOSED,
    BOUNDED_DEADLINE_OR_LIVENESS_FAIL,
)

LONG_TASK_MODE = "LONG_TASK_NATIVE"
CHECKPOINT_RESUME_MODE = "CHECKPOINT_RESUME"
LOCAL_PACKET_MODE = "LOCAL_PACKET"
EXTERNAL_BLOCK_MODE = "EXTERNAL_BLOCK"
SCHEDULED_LOCAL_RUNNER_MODE = "SCHEDULED_LOCAL_RUNNER"
DEFAULT_SCHEDULE_MINUTES = 15
LONG_TASK_MODES = (
    LONG_TASK_MODE,
    CHECKPOINT_RESUME_MODE,
    LOCAL_PACKET_MODE,
    SCHEDULED_LOCAL_RUNNER_MODE,
    EXTERNAL_BLOCK_MODE,
)

_WORK_ID = re.compile(r"^(?:OWNER|LOCAL)-[A-Z0-9][A-Z0-9_-]*-[0-9]{3}$")
_SHA = re.compile(r"^[0-9a-f]{40}$")


class ContinuityContractError(ValueError):
    """Raised when a continuity checkpoint or projection is not schema-safe."""


@dataclass(frozen=True)
class ScheduledRunnerStatus:
    """Wake-up projection; scheduling has no task-selection authority."""

    enabled: bool
    cadence_minutes: int = DEFAULT_SCHEDULE_MINUTES
    runner_state: str = "ENABLED"
    next_wake: str = ""
    invocation_outcome: str = "SCHEDULED_IDLE_WAIT"

    def validate(self) -> None:
        if self.cadence_minutes <= 0:
            raise ContinuityContractError("cadence_minutes must be positive")
        if self.enabled and self.cadence_minutes != DEFAULT_SCHEDULE_MINUTES:
            # Non-default cadence is allowed only as an explicit project setting;
            # the caller must provide a concrete positive value above.
            pass
        if self.runner_state not in {"ENABLED", "DISABLED", "MISSED_CADENCE", "FAULTED"}:
            raise ContinuityContractError(f"invalid runner_state: {self.runner_state!r}")
        if self.invocation_outcome not in {
            "ASSIGNMENT_EXECUTED", "SCHEDULED_IDLE_WAIT",
            "FAIL_CLOSED", "TERMINAL_COMPLETE",
        }:
            raise ContinuityContractError(
                f"invalid invocation_outcome: {self.invocation_outcome!r}")
        if self.enabled and not self.next_wake.strip():
            raise ContinuityContractError("enabled runner requires next_wake")


@dataclass(frozen=True)
class ContinuityCheckpoint:
    """Canonical resumable checkpoint; facts only, no hidden session state."""

    work_goal_id: str
    phase: str
    completed_step: str
    next_action: str
    resume_trigger: str
    stop_reason: str
    carrier: str
    head: str
    evidence_ref: str = ""

    def validate(self) -> None:
        required = {
            "work_goal_id": self.work_goal_id,
            "phase": self.phase,
            "completed_step": self.completed_step,
            "next_action": self.next_action,
            "resume_trigger": self.resume_trigger,
            "stop_reason": self.stop_reason,
            "carrier": self.carrier,
            "head": self.head,
        }
        missing = [name for name, value in required.items() if not str(value).strip()]
        if missing:
            raise ContinuityContractError(
                "missing checkpoint fields: " + ", ".join(missing)
            )
        if not _WORK_ID.fullmatch(self.work_goal_id):
            raise ContinuityContractError(
                f"invalid work_goal_id: {self.work_goal_id!r}"
            )
        if self.stop_reason not in LEGAL_STOP_REASONS:
            raise ContinuityContractError(
                f"illegal stop_reason: {self.stop_reason!r}"
            )
        if not _SHA.fullmatch(self.head):
            raise ContinuityContractError(f"invalid carrier head: {self.head!r}")

    def as_dict(self) -> dict[str, Any]:
        self.validate()
        return asdict(self)


@dataclass(frozen=True)
class ContinuityStatus:
    """Human-facing projection of one Owner/Local execution segment."""

    work_id: str
    mode: str
    capability: str
    current_segment: str
    stop_reason: str | None
    resume_trigger: str
    human_retrigger_required: bool
    checkpoint: ContinuityCheckpoint | None = None
    scheduled_runner: ScheduledRunnerStatus | None = None

    def validate(self) -> None:
        if not _WORK_ID.fullmatch(self.work_id):
            raise ContinuityContractError(f"invalid work_id: {self.work_id!r}")
        if self.mode not in LONG_TASK_MODES:
            raise ContinuityContractError(f"invalid long-task mode: {self.mode!r}")
        if self.capability not in CAPABILITY_CLASSES:
            raise ContinuityContractError(f"invalid capability: {self.capability!r}")
        if not self.current_segment.strip() or not self.resume_trigger.strip():
            raise ContinuityContractError("current_segment and resume_trigger are required")
        if self.stop_reason is not None and self.stop_reason not in LEGAL_STOP_REASONS:
            raise ContinuityContractError(
                f"illegal stop_reason: {self.stop_reason!r}"
            )
        if self.checkpoint is not None:
            self.checkpoint.validate()
        if self.scheduled_runner is not None:
            self.scheduled_runner.validate()
        if self.mode == SCHEDULED_LOCAL_RUNNER_MODE and self.scheduled_runner is None:
            raise ContinuityContractError(
                "scheduled runner mode requires scheduled_runner projection"
            )
        if self.human_retrigger_required and self.stop_reason not in {
            HUMAN_DECISION_REQUIRED,
            EXTERNAL_BLOCK,
        }:
            raise ContinuityContractError(
                "Human re-trigger is allowed only for a real Human/external gate"
            )
        if self.mode == EXTERNAL_BLOCK_MODE and self.stop_reason != EXTERNAL_BLOCK:
            raise ContinuityContractError(
                "EXTERNAL_BLOCK mode requires EXTERNAL_CAPABILITY_BLOCKED"
            )

    def as_dict(self) -> dict[str, Any]:
        self.validate()
        data = asdict(self)
        if self.checkpoint is not None:
            data["checkpoint"] = self.checkpoint.as_dict()
        return data


def build_checkpoint(
    *,
    work_goal_id: str,
    phase: str,
    completed_step: str,
    next_action: str,
    resume_trigger: str,
    stop_reason: str,
    carrier: str,
    head: str,
    evidence_ref: str = "",
) -> ContinuityCheckpoint:
    """Create and validate the only resumable checkpoint shape."""
    checkpoint = ContinuityCheckpoint(
        work_goal_id=work_goal_id,
        phase=phase,
        completed_step=completed_step,
        next_action=next_action,
        resume_trigger=resume_trigger,
        stop_reason=stop_reason,
        carrier=carrier,
        head=head,
        evidence_ref=evidence_ref,
    )
    checkpoint.validate()
    return checkpoint


def render_status(status: ContinuityStatus) -> str:
    """Render stable JSON for status projection, not lifecycle authority."""
    status.validate()
    return json.dumps(status.as_dict(), ensure_ascii=False, sort_keys=True, indent=2)


def validate_status(data: Mapping[str, Any]) -> ContinuityStatus:
    """Parse a status projection without accepting hidden or unknown fields."""
    allowed = {
        "work_id",
        "mode",
        "capability",
        "current_segment",
        "stop_reason",
        "resume_trigger",
        "human_retrigger_required",
        "checkpoint",
        "scheduled_runner",
    }
    unknown = set(data) - allowed
    if unknown:
        raise ContinuityContractError(f"unknown status fields: {sorted(unknown)}")
    checkpoint_data = data.get("checkpoint")
    checkpoint = None
    if checkpoint_data is not None:
        if not isinstance(checkpoint_data, Mapping):
            raise ContinuityContractError("checkpoint must be an object")
        checkpoint = ContinuityCheckpoint(**dict(checkpoint_data))
    runner_data = data.get("scheduled_runner")
    scheduled_runner = None
    if runner_data is not None:
        if not isinstance(runner_data, Mapping):
            raise ContinuityContractError("scheduled_runner must be an object")
        scheduled_runner = ScheduledRunnerStatus(**dict(runner_data))
    status = ContinuityStatus(
        work_id=str(data.get("work_id") or ""),
        mode=str(data.get("mode") or ""),
        capability=str(data.get("capability") or ""),
        current_segment=str(data.get("current_segment") or ""),
        stop_reason=data.get("stop_reason"),
        resume_trigger=str(data.get("resume_trigger") or ""),
        human_retrigger_required=bool(data.get("human_retrigger_required")),
        checkpoint=checkpoint,
        scheduled_runner=scheduled_runner,
    )
    status.validate()
    return status
