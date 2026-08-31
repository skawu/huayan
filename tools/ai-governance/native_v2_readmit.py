#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""S2-B6 bounded Owner-only legacy re-admission / static normalization.

Owner Decision `5476728479` (issue #2552): OPEN pre-V3 Atomic Tasks that the
v1 migration adapter cannot consume without falsifying their static facts (e.g.
#2199 shape: historical ``Parent: #N`` alias, no canonical execution block) may
be re-admitted through THIS adapter only.  Rules frozen by that decision:

1. eligibility: an OPEN pre-V3 Atomic Task explicitly selected by the Owner for
   re-admission (a live Owner decision comment on the task).  Never a generic
   Developer fallback.
2. inputs: the complete current Issue body + the live native parent + the
   canonical Project item/fields + referenced implementation/architecture
   authority (all read live, nothing cached).
3. derived facts: only what those sources mechanically support.  Historical
   aliases such as ``Parent: #N`` may be normalized to an internal generic
   parent reference -- their semantic type is never invented.
4. unprovable WorkType / Stage / Version / Owner Gate / execution role /
   Developer Closure / hierarchy -> ``BLOCK(re-admission-required)`` with ZERO
   mutation.
5. where facts are provable the adapter emits the canonical admission input
   (the five static contract lines + the execution block) for the Owner to
   apply to the SAME Issue authoring surface.  The adapter itself never writes
   Work Control v2 and requires no v1 executable authority.
6. after re-admission the task runs the ordinary Native-v2 Queue / Resolver /
   Claim / workspace / Result path.
7. this adapter is transition/Owner input only -- never an ordinary Developer
   fallback.

CLI::

    python tools/ai-governance/native_v2_readmit.py --issue 2199 \
        --owner-dispatch <comment_id> [--json]

Exit codes: 0 = provable (canonical admission input emitted), 1 =
``BLOCK(re-admission-required)`` or ineligible (zero mutation), 2 = transport.
"""
from __future__ import annotations

import argparse
import json
import re
import sys
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import transport_taxonomy as tt  # noqa: E402

FULL_REPO = "skawu/huayan"
#: Frozen Owner-decision phrase that proves explicit Owner selection.
OWNER_DISPATCH_PHRASE = "legacy re-admission"
#: Historical authoring alias that may be normalized (semantic type NOT
#: invented -- the normalization target is the live native parent).
HISTORICAL_PARENT_ALIAS = "Parent:"
DEVELOPER_EXECUTION_ROLE = "HR-DEV-01"
DEVELOPER_CLOSURE_STATEMENT = "Result v2 / waiting-review"
BLOCK_CODE = "re-admission-required"


class ReadmitError(RuntimeError):
    """Transport/tooling failure while deriving re-admission facts."""


def _gh_json(gh_json_fn: Callable[[list[str]], Any], cmd: list[str],
             context: str) -> Any:
    try:
        return gh_json_fn(cmd)
    except tt.TRANSPORT_EXCEPTIONS as exc:
        raise ReadmitError(f"{tt.TRANSPORT_BLOCK_CODE}: {context}: {exc}") from exc


def _fetch_comment(gh_json_fn, comment_id: int) -> dict[str, Any] | None:
    value = _gh_json(gh_json_fn, ["api", f"repos/{FULL_REPO}/issues/comments/{int(comment_id)}"],
                     f"owner dispatch comment {comment_id}")
    return value if isinstance(value, dict) else None


def _fetch_issue(gh_json_fn, issue: int) -> dict[str, Any]:
    payload = _gh_json(gh_json_fn, ["api", f"repos/{FULL_REPO}/issues/{int(issue)}"],
                       f"issue #{issue}")
    if not isinstance(payload, dict):
        raise ReadmitError(f"issue #{issue} unreadable")
    return payload


def _unique_line(body: str, key: str) -> str | None:
    values = [line.split(":", 1)[1].strip() for line in body.splitlines()
              if line.strip().startswith(key)]
    if len(values) == 1 and values[0]:
        return values[0]
    return None


def _historical_parent_alias(body: str) -> int | None:
    """Read the historical ``Parent: #N`` alias WITHOUT inventing semantics."""
    values: list[int] = []
    for line in body.splitlines():
        if line.strip().startswith(HISTORICAL_PARENT_ALIAS):
            found = re.findall(r"#?(\d+)", line)
            if len(found) == 1:
                values.append(int(found[0]))
    return values[0] if len(values) == 1 else None


def _project_admission(gh_json_fn, issue: int) -> dict[str, Any]:
    """Read the canonical Project item/fields for the task (exactly once)."""
    query = ("query($o:String!,$r:String!,$n:Int!){repository(owner:$o,name:$r){"
             "issue(number:$n){projectItems(first:10){nodes{project{number} "
             "wt: fieldValueByName(name:\"WorkType\"){... on "
             "ProjectV2ItemFieldSingleSelectValue{name}} "
             "ps: fieldValueByName(name:\"ProductStage\"){... on "
             "ProjectV2ItemFieldSingleSelectValue{name}} "
             "pv: fieldValueByName(name:\"产品版本\"){... on "
             "ProjectV2ItemFieldTextValue{text}} "
             "pr: fieldValueByName(name:\"优先级\"){... on "
             "ProjectV2ItemFieldSingleSelectValue{name}}}}}}}")
    payload = _gh_json(gh_json_fn,
                       ["api", "graphql",
                        "-f", f"query={query}",
                        "-f", "o=skawu", "-f", "r=huayan", "-F", f"n={issue}"],
                       f"Project admission for #{issue}")
    data = (payload.get("data") or {}).get("repository", {}).get("issue") or {}
    nodes = [n for n in (data.get("projectItems") or {}).get("nodes", [])
             if (n.get("project") or {}).get("number") == 2]
    if len(nodes) != 1:
        return {"item_count": len(nodes)}

    def pick(node: dict[str, Any], key: str) -> str | None:
        value = node.get(key) or {}
        return value.get("name") or value.get("text")

    node = nodes[0]
    return {
        "item_count": 1,
        "work_type": pick(node, "wt"),
        "product_stage": pick(node, "ps"),
        "product_version": pick(node, "pv"),
        "priority": pick(node, "pr"),
    }


def derive_readmission(issue: int, *, owner_dispatch_comment_id: int,
                       gh_json_fn: Callable[[list[str]], Any]) -> dict[str, Any]:
    """Derive the re-admission facts for one Owner-selected pre-V3 task.

    Zero mutation: this function only reads and derives.  Provable facts yield
    the canonical admission input; anything unprovable yields
    ``BLOCK(re-admission-required)``.  Transport/tooling failures are
    classified by the S2-B7 taxonomy and never impersonate an Owner verdict.
    """
    try:
        return _derive(issue, owner_dispatch_comment_id=owner_dispatch_comment_id,
                       gh_json_fn=gh_json_fn)
    except ReadmitError as exc:
        report = tt.classify(exc)
        report.update({"ok": False, "blocked": True, "zero_mutation": True,
                       "issue": issue})
        return report


def _derive(issue: int, *, owner_dispatch_comment_id: int,
            gh_json_fn: Callable[[list[str]], Any]) -> dict[str, Any]:
    # eligibility 1: explicit Owner selection on the task itself
    dispatch = _fetch_comment(gh_json_fn, owner_dispatch_comment_id)
    if dispatch is None:
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": f"Owner dispatch comment {owner_dispatch_comment_id} "
                          f"unreadable; zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN}
    if OWNER_DISPATCH_PHRASE not in str(dispatch.get("body") or "").lower():
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "Owner dispatch comment does not declare a "
                          f"{OWNER_DISPATCH_PHRASE!r} decision; zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN}
    dispatch_target = re.findall(r"#(\d+)", str(dispatch.get("body") or ""))
    if dispatch_target and int(dispatch_target[0]) != int(issue):
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "Owner dispatch comment targets a different Issue; "
                          "zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN}

    issue_data = _fetch_issue(gh_json_fn, issue)
    body = str(issue_data.get("body") or "")
    if issue_data.get("state") != "open":
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "task Issue is not OPEN; zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN}
    # eligibility: pre-V3 shape -- no canonical v1 execution block, no Work
    # Control v2 (an already-admitted task needs no re-admission).
    if "huayan-execution:v1" in body:
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "task already carries a canonical v1 execution block "
                          "(use the ordinary v1 migration adapter); zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN}
    if "huayan_work_control" in body:
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "task already carries Work Control v2; zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN}

    historical_parent = _historical_parent_alias(body)
    live_parent = (issue_data.get("parent") or {}).get("number")
    normalizations: list[str] = []
    if historical_parent is not None and live_parent is not None:
        normalizations.append(
            f"historical {HISTORICAL_PARENT_ALIAS} #{historical_parent} "
            f"normalized to the live native parent #{live_parent} (generic "
            "parent reference; semantic type taken from live hierarchy, "
            "not invented)")

    admission = _project_admission(gh_json_fn, issue)
    if admission.get("item_count") != 1:
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "canonical Project item missing/duplicate; zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN,
                "project_admission": admission}

    owner_gate = _unique_line(body, "Owner Gate:")
    execution_role = _unique_line(body, "Execution Role:")
    developer_closure = _unique_line(body, "Developer Closure:")
    work_type = admission.get("work_type")
    product_stage = admission.get("product_stage")
    product_version = admission.get("product_version")
    unprovable = [name for name, value in (
        ("WorkType", work_type), ("Product Stage", product_stage),
        ("Product Version", product_version), ("Owner Gate", owner_gate),
        ("Execution Role", execution_role),
        ("Developer Closure", developer_closure),
        ("native parent", live_parent)) if not value]
    if unprovable:
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "unprovable static facts: " + ", ".join(unprovable)
                          + "; zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN,
                "project_admission": admission,
                "normalizations": normalizations}
    if execution_role != DEVELOPER_EXECUTION_ROLE or \
            developer_closure != DEVELOPER_CLOSURE_STATEMENT:
        return {"ok": False, "code": BLOCK_CODE, "blocked": True,
                "reason": "execution role / Developer Closure do not match the "
                          "canonical Native-v2 closure contract; zero mutation",
                "owner_gate_fact_state": tt.OWNER_GATE_UNKNOWN,
                "project_admission": admission,
                "normalizations": normalizations}

    return {
        "ok": True,
        "code": "re-admission-input-emitted",
        "blocked": False,
        "zero_mutation": True,
        "owner_gate_fact_state": (
            tt.OWNER_GATE_EXECUTABLE if str(owner_gate).strip().lower()
            in {"approved", "not-required"} else tt.OWNER_GATE_BLOCKED),
        "canonical_admission_input": [
            f"Work Type: {work_type}",
            f"Product Stage: {product_stage}",
            f"Product Version: {product_version}",
            f"Owner Gate: {owner_gate}",
            f"Parent WBS: #{live_parent}",
            f"Execution Role: {execution_role}",
            f"Developer Closure: {developer_closure}",
        ],
        "historical_alias_parent": historical_parent,
        "live_native_parent": live_parent,
        "normalizations": normalizations,
        "note": "transition/Owner input only; the Owner applies these lines to "
                "the SAME Issue authoring surface and publishes the SAME Work "
                "Control v2; after re-admission the task runs the ordinary "
                "Native-v2 path",
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--owner-dispatch", type=int, required=True,
                        help="comment id of the live Owner re-admission decision")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    def gh_json_fn(cmd: list[str]) -> Any:
        proc = subprocess.run(["gh"] + cmd, capture_output=True, text=True,
                              encoding="utf-8", errors="replace")
        if proc.returncode != 0:
            raise OSError(f"gh failed: {proc.stderr.strip()[:200]}")
        return json.loads(proc.stdout) if proc.stdout.strip() else None

    try:
        report = derive_readmission(args.issue,
                                    owner_dispatch_comment_id=args.owner_dispatch,
                                    gh_json_fn=gh_json_fn)
    except ReadmitError as exc:
        report = tt.classify(exc)
    print(json.dumps(report, ensure_ascii=False, indent=2))
    if report.get("ok"):
        return 0
    if report.get("code") == tt.TRANSPORT_BLOCK_CODE:
        return 2
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
