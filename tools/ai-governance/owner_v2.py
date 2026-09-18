#!/usr/bin/env python3
"""Owner work-pool scanner + Pending Intake (RB-04, read-only).

ONE read-only projection of the same canonical work pool. It NEVER mutates
state, runs live E2E, or derives Authority from PR state or agent identity.
Pending Intake order (frozen): current Result requiring action OR WC
blocked/needs-decision OR waiting-review without exact disposition — consumed
only by an exact, non-conflicting disposition.
"""
from __future__ import annotations

import sys
from dataclasses import asdict, dataclass, field
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import acceptance_decision  # noqa: E402
import native_v2_roles as roles  # noqa: E402
import owner_disposition  # noqa: E402
from agent_governance import repository_profile  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

# #2687 R2: identity comes from the single governance profile, not a literal.
REPO = repository_profile.repository()


class OwnerScanError(RuntimeError):
    pass


@dataclass
class OwnerItem:
    issue: int
    work_goal_id: str
    package_id: str
    dispatch_id: str
    state: str
    # static ownership projection (Issue contract, never agent-asserted)
    primary_responsible_role: str | None = None
    acceptance_role: str | None = None
    execution_role: str | None = None
    # pending intake facts
    pending_action: str | None = None
    pending_reason: str | None = None
    result_id: str | None = None
    result_status: str | None = None
    active_pr: int | None = None
    head_sha: str | None = None
    disposition_next_stage: str | None = None
    details: dict = field(default_factory=dict)

    def as_dict(self) -> dict[str, Any]:
        return asdict(self)


def scan(gh_json: Callable[[list[str], str], Any],
         read_issue: Callable[[int], dict],
         read_comments: Callable[[int], list[dict]],
         *,
         max_comment_reads: int | None = None) -> list[OwnerItem]:
    """Read-only scan of OPEN task Issues carrying an exactly-one WC.

    #2687 R2: the scan is **page/batch bounded rather than Issue-count
    bounded**, in two stages.

    **Stage 1 -- candidate projection from the list payload only.**  One
    page-bounded OPEN-Issue snapshot already carries each Issue ``body``, so the
    Work Control is parsed from it and a *projection* decides which Issues can
    possibly require Owner action.  No per-Issue detail GET is ever issued.

    **Stage 2 -- exact comment reads for the bounded small set only.**  Comment
    facts (claims / Results / dispositions / acceptance decisions) are read only
    for projected candidates.  Issues that are already settled by their control
    state -- e.g. a terminal state, or a state that never routes to this Owner
    loop -- are never read at all, so a large pool of settled Native-v2 tasks
    does not grow one remote comment read per task.

    ``max_comment_reads`` optionally caps stage 2; exceeding it fails closed
    rather than silently returning a partial pool.
    """
    items: list[OwnerItem] = []
    candidates: list[tuple[int, Any, Any, dict]] = []

    # ---- stage 1: batched candidate projection, zero detail GETs --------- #
    snapshot = _open_issue_pages(gh_json)
    for entry in snapshot:
        if not isinstance(entry, dict) or "pull_request" in entry:
            continue  # PRs are not tasks
        issue = int(entry.get("number"))
        body = str(entry.get("body") or "")
        control, code, _diag = wc.parse_work_control(body)
        if code != wc.WC2_OK or control is None:
            continue  # not a Native-v2 task (or fail-closed at resolver time)
        if not _may_require_owner_action(control):
            continue  # settled by control state alone; no comment read needed
        ownership = roles.parse_static_ownership(body)
        candidates.append((issue, control, ownership, entry))

    # ---- stage 2: staged exact reads, only for projected candidates ------ #
    if (max_comment_reads is not None
            and len(candidates) > int(max_comment_reads)):
        raise OwnerScanError(
            f"owner intake comment reads {len(candidates)} exceed the bound "
            f"{int(max_comment_reads)}")
    for issue, control, ownership, _entry in candidates:
        comments = read_comments(issue)
        claim_readable, claims = _extract_claims(comments)
        result_readable, results = _extract_results(comments)
        disp_readable, dispositions = owner_disposition.parse_dispositions(comments)
        acc_readable, decisions = acceptance_decision.parse_decisions(comments)
        if not (claim_readable and result_readable and disp_readable
                and acc_readable):
            raise OwnerScanError(f"#{issue} fact records unreadable")
        result, conflict = wc.current_result(results, control.dispatch_id)
        if conflict:
            raise OwnerScanError(f"#{issue} {conflict}")
        item = OwnerItem(issue=issue, work_goal_id=control.work_goal_id,
                         package_id=control.package_id,
                         dispatch_id=control.dispatch_id, state=control.state,
                         **ownership)
        if control.state in wc.DECISION_SOURCES:
            item.pending_action = "decision"
            item.pending_reason = f"WC state={control.state}"
        elif result is not None:
            item.result_id = str(result.get("result_id"))
            item.result_status = str(result.get("status"))
            item.active_pr = result.get("active_pr")
            item.head_sha = result.get("head_sha")
            if item.result_status == wc.RESULT_WAITING_REVIEW:
                consumed = None
                if item.head_sha:
                    consumed = owner_disposition.consume_generation(
                        {"result_id": item.result_id,
                         "head_sha": item.head_sha}, dispositions)
                if consumed is None:
                    # review/acceptance still pending on the routed owner
                    already = None
                    if item.head_sha:
                        already = acceptance_decision.decision_for(
                            {"result_id": item.result_id,
                             "head_sha": item.head_sha,
                             "active_pr": item.active_pr}, decisions)
                    if already is None:
                        item.pending_action = "review"
                        item.pending_reason = "waiting-review without decision"
            else:
                item.pending_action = "decision"
                item.pending_reason = f"Result status={item.result_status}"
            if item.head_sha:
                try:
                    consumed = owner_disposition.consume_generation(
                        {"result_id": item.result_id, "head_sha": item.head_sha},
                        dispositions)
                    item.disposition_next_stage = (consumed or {}).get("next_stage")
                except owner_disposition.DispositionError as exc:
                    raise OwnerScanError(f"#{issue} {exc}")
        items.append(item)
    return items


