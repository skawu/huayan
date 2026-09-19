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

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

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
    """#2673 blocker 4: one canonical parser compares all execution-relevant
    Issue static facts against the current Work Control.  Any drift yields
    ``PACKET-STATIC-MISMATCH`` with the exact field.
    """
    body = str((data or {}).get("body") or "")

    def line_value(marker: str) -> str | None:
        for line in body.splitlines():
            stripped = line.strip().lstrip("-").strip()
            if stripped.startswith(marker):
                value = stripped[len(marker):].strip().strip("`").strip()
                return value or None
        return None

    try:
        expected = native_v2._static_expected_from_issue(data, control)
    except Exception:
        return False, "static-contract-unreadable"

    # --- execution-relevant markers (normalized) -------------------------
    def norm(s):
        return " ".join(str(s or "").strip().split()).lower()

    static_owner_gate = norm(line_value("Owner Gate:"))

    checks = {
        "work_type": (expected.get("work_type"),
                      {"existence": True}),
        "product_stage": (expected.get("product_stage"),
                          {"existence": True}),
        "product_version": (expected.get("product_version"),
                            {"existence": True}),
        "parent_issue": (expected.get("parent_issue"),
                         {"existence": True}),
        "owner_gate": (static_owner_gate,
                       {"eq": norm(control.owner_gate),
                        "exists_in": ("not-required", "approved")}),
        "work_goal_id": (norm(line_value("Work Goal ID:") or
                              line_value("Work Goal Id:") or
                              line_value("Work Goal:")),
                         {"eq": norm(control.work_goal_id)}),
        "package_id": (norm(line_value("Package ID:") or
                            line_value("Package:")),
                       {"eq": norm(control.package_id)}),
        "priority": (norm(line_value("Priority:")),
                     {"eq": norm(control.priority)}),
        "max_rounds": (str(line_value("Max Rounds:") or "").strip(),
                       {"eq": str(int(control.max_rounds))}),
        "execution_role": (norm(line_value("Execution Role:")),
                           {"contains": norm(control.executor_profile)}),
    }

    for field, (value, rule) in checks.items():
        if rule.get("existence") and value in (None, ""):
            return False, field
        if rule.get("eq") and norm(value) != rule["eq"]:
            return False, field
        if rule.get("contains") and rule["contains"] not in norm(value):
            return False, field
    if checks["owner_gate"][1]["exists_in"] and \
            norm(checks["owner_gate"][0]) not in ("not-required", "approved"):
        return False, "owner_gate"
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
