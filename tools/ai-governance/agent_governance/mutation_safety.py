"""ADS V4.0 control-plane mutation safety primitives.

R5B is deliberately a decision layer. It does not perform GitHub writes and
does not replace the canonical carrier/Review/Acceptance lifecycle.
"""

from __future__ import annotations

from dataclasses import dataclass
from enum import Enum
from pathlib import PurePosixPath
from typing import Any, Mapping


class MutationDecision(str, Enum):
    ALLOW_CARRIER = "ALLOW_CARRIER"
    NO_CONTENT_DELTA = "NO_CONTENT_DELTA"
    SAME_TREE_MAIN_ADVANCE = "SAME_TREE_MAIN_ADVANCE"
    DIRECT_MAIN_SOURCE_MUTATION = "DIRECT_MAIN_SOURCE_MUTATION"
    UNAUTHORIZED_TEMP_PATH = "UNAUTHORIZED_TEMP_PATH"
    CARRIER_PROVENANCE_REQUIRED = "CARRIER_PROVENANCE_REQUIRED"


class MutationSafetyError(ValueError):
    """Raised when a mutation request cannot be evaluated safely."""


@dataclass(frozen=True)
class MutationRequest:
    """Facts needed before a control-plane source mutation is attempted."""

    target_ref: str
    path: str
    before_fingerprint: str
    after_fingerprint: str
    content_changed: bool
    carrier_pr: int | None = None
    reviewed_head: str | None = None
    explicit_history_only: bool = False
    temporary_path_authorized: bool = False

    def validate(self) -> None:
        if not self.target_ref.strip():
            raise MutationSafetyError("target_ref is required")
        if not self.path.strip():
            raise MutationSafetyError("path is required")
        if not self.before_fingerprint.strip() or not self.after_fingerprint.strip():
            raise MutationSafetyError("tree fingerprints are required")
        if self.carrier_pr is not None and self.carrier_pr <= 0:
            raise MutationSafetyError("carrier_pr must be positive")
        if bool(self.reviewed_head) != bool(self.carrier_pr):
            raise MutationSafetyError(
                "carrier_pr and reviewed_head must be supplied together"
            )


@dataclass(frozen=True)
class MutationVerdict:
    decision: MutationDecision
    reason: str
    audit: Mapping[str, Any]

    @property
    def mutates_ref(self) -> bool:
        return self.decision == MutationDecision.ALLOW_CARRIER

    def as_dict(self) -> dict[str, Any]:
        return {
            "decision": self.decision.value,
            "reason": self.reason,
            "mutates_ref": self.mutates_ref,
            "audit": dict(self.audit),
        }


def _is_temp_path(path: str) -> bool:
    parts = PurePosixPath(path.replace("\\", "/")).parts
    return any(part in {".tmp", "tmp", "temp", "__pycache__"} for part in parts)


def evaluate_mutation(request: MutationRequest) -> MutationVerdict:
    """Return a fail-closed mutation decision without performing any write.

    Normal ADS source delivery is allowed only through a reviewed carrier. The
    accepted main ref is never an ordinary editing surface.
    """
    request.validate()
    audit = {
        "target_ref": request.target_ref,
        "path": request.path,
        "before_fingerprint": request.before_fingerprint,
        "after_fingerprint": request.after_fingerprint,
        "content_changed": request.content_changed,
        "carrier_pr": request.carrier_pr,
        "reviewed_head": request.reviewed_head,
    }

    if _is_temp_path(request.path) and not request.temporary_path_authorized:
        return MutationVerdict(
            MutationDecision.UNAUTHORIZED_TEMP_PATH,
            "temporary or helper path is not authorized",
            audit,
        )

    if request.target_ref in {"main", "refs/heads/main"}:
        if not request.content_changed or (
            request.before_fingerprint == request.after_fingerprint
        ):
            return MutationVerdict(
                MutationDecision.NO_CONTENT_DELTA,
                "accepted main write has no content delta",
                audit,
            )
        if request.explicit_history_only:
            return MutationVerdict(
                MutationDecision.SAME_TREE_MAIN_ADVANCE,
                "history-only main advance is auditable but not source delivery",
                audit,
            )
        return MutationVerdict(
            MutationDecision.DIRECT_MAIN_SOURCE_MUTATION,
            "accepted main is not an ordinary source-edit surface",
            audit,
        )

    if request.before_fingerprint == request.after_fingerprint:
        return MutationVerdict(
            MutationDecision.NO_CONTENT_DELTA,
            "candidate tree is byte-identical",
            audit,
        )

    if request.carrier_pr is None or not request.reviewed_head:
        return MutationVerdict(
            MutationDecision.CARRIER_PROVENANCE_REQUIRED,
            "source delta requires canonical carrier and reviewed head",
            audit,
        )

    return MutationVerdict(
        MutationDecision.ALLOW_CARRIER,
        "source delta is bound to a canonical carrier",
        audit,
    )


def assert_carrier_mutation(request: MutationRequest) -> None:
    """Raise instead of silently accepting a non-carrier source mutation."""
    verdict = evaluate_mutation(request)
    if not verdict.mutates_ref:
        raise MutationSafetyError(
            f"{verdict.decision.value}: {verdict.reason}"
        )
