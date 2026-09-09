#!/usr/bin/env python3
"""#2673: read-only PACKET_EXECUTABLE_PRECHECK for one Issue.

Owner phase ends here: ``packet_executable=false`` means Developer mutation
authority is NOT released and ``allowed_next_action`` names the only legal
machine-decidable route.  This tool never mutates Work Control, PRs, branches
or Results.

Exit codes: 0 = executable, 1 = fail-closed (not executable), 2 = unreadable
facts (also fail-closed).
"""
from __future__ import annotations

import argparse
import json
import os
import sys
from typing import Any

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import native_v2  # noqa: E402
from agent_governance import packet_precheck as pp  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


def _static_ok(data: dict, control) -> tuple[bool, str]:
    try:
        expected = native_v2._static_expected_from_issue(data, control)
    except Exception:
        return False, "static-contract"
    for key in ("work_type", "product_stage", "product_version", "owner_gate",
                "parent_issue"):
        value = expected.get(key)
        if value in (None, ""):
            return False, key
    return True, ""


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--agent-id")
    parser.add_argument("--executor-profile")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    gh = native_v2._gh_json
    data = gh(["gh", "api", f"repos/{native_v2.REPO}/issues/{args.issue}"],
              f"read issue #{args.issue}")
    control, code, diag = wc.parse_work_control(str(data.get("body") or ""))
    if code != wc.WC2_OK or control is None:
        out = {"packet_executable": False,
               "machine_code": pp.CODE_STATIC_MISMATCH,
               "failed_field": "work-control",
               "allowed_next_action": pp.ACTION_OWNER_RECOVERY,
               "diagnosis": code}
        print(json.dumps(out, ensure_ascii=False))
        return 2

    static_ok, failed_field = _static_ok(data, control)
    inp = native_v2.build_resolver_input(
        args.issue,
        agent_id=args.agent_id or control.executor_profile,
        executor_profile=args.executor_profile or control.executor_profile,
        stage=wc.STAGE_PRE_CLAIM, gh_json=gh)

    main_ancestor: bool | None = None
    correction = getattr(control, "correction", None) or {}
    reviewed = str(correction.get("reviewed_head") or "").lower()
    if str(getattr(control, "mode", "") or "") == "correction" and reviewed:
        try:
            _readable, main_ancestor = native_v2.ancestry_status(
                native_v2.fetch_remote_main_sha(gh), reviewed, gh)
        except Exception:
            main_ancestor = None

    verdict = pp.evaluate_packet_executable(
        static_readable=True, static_ok=static_ok,
        static_failed_field=failed_field,
        admission_ok=bool(getattr(inp.admission, "admission_ok", True)),
        control=control, results=inp.results,
        pr_facts_readable=inp.pr_facts_readable, open_prs=inp.open_prs,
        canonical_branch=inp.canonical_branch,
        ancestry_readable=inp.ancestry_facts_readable,
        ancestry_proven=inp.ancestry_proven,
        main_ancestor_of_reviewed_head=main_ancestor)

    verdict["issue"] = args.issue
    verdict["dispatch_id"] = control.dispatch_id
    verdict["canonical_branch"] = inp.canonical_branch
    verdict["open_prs"] = [
        {"number": p.get("number"), "head_sha": p.get("head_sha"),
         "canonical": p.get("canonical") is True} for p in inp.open_prs]
    print(json.dumps(verdict, ensure_ascii=False))
    return 0 if verdict["packet_executable"] else 1


if __name__ == "__main__":
    sys.exit(main())
