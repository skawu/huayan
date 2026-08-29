"""Shared GitHub-shaped fixtures for the #2399 V3 focused tests."""
from __future__ import annotations

from typing import Any, Dict, List, Optional


def od_payload(**overrides) -> Dict[str, Any]:
    payload = {
        "schema_version": 1,
        "work_goal_id": "WG-1",
        "issue": 1,
        "package_id": "PKG-1",
        "state": "ready",
        "priority": "P0",
        "queue_order": 1,
        "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim",
        "owner_gate": "approved",
        "max_rounds": 1,
        "current_round": 1,
        "dispatch_epoch": "epoch-1",
        "planned_exit": "completed",
    }
    payload.update(overrides)
    return payload


def dr_payload(**overrides) -> Dict[str, Any]:
    payload = {
        "schema_version": 1,
        "work_goal_id": "WG-1",
        "issue": 1,
        "dispatch_epoch": "epoch-1",
        "agent_id": "agent-a",
        "claim_id": "claim-1",
        "lifecycle": "claimed",
        "last_progress_at": "2026-08-29T00:00:00+00:00",
        "active_branch": None,
        "active_pr": None,
        "head_sha": None,
        "dispatch_suppression": "none",
        "suppression_reason": None,
        "no_op_count": 0,
        "no_op_fingerprint": None,
        "result_state": "active",
    }
    payload.update(overrides)
    return payload


def ca_payload(**overrides) -> Dict[str, Any]:
    payload = {
        "schema_version": 1,
        "work_goal_id": "WG-1",
        "issue": 1,
        "dispatch_epoch": "epoch-1",
        "correction_round": 2,
        "canonical_branch": "chore/agent-assets-1",
        "pr": 10,
        "reviewed_head": "a" * 40,
        "authority_state": "active",
        "published_from_review": "review-1",
        "supersedes_authority_id": None,
        "issued_at": "2026-08-29T00:00:00+00:00",
    }
    payload.update(overrides)
    return payload


class FakeGitHub:
    """GitHub-shaped adapter: in-memory issue body + claim/PR probes."""

    def __init__(self, issue: int, body: str = ""):
        self.issue = issue
        self._body = body
        self.write_count = 0
        self.claim_is_current = True
        self.corrupt_after_write = False
        self.concurrent_edit_after_read = False   # simulate a concurrent actor
        self._read_count = 0
        self.intercept_write = None            # optional callable(issue, body)
        self.pr_head_after_write: Optional[str] = None
        self.open_prs: List[Dict[str, Any]] = []

    # -- transport surface ---------------------------------------------------
    def read_issue(self, issue: int) -> str:
        assert issue == self.issue
        self._read_count += 1
        if self.concurrent_edit_after_read and self._read_count >= 2:
            # A concurrent actor edits the body inside the read/write window.
            self._body = self._body + "\n<!-- concurrent unrelated edit -->\n"
            self.concurrent_edit_after_read = False
        return self._body

    def write_issue(self, issue: int, body: str) -> Dict[str, Any]:
        assert issue == self.issue
        self.write_count += 1
        if self.intercept_write is not None:
            self.intercept_write(issue, body)
        if self.pr_head_after_write is not None:
            self.open_prs = [
                {**pr, "head_sha": self.pr_head_after_write}
                for pr in self.open_prs]
        self._body = body
        if self.corrupt_after_write:
            self._body = body + "\n<!-- post-write concurrent edit -->\n"
        return {"ok": True}

    def verify_live_claim(self, issue: int, claim: Dict[str, Any]) -> bool:
        return bool(self.claim_is_current and claim.get("claim_id")
                    and claim.get("agent_id") and claim.get("package_id"))

    def read_canonical_pr_head(self, branch: str) -> List[Dict[str, Any]]:
        return [dict(pr) for pr in self.open_prs]

    # -- fixture helpers ------------------------------------------------------
    def append_body(self, text: str) -> None:
        self._body = self._body + text

    def concurrent_runtime_write(self, issue: int, body: str) -> None:
        from agent_governance import carriers as C
        marker = C.DEVELOPER_RUNTIME_MARKER
        # Simulate another actor appending a DIFFERENT runtime payload right
        # after our write lands (read/write window drift).
        self._body = body + "\n" + C.carrier_block_text(
            marker, dr_payload(agent_id="agent-b", claim_id="claim-other"))