#: Hard page cap for the bounded OPEN-Issue walk (shared with the queue reader).
MAX_INVENTORY_PAGES = 200


def _may_require_owner_action(control) -> bool:
    """Stage-1 projection: can this control possibly need Owner action?

    The projection is deliberately *conservative in the reading direction*: it
    may return True for a task that turns out to need nothing, but it must never
    return False for a task that could require action -- otherwise a pending
    Owner item would be silently skipped.

    Settled by the control alone (never needs this Owner loop, so no comment
    facts are read):

    * terminal states (``completed`` / ``cancelled`` / ``superseded``) -- the
      task has reached its final lifecycle state and no further decision exists.

    Everything else is projected as a candidate:

    * ``blocked`` / ``needs-decision`` -- the dedicated Owner decision sources;
    * ``ready`` -- may carry a ``waiting-review`` Result awaiting review, which
      is exactly the pending-action case this scan exists to surface.

    The control state is available from the list payload, so this projection
    costs no additional remote read.
    """
    state = str(getattr(control, "state", "") or "")
    if state in wc.TERMINAL_STATES:
        return False
    return True


def _open_issue_pages(gh_json, *, per_page: int = 100) -> list[dict]:
    """Read every OPEN Issue page, refusing a partial snapshot.

    #2687 R2: delegated to the ONE canonical paginator (cursor-advance proof and
    hard page/item caps in one place) instead of a per-caller loop.
    """
    import native_v2 as nv2
    from agent_governance import github_store as _gs

    # ``open_issue_inventory_endpoint()`` already carries ``state=open`` and a
    # ``per_page`` seed; normalise it to a bare endpoint plus the open filter so
    # the pager can append its own query parameters.
    endpoint = f"repos/{nv2.REPO}/issues?state=open"
    try:
        pages = _gs.paginate(
            gh_json, ["gh", "api", "--method", "GET", endpoint],
            "owner intake inventory", per_page=per_page,
            page_flag=_gs.FLAG_QUERY,
            policy=_gs.TransportPolicy(max_pages=MAX_INVENTORY_PAGES))
    except _gs.GitHubStoreError as exc:
        raise OwnerScanError(str(exc)) from exc
    return [item for batch in pages for item in batch]


def _extract_claims(comments):
    import self_discovery_core as sdc
    return sdc.extract_claim_v2_facts(comments)


def _extract_results(comments):
    import self_discovery_core as sdc
    return sdc.extract_result_v2_facts(comments)


def pending_intake(role: str, items: list[OwnerItem]) -> list[OwnerItem]:
    """Items whose pending action the invoked role OWNS (exact field check)."""
    intake = []
    for item in items:
        if not item.pending_action:
            continue
        if roles.action_authorized(role, item.pending_action, {
                "primary_responsible_role": item.primary_responsible_role,
                "acceptance_role": item.acceptance_role,
                "execution_role": item.execution_role}):
            intake.append(item)
    return intake


def wbs_closure_projection(parent_issue: int,
                           children: list[OwnerItem]) -> dict[str, Any]:
    """Read-only parent/WBS closure projection (RB-05, #2578 packet).

    A parent is closable ONLY when every child is terminal AND the children's
    pending Owner intake is clear. Read-only: this derives nothing and
    mutates nothing — closure itself remains an Owner action.
    """
    from agent_governance.work_control_v2 import TERMINAL_STATES
    terminal = bool(children) and all(
        item.state in TERMINAL_STATES for item in children)
    pending = [item for item in children if item.pending_action]
    return {
        "parent_issue": int(parent_issue),
        "children": len(children),
        "all_terminal": terminal,
        "pending_intake": len(pending),
        "closable": terminal and not pending,
    }


def main(argv: list[str] | None = None) -> int:
    import argparse
    import json
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--role", required=True)
    p.add_argument("--max-comment-reads", type=int, default=None,
                   help="fail closed if more actionable tasks than this")
    args = p.parse_args(argv)
    import native_v2 as nv2
    items = scan(nv2._gh_json,
                 lambda i: nv2.read_issue(i, nv2._gh_json),
                 lambda i: nv2.fetch_comments(i, nv2._gh_json),
                 max_comment_reads=args.max_comment_reads)
    intake = pending_intake(args.role, items)
    print(json.dumps({"ok": True, "pending_intake": [i.as_dict() for i in intake],
                      "pool_size": len(items)}, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
