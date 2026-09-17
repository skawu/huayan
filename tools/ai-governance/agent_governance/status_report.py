"""ADS V4.0 human-facing status projections.

Reports are projections of canonical Issue/PR/Work Control/agent-result facts.
They are not a second lifecycle store, result channel, or authority.
"""

from __future__ import annotations

from dataclasses import dataclass, asdict
import json
from typing import Any

from .long_task_continuity import (
    LEGAL_STOP_REASONS,
    LONG_TASK_MODES,
    ContinuityStatus,
)


class StatusReportError(ValueError):
    """Raised for an incomplete or ambiguous human-facing report."""


@dataclass(frozen=True)
class OwnerStatusReport:
    project_status: str
    owner_completed: tuple[str, ...]
    blockers: tuple[str, ...]
    next_plan: tuple[str, ...]
    local_work_ids: tuple[str, ...]
    human_decision: str
    long_task: ContinuityStatus
    technical_trace: tuple[str, ...] = ()

    def validate(self) -> None:
        required = {
            "project_status": self.project_status,
            "human_decision": self.human_decision,
        }
        missing = [name for name, value in required.items() if not str(value).strip()]
        if missing:
            raise StatusReportError(
                "missing Owner status fields: " + ", ".join(missing)
            )
        if not isinstance(self.owner_completed, tuple):
            raise StatusReportError("owner_completed must be a tuple")
        if not isinstance(self.blockers, tuple):
            raise StatusReportError("blockers must be a tuple")
        if not isinstance(self.next_plan, tuple) or not self.next_plan:
            raise StatusReportError("next_plan must contain at least one item")
        if not isinstance(self.local_work_ids, tuple):
            raise StatusReportError("local_work_ids must be a tuple")
        self.long_task.validate()
        if self.long_task.stop_reason not in (None, *LEGAL_STOP_REASONS):
            raise StatusReportError("illegal long-task stop reason")

    def as_dict(self) -> dict[str, Any]:
        self.validate()
        data = asdict(self)
        data["long_task"] = self.long_task.as_dict()
        return data


@dataclass(frozen=True)
class AgentStatusReport:
    ads_health: str
    local_work_id: str
    task_status: str
    issue_pr_packet: str
    current_goal: str
    completed_work: tuple[str, ...]
    validation: str
    blocker: str
    owner_pointer: str
    next_permitted_step: str
    long_task: ContinuityStatus
    technical_trace: tuple[str, ...] = ()

    def validate(self) -> None:
        values = {
            "ads_health": self.ads_health,
            "local_work_id": self.local_work_id,
            "task_status": self.task_status,
            "issue_pr_packet": self.issue_pr_packet,
            "current_goal": self.current_goal,
            "validation": self.validation,
            "blocker": self.blocker,
            "owner_pointer": self.owner_pointer,
            "next_permitted_step": self.next_permitted_step,
        }
        missing = [name for name, value in values.items() if not str(value).strip()]
        if missing:
            raise StatusReportError(
                "missing Agent status fields: " + ", ".join(missing)
            )
        if not isinstance(self.completed_work, tuple):
            raise StatusReportError("completed_work must be a tuple")
        self.long_task.validate()
        if self.local_work_id != self.long_task.work_id:
            raise StatusReportError(
                "local_work_id must equal the continuity work_id"
            )

    def as_dict(self) -> dict[str, Any]:
        self.validate()
        data = asdict(self)
        data["long_task"] = self.long_task.as_dict()
        return data


def render_owner_status(report: OwnerStatusReport) -> str:
    """Render an ordered, inspectable Owner projection."""
    return json.dumps(report.as_dict(), ensure_ascii=False, sort_keys=False, indent=2)


def render_agent_status(report: AgentStatusReport) -> str:
    """Render an ordered, inspectable Local Agent projection."""
    return json.dumps(report.as_dict(), ensure_ascii=False, sort_keys=False, indent=2)


def validate_report_payload(payload: dict[str, Any]) -> None:
    """Reject fixed-lane/ordinal executor semantics in human-facing output."""
    text = json.dumps(payload, ensure_ascii=False)
    forbidden = (
        "Agent A",
        "Agent B",
        "Agent 1",
        "Agent 2",
        "lane A",
        "lane B",
        "primary Agent",
        "secondary Agent",
    )
    if any(item in text for item in forbidden):
        raise StatusReportError(
            "fixed executor lane aliases are forbidden; use opaque work identity"
        )
