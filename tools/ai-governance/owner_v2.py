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

    #2687 R2: the scan is **page-bounded in both phases** rather than
    Issue-count bounded.

    Phase 1 reads one page-bounded OPEN-Issue snapshot; the list payload already
    carries ``body``, so Work Control state, dispatch identity and static
    ownership are derived WITHOUT any per-Issue detail GET.  (The previous
    implementation issued one ``read_issue`` per open Issue.)

    Phase 2 reads task comments ONLY for Issues that can actually produce a
    pending action, i.e. Issues whose Work Control is a real Native-v2 control.
    Issues that merely have no Work Control -- typically most of the open
    queue -- are settled in phase 1 and never cost a comment read.

    ``max_comment_reads`` optionally caps phase 2; exceeding it fails closed
    rather than silently returning a partial pool.
    """
    items: list[OwnerItem] = []
    actionable: list[tuple[int, Any, Any, dict]] = []

    # ---- phase 1: batched facts, zero per-Issue detail GETs -------------- #
    snapshot = _open_issue_pages(gh_json)
    for entry in snapshot:
        if not isinstance(entry, dict) or "pull_request" in entry:
            continue  # PRs are not tasks
        issue = int(entry.get("number"))
        body = str(entry.get("body") or "")
        control, code, _diag = wc.parse_work_control(body)
        if code != wc.WC2_OK or control is None:
            continue  # not a Native-v2 task (or fail-closed at resolver time)
        ownership = roles.parse_static_ownership(body)
        actionable.append((issue, control, ownership, entry))

    # ---- phase 2: staged exact reads, only for actionable tasks ---------- #
    if (max_comment_reads is not None
            and len(actionable) > int(max_comment_reads)):
        raise OwnerScanError(
            f"owner intake comment reads {len(actionable)} exceed the bound "
            f"{int(max_comment_reads)}")
    for issue, control, ownership, _entry in actionable:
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


def _open_issue_pages(gh_json, *, per_page: int = 100) -> list[dict]:
    """Read every OPEN Issue page, refusing a partial snapshot.

    Bounded by ``MAX_INVENTORY_PAGES`` and by monotonic cursor advance; a
    repeated page means the cursor is not moving and fails closed rather than
    looping forever or returning a truncated pool as if it were complete.
    """
    import native_v2 as nv2
    out: list[dict] = []
    seen: set[str] = set()
    page = 1
    while True:
        if page > MAX_INVENTORY_PAGES:
            raise OwnerScanError(
                f"open issue enumeration exceeded {MAX_INVENTORY_PAGES} pages")
        batch = gh_json(
            ["gh", "api", "--method", "GET",
             f"{nv2.open_issue_inventory_endpoint()}&page={page}"],
            f"open issues p{page}")
        if not isinstance(batch, list):
            raise OwnerScanError(f"open issue page {page} unreadable")
        if not batch:
            return out
        signature = "|".join(str((item or {}).get("number")) for item in batch)
        if signature in seen:
            raise OwnerScanError(
                f"open issue page {page} repeated; cursor not advancing")
        seen.add(signature)
        out.extend(item for item in batch if isinstance(item, dict))
        if len(batch) < per_page:
            return out
        page += 1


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
