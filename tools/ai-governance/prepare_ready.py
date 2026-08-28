#!/usr/bin/env python3
"""Owner-side Ready Preparation / Publication Gate.

A Ready Event must mean immediately claimable/executable.  This entry performs
Project/native-parent projection and exact read-back *before* publishing
huayan_execution.state=ready.  Developer execution must never use this command
as an admission-repair step.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import uuid
from dataclasses import replace
from pathlib import Path
from typing import Any, Sequence

sys.path.insert(0, str(Path(__file__).resolve().parent))

from agent_governance.ready_admission import (  # noqa: E402
    ReadyAdmissionError,
    collect_project_admission,
    evaluate_ready_admission,
    parse_expected_from_issue,
)

EXEC_MARKER = "<!-- huayan-execution:v1 -->"
READY_MARKER = "<!-- ready-publication:v1 -->"
_EXEC_RE = re.compile(
    r"(<!--\s*huayan-execution:v1\s*-->\s*```(?:json)?\s*)(\{.*?\})(\s*```)",
    re.DOTALL,
)
_READY_RE = re.compile(
    r"<!--\s*ready-publication:v1\s*-->\s*```(?:json)?\s*.*?\s*```",
    re.DOTALL,
)


class PrepareReadyError(Exception):
    pass


def _gh(cmd: Sequence[str]) -> tuple[int, str, str]:
    proc = subprocess.run(
        list(cmd), capture_output=True, text=True, encoding="utf-8",
        errors="replace")
    return proc.returncode, proc.stdout, proc.stderr


def _payload(result: tuple[int, str, str], context: str) -> dict[str, Any]:
    rc, out, err = result
    if rc != 0:
        raise PrepareReadyError(
            f"{context} failed: {(err or out or 'gh failed').strip()}")
    try:
        data = json.loads(out)
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(f"{context} returned invalid JSON: {exc}") from exc
    if not isinstance(data, dict):
        raise PrepareReadyError(f"{context} payload is not an object")
    if data.get("errors"):
        raise PrepareReadyError(
            f"{context} GraphQL errors: " +
            json.dumps(data["errors"], ensure_ascii=False))
    return data


def _graphql(query: str, variables: list[tuple[str, str, bool]], context: str) -> dict:
    cmd = ["gh", "api", "graphql", "-f", f"query={query}"]
    for name, value, numeric in variables:
        cmd += ["-F" if numeric else "-f", f"{name}={value}"]
    return _payload(_gh(cmd), context)


def _owner_project_root(owner_kind: str) -> str:
    return "organization" if owner_kind == "org" else "user"


def _read_meta(repo: str, project_owner: str, owner_kind: str,
               project_number: int, issue: int, parent: int) -> dict[str, Any]:
    repo_owner, sep, repo_name = repo.partition("/")
    if not sep:
        raise PrepareReadyError("--repo must be owner/name")
    root = _owner_project_root(owner_kind)
    query = (
        "query($login:String!,$project:Int!,$repoOwner:String!,$repo:String!,"
        "$issue:Int!,$parent:Int!){"
        f"{root}(login:$login){{projectV2(number:$project){{id fields(first:100){{nodes{{"
        "... on ProjectV2Field{id name dataType}"
        "... on ProjectV2SingleSelectField{id name dataType options{id name}}"
        "}}}}}}}"
        "repository(owner:$repoOwner,name:$repo){"
        "i:issue(number:$issue){id number parent{number} projectItems(first:20){nodes{id project{number}}}}"
        "p:issue(number:$parent){id number projectItems(first:20){nodes{id project{number}}}}"
        "}}"
    )
    data = _graphql(query, [
        ("login", project_owner, False), ("project", str(project_number), True),
        ("repoOwner", repo_owner, False), ("repo", repo_name, False),
        ("issue", str(issue), True), ("parent", str(parent), True),
    ], "Project metadata read").get("data") or {}
    owner_node = data.get(root)
    project = owner_node.get("projectV2") if isinstance(owner_node, dict) else None
    repository = data.get("repository")
    if not isinstance(project, dict) or not project.get("id"):
        raise PrepareReadyError(f"Project #{project_number} not found/readable")
    if not isinstance(repository, dict):
        raise PrepareReadyError("repository payload unreadable")
    child = repository.get("i")
    parent_node = repository.get("p")
    if not isinstance(child, dict) or not child.get("id"):
        raise PrepareReadyError(f"Issue #{issue} not found/readable")
    if not isinstance(parent_node, dict) or not parent_node.get("id"):
        raise PrepareReadyError(f"Parent WBS #{parent} not found/readable")

    def item_ids(node: dict) -> list[str]:
        out: list[str] = []
        for item in ((node.get("projectItems") or {}).get("nodes") or []):
            if not isinstance(item, dict):
                continue
            p = item.get("project")
            if isinstance(p, dict) and p.get("number") == project_number and item.get("id"):
                out.append(str(item["id"]))
        return out

    fields: dict[str, dict] = {}
    for f in ((project.get("fields") or {}).get("nodes") or []):
        if isinstance(f, dict) and f.get("id") and f.get("name"):
            fields[str(f["name"])] = f
    live_parent = child.get("parent")
    return {
        "project_id": str(project["id"]),
        "child_id": str(child["id"]),
        "parent_id": str(parent_node["id"]),
        "child_items": item_ids(child),
        "parent_items": item_ids(parent_node),
        "live_parent": live_parent.get("number") if isinstance(live_parent, dict) else None,
        "fields": fields,
    }


def _ensure_item(project_id: str, content_id: str, existing: list[str], context: str) -> str:
    if len(existing) > 1:
        raise PrepareReadyError(f"{context}: duplicate Project items")
    if len(existing) == 1:
        return existing[0]
    query = (
        "mutation($project:ID!,$content:ID!){"
        "addProjectV2ItemById(input:{projectId:$project,contentId:$content}){item{id}}}"
    )
    data = _graphql(query, [("project", project_id, False),
                            ("content", content_id, False)],
                    f"{context} Project add").get("data") or {}
    item = (data.get("addProjectV2ItemById") or {}).get("item")
    if not isinstance(item, dict) or not item.get("id"):
        raise PrepareReadyError(f"{context}: added item id unreadable")
    return str(item["id"])


def _set_field(meta: dict[str, Any], item_id: str, name: str, value: str) -> None:
    field = meta["fields"].get(name)
    if not isinstance(field, dict):
        raise PrepareReadyError(f"Project field {name!r} not found")
    base = [("project", meta["project_id"], False),
            ("item", item_id, False), ("field", str(field["id"]), False)]
    if str(field.get("dataType") or "").upper() == "SINGLE_SELECT":
        option = next((str(o["id"]) for o in (field.get("options") or [])
                       if isinstance(o, dict) and o.get("id") and o.get("name") == value), None)
        if not option:
            raise PrepareReadyError(f"Project field {name!r} has no option {value!r}")
        query = (
            "mutation($project:ID!,$item:ID!,$field:ID!,$option:String!){"
            "updateProjectV2ItemFieldValue(input:{projectId:$project,itemId:$item,"
            "fieldId:$field,value:{singleSelectOptionId:$option}}){projectV2Item{id}}}"
        )
        vars_ = base + [("option", option, False)]
    else:
        query = (
            "mutation($project:ID!,$item:ID!,$field:ID!,$text:String!){"
            "updateProjectV2ItemFieldValue(input:{projectId:$project,itemId:$item,"
            "fieldId:$field,value:{text:$text}}){projectV2Item{id}}}"
        )
        vars_ = base + [("text", value, False)]
    _graphql(query, vars_, f"set Project field {name}")


def _ensure_parent(meta: dict[str, Any], expected_parent: int) -> None:
    if meta["live_parent"] == expected_parent:
        return
    if meta["live_parent"] is not None:
        raise PrepareReadyError(
            f"native parent conflict: live={meta['live_parent']} expected={expected_parent}")
    query = (
        "mutation($parent:ID!,$child:ID!){"
        "addSubIssue(input:{issueId:$parent,subIssueId:$child}){issue{id} subIssue{id}}}"
    )
    _graphql(query, [("parent", meta["parent_id"], False),
                     ("child", meta["child_id"], False)], "native parent add")


def _publish_body(body: str, issue: int, expected, project_number: int,
                  ready_epoch: str) -> str:
    matches = list(_EXEC_RE.finditer(body))
    if len(matches) != 1:
        raise PrepareReadyError(
            f"expected exactly one huayan-execution carrier, found {len(matches)}")
    match = matches[0]
    try:
        wrapper = json.loads(match.group(2))
    except json.JSONDecodeError as exc:
        raise PrepareReadyError(f"huayan-execution JSON invalid: {exc}") from exc
    execution = wrapper.get("huayan_execution")
    if not isinstance(execution, dict):
        raise PrepareReadyError("huayan_execution object missing")
    if execution.get("state") not in ("defined", "admission-pending"):
        raise PrepareReadyError(
            f"Ready publication requires defined/admission-pending, got {execution.get('state')!r}")
    work_goal = execution.get("work_goal_id")
    if not work_goal:
        raise PrepareReadyError("work_goal_id missing")
    execution["state"] = "ready"
    block = match.group(1) + json.dumps(wrapper, ensure_ascii=False, indent=2) + match.group(3)
    updated = body[:match.start()] + block + body[match.end():]
    receipt = {
        "schema_version": 1, "kind": "ready-publication", "issue": issue,
        "work_goal_id": work_goal, "project_number": project_number,
        "work_type": expected.work_type, "product_stage": expected.product_stage,
        "product_version": expected.product_version,
        "parent_wbs_number": expected.parent_wbs_number,
        "ready_epoch": ready_epoch,
    }
    receipt_block = READY_MARKER + "\n```json\n" + json.dumps(
        receipt, ensure_ascii=False, indent=2) + "\n```"
    if _READY_RE.search(updated):
        return _READY_RE.sub(receipt_block, updated, count=1)
    pos = updated.find(EXEC_MARKER)
    return updated[:pos] + receipt_block + "\n\n" + updated[pos:]


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Owner Ready Preparation / Publication Gate")
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--project-number", type=int, default=2)
    parser.add_argument("--project-owner", default="skawu")
    parser.add_argument("--owner-kind", choices=["user", "org"], default="user")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    try:
        issue_data = _payload(
            _gh(["gh", "api", f"repos/{args.repo}/issues/{args.issue}"]),
            "Issue read")
        expected = parse_expected_from_issue(issue_data)
        if expected.owner_gate.strip().lower() != "approved":
            raise PrepareReadyError(
                f"Owner Gate must be approved, got {expected.owner_gate!r}")
        if expected.package_state not in ("defined", "admission-pending"):
            raise PrepareReadyError(
                f"package must be defined/admission-pending, got {expected.package_state!r}")

        meta = _read_meta(args.repo, args.project_owner, args.owner_kind,
                          args.project_number, args.issue,
                          expected.parent_wbs_number)
        _ensure_item(meta["project_id"], meta["parent_id"],
                     meta["parent_items"], f"Parent WBS #{expected.parent_wbs_number}")
        item_id = _ensure_item(meta["project_id"], meta["child_id"],
                               meta["child_items"], f"Issue #{args.issue}")
        _set_field(meta, item_id, "WorkType", expected.work_type)
        _set_field(meta, item_id, "ProductStage", expected.product_stage)
        _set_field(meta, item_id, "产品版本", expected.product_version)
        _ensure_parent(meta, expected.parent_wbs_number)

        facts = collect_project_admission(
            args.issue, args.project_number,
            parent_issue=expected.parent_wbs_number,
            repo=args.repo, gh_cmd=_gh)
        admission = evaluate_ready_admission(
            facts, replace(expected, package_state="ready"))
        if not admission.get("ok"):
            raise PrepareReadyError(
                f"projection read-back failed [{admission.get('code')}]: "
                f"{admission.get('reason')}")

        epoch = uuid.uuid4().hex
        new_body = _publish_body(str(issue_data.get("body") or ""), args.issue,
                                 expected, args.project_number, epoch)
        _payload(_gh(["gh", "api", f"repos/{args.repo}/issues/{args.issue}",
                      "-X", "PATCH", "-f", f"body={new_body}"]),
                 "Ready publication write")
        readback = _payload(
            _gh(["gh", "api", f"repos/{args.repo}/issues/{args.issue}"]),
            "Ready publication read-back")
        body = str(readback.get("body") or "")
        if READY_MARKER not in body or epoch not in body:
            raise PrepareReadyError("Ready publication receipt read-back mismatch")
        if '"state": "ready"' not in body:
            raise PrepareReadyError("Ready state read-back mismatch")
        result = {"ok": True, "code": "READY0", "issue": args.issue,
                  "ready_epoch": epoch, "project_number": args.project_number,
                  "item_id": item_id}
        print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
              else f"PASS [READY0] Issue #{args.issue} is now executable Ready")
        return 0
    except (PrepareReadyError, ReadyAdmissionError) as exc:
        result = {"ok": False, "code": "READY-PREP-BLOCK",
                  "issue": args.issue, "reason": str(exc)}
        print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
              else f"BLOCK [READY-PREP] {exc}")
        return 1


if __name__ == "__main__":
    sys.exit(main())
