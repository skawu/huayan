#!/usr/bin/env python3
"""Compatibility repair for Owner Ready ProjectV2/native-parent projection.

The base ``prepare_ready.py`` owns the lifecycle sequencing and #2338 read-back.
This wrapper replaces only capability adapters whose assumed gh CLI contracts are
not available in the local gh 2.92.0 environment:

* ProjectV2 field mutation -> ID-based ``gh project item-edit`` (#2385)
* native parent projection -> GraphQL ``addSubIssue`` (#2393/#2395)
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import prepare_ready as legacy  # noqa: E402


class ProjectAdapterError(legacy.PrepareReadyError):
    pass


def _editor_meta(project_number: int, project_owner: str, url: str) -> dict:
    match = re.fullmatch(r"https://github\.com/([^/]+)/([^/]+)/issues/(\d+)", url)
    if not match:
        raise ProjectAdapterError(f"unsupported Issue URL for Project edit: {url!r}")
    repo_owner, repo_name, issue_text = match.groups()
    issue = int(issue_text)
    query = (
        "query($login:String!,$project:Int!,$repoOwner:String!,$repo:String!,$issue:Int!){"
        "user(login:$login){projectV2(number:$project){id fields(first:100){nodes{"
        "... on ProjectV2Field{id name dataType}"
        "... on ProjectV2SingleSelectField{id name dataType options{id name}}"
        "}}}}"
        "repository(owner:$repoOwner,name:$repo){issue(number:$issue){"
        "projectItems(first:20){nodes{id project{number}}}}}}"
    )
    raw = legacy._run([
        "gh", "api", "graphql",
        "-f", f"query={query}",
        "-f", f"login={project_owner}",
        "-F", f"project={project_number}",
        "-f", f"repoOwner={repo_owner}",
        "-f", f"repo={repo_name}",
        "-F", f"issue={issue}",
    ], "Project editor metadata read")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise ProjectAdapterError(f"Project editor metadata invalid JSON: {exc}") from exc
    if not isinstance(payload, dict) or payload.get("errors"):
        raise ProjectAdapterError(
            "Project editor metadata GraphQL error: "
            + json.dumps(payload.get("errors") if isinstance(payload, dict) else payload,
                         ensure_ascii=False))
    data = payload.get("data") or {}
    user = data.get("user")
    project = user.get("projectV2") if isinstance(user, dict) else None
    repository = data.get("repository")
    issue_node = repository.get("issue") if isinstance(repository, dict) else None
    if not isinstance(project, dict) or not project.get("id"):
        raise ProjectAdapterError(f"Project #{project_number} not found/readable")
    if not isinstance(issue_node, dict):
        raise ProjectAdapterError(f"Issue #{issue} not found/readable")

    item_ids = []
    for node in ((issue_node.get("projectItems") or {}).get("nodes") or []):
        if not isinstance(node, dict):
            continue
        p = node.get("project")
        if isinstance(p, dict) and p.get("number") == project_number and node.get("id"):
            item_ids.append(str(node["id"]))
    if len(item_ids) != 1:
        raise ProjectAdapterError(
            f"Issue #{issue} must have exactly one Project #{project_number} item before field edit; "
            f"found {len(item_ids)}")

    fields = {}
    for field in ((project.get("fields") or {}).get("nodes") or []):
        if isinstance(field, dict) and field.get("id") and field.get("name"):
            fields[str(field["name"])] = field
    return {
        "project_id": str(project["id"]),
        "item_id": item_ids[0],
        "fields": fields,
    }


def _set_project_field_v292(project: int, owner: str, url: str,
                             field_name: str, value: str) -> None:
    meta = _editor_meta(project, owner, url)
    field = meta["fields"].get(field_name)
    if not isinstance(field, dict):
        raise ProjectAdapterError(f"Project field {field_name!r} not found")
    cmd = [
        "gh", "project", "item-edit",
        "--id", meta["item_id"],
        "--project-id", meta["project_id"],
        "--field-id", str(field["id"]),
    ]
    data_type = str(field.get("dataType") or "").upper()
    if data_type == "SINGLE_SELECT":
        option_ids = [
            str(option["id"])
            for option in (field.get("options") or [])
            if isinstance(option, dict)
            and option.get("id")
            and option.get("name") == value
        ]
        if len(option_ids) != 1:
            raise ProjectAdapterError(
                f"Project field {field_name!r} requires exactly one option {value!r}; "
                f"found {len(option_ids)}")
        cmd += ["--single-select-option-id", option_ids[0]]
    else:
        cmd += ["--text", value]
    legacy._run(cmd, f"set Project field {field_name}")


def _issue_node_ids(repo: str, parent: int, child: int) -> tuple[str, str]:
    try:
        repo_owner, repo_name = repo.split("/", 1)
    except ValueError as exc:
        raise ProjectAdapterError(f"invalid repository name: {repo!r}") from exc
    query = (
        "query($owner:String!,$repo:String!,$parent:Int!,$child:Int!){"
        "repository(owner:$owner,name:$repo){"
        "parent:issue(number:$parent){id number}"
        "child:issue(number:$child){id number}"
        "}}"
    )
    raw = legacy._run([
        "gh", "api", "graphql",
        "-f", f"query={query}",
        "-f", f"owner={repo_owner}",
        "-f", f"repo={repo_name}",
        "-F", f"parent={int(parent)}",
        "-F", f"child={int(child)}",
    ], "native parent node-id read")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise ProjectAdapterError(f"native parent node-id JSON invalid: {exc}") from exc
    if not isinstance(payload, dict) or payload.get("errors"):
        raise ProjectAdapterError(
            "native parent node-id GraphQL error: "
            + json.dumps(payload.get("errors") if isinstance(payload, dict) else payload,
                         ensure_ascii=False))
    repository = (payload.get("data") or {}).get("repository")
    if not isinstance(repository, dict):
        raise ProjectAdapterError("native parent repository not readable")
    parent_node = repository.get("parent")
    child_node = repository.get("child")
    if not isinstance(parent_node, dict) or not parent_node.get("id"):
        raise ProjectAdapterError(f"parent Issue #{parent} node id missing")
    if not isinstance(child_node, dict) or not child_node.get("id"):
        raise ProjectAdapterError(f"child Issue #{child} node id missing")
    if parent_node.get("number") != int(parent) or child_node.get("number") != int(child):
        raise ProjectAdapterError("native parent node-id read-back number mismatch")
    return str(parent_node["id"]), str(child_node["id"])


def _ensure_native_parent_graphql(repo: str, child: int, parent: int,
                                  live_parent: int | None) -> None:
    if live_parent == parent:
        return
    if live_parent is not None:
        raise ProjectAdapterError(
            f"native parent conflict: live={live_parent} expected={parent}")

    parent_id, child_id = _issue_node_ids(repo, parent, child)
    mutation = (
        "mutation($parentId:ID!,$childId:ID!){"
        "addSubIssue(input:{issueId:$parentId,subIssueId:$childId,replaceParent:false}){"
        "issue{id number} subIssue{id number}"
        "}}"
    )
    raw = legacy._run([
        "gh", "api", "graphql",
        "-f", f"query={mutation}",
        "-f", f"parentId={parent_id}",
        "-f", f"childId={child_id}",
    ], "native parent GraphQL projection")
    try:
        payload = json.loads(raw)
    except json.JSONDecodeError as exc:
        raise ProjectAdapterError(f"native parent projection JSON invalid: {exc}") from exc
    if not isinstance(payload, dict) or payload.get("errors"):
        raise ProjectAdapterError(
            "native parent projection GraphQL error: "
            + json.dumps(payload.get("errors") if isinstance(payload, dict) else payload,
                         ensure_ascii=False))
    result = (payload.get("data") or {}).get("addSubIssue")
    if not isinstance(result, dict):
        raise ProjectAdapterError("native parent projection result missing")
    issue = result.get("issue")
    sub = result.get("subIssue")
    if not isinstance(issue, dict) or not isinstance(sub, dict):
        raise ProjectAdapterError("native parent projection result unreadable")
    if issue.get("id") != parent_id or sub.get("id") != child_id:
        raise ProjectAdapterError("native parent projection exact read-back mismatch")
    if issue.get("number") != int(parent) or sub.get("number") != int(child):
        raise ProjectAdapterError("native parent projection number mismatch")


def main(argv=None) -> int:
    # Controlled compatibility injection only. Lifecycle, Project item admission,
    # #2338 read-back, and Ready publication remain owned by prepare_ready.py.
    legacy._set_project_field = _set_project_field_v292
    legacy._ensure_native_parent = _ensure_native_parent_graphql
    return legacy.main(argv)


if __name__ == "__main__":
    raise SystemExit(main())
