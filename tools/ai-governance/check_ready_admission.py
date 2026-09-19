#!/usr/bin/env python3
"""Ready Admission Gate CLI (TD19-WBS08-01, Issue #2338).

Single machine entry: mechanically prove that a state=ready execution package
is admitted to the canonical Project exactly once with matching Owner-defined
facts BEFORE the first task-branch tracked write. Both Explicit Task Mode and
Self-discovery Mode consume this same gate in Preflight.

Facts come from canonical GitHub surfaces only (Issue body expectations +
Project GraphQL readback); any unreadable/ambiguous fact fails closed with a
stable GATE code. This CLI is read-only: it never mutates the Project and
never promotes a package state.

Exit codes:
  0  admission PASS (GATE0)
  1  admission BLOCK (GATE161..GATE168)
  2  usage / unreadable Owner expectations
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.diagnostics import Reporter  # noqa: E402
from agent_governance.github_store import make_gh_cmd  # noqa: E402
from agent_governance.ready_admission import (  # noqa: E402
    ReadyAdmissionError,
    collect_project_admission,
    evaluate_ready_admission,
    parse_expected_from_issue,
)


# Keep the injectable function seam used by focused tests, but delegate all
# production subprocess policy to the canonical Store transport.
_gh = make_gh_cmd()


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="check_ready_admission",
        description="Ready Admission Gate (fail-closed, read-only).",
    )
    parser.add_argument("--issue", type=int, required=True,
                        help="Issue number of the execution package")
    parser.add_argument("--project-number", type=int, default=2,
                        help="canonical Project number (default: 2)")
    parser.add_argument("--repo", default="skawu/huayan",
                        help="owner/repo carrying the Issue")
    parser.add_argument("--owner", default="skawu",
                        help="GraphQL owner login (repository owner)")
    parser.add_argument("--owner-kind", default="user", choices=["user", "org"],
                        help="(reserved) Project owner kind")
    parser.add_argument("--field-work-type", default=None,
                        help="Project field title for Work Type (default per Owner baseline)")
    parser.add_argument("--field-product-stage", default=None,
                        help="Project field title for Product Stage")
    parser.add_argument("--field-product-version", default=None,
                        help="Project field title for Product Version")
    parser.add_argument("--json", action="store_true", help="emit JSON receipt")
    args = parser.parse_args(argv)

    reporter = Reporter()
    reporter.begin("ready admission", stream=sys.stderr)
    reporter.phase(f"read issue={args.issue}")
    rc, out, err = _gh(
        ["gh", "api", f"repos/{args.repo}/issues/{args.issue}"]
    )
    if rc != 0:
        reason = (err or out or "gh failed").strip()
        reporter.error("GATE161", f"issue read failed: {reason}")
        reporter.finish(stream=sys.stderr)
        print(f"BLOCK [GATE161] issue read failed: {reason}")
        return 1
    try:
        issue_data = json.loads(out)
    except json.JSONDecodeError as exc:
        reporter.error("GATE161", f"issue payload invalid JSON: {exc}")
        reporter.finish(stream=sys.stderr)
        print(f"BLOCK [GATE161] issue payload invalid JSON: {exc}")
        return 1

    try:
        expected = parse_expected_from_issue(issue_data)
    except ReadyAdmissionError as exc:
        # Owner expectations unreadable is a usage-level failure: the gate
        # cannot even know what to compare against (needs-decision).
        reporter.error("GATE161", str(exc))
        reporter.finish(stream=sys.stderr)
        print(f"BLOCK [GATE161] {exc}")
        return 2

    field_titles = {
        key[6:].replace("-", "_"): value
        for key, value in (
            ("field_work_type", args.field_work_type),
            ("field_product_stage", args.field_product_stage),
            ("field_product_version", args.field_product_version),
        ) if value
    }
    reporter.phase(f"read project admission issue={args.issue}")
    try:
        facts = collect_project_admission(
            args.issue, args.project_number,
            parent_issue=expected.parent_wbs_number,
            repo=args.repo,
            gh_cmd=_gh, owner=args.owner, owner_kind=args.owner_kind,
            field_titles=field_titles,
        )
    except ReadyAdmissionError as exc:
        reporter.error("GATE161", str(exc))
        reporter.finish(stream=sys.stderr)
        if args.json:
            print(json.dumps({
                "ok": False, "code": "GATE161", "reason": str(exc),
                "evidence": {"issue": args.issue,
                             "project_number": args.project_number},
            }, ensure_ascii=False))
        else:
            print(f"BLOCK [GATE161] {exc}")
        return 1

    decision = evaluate_ready_admission(facts, expected)
    if args.json:
        print(json.dumps(decision, ensure_ascii=False, indent=2))
    else:
        verdict = "PASS" if decision["ok"] else "BLOCK"
        print(f"{verdict} [{decision['code']}] {decision['reason']}")
    if decision["ok"]:
        reporter.info("GATE0", decision["reason"])
    else:
        reporter.error(str(decision["code"]), decision["reason"])
    reporter.finish(stream=sys.stderr)
    return 0 if decision["ok"] else 1


if __name__ == "__main__":
    sys.exit(main())
