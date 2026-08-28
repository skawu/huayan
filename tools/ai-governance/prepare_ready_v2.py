#!/usr/bin/env python3
"""Compatibility repair for Owner Ready ProjectV2 field projection (#2385).

`prepare_ready.py` correctly sequences admission before Ready publication, but its
initial Project field writer assumed a non-existent gh 2.92.0 URL/name based
`gh project item-edit` interface.  This bootstrap wrapper keeps the existing
sequence and #2338 read-back intact while replacing only the field mutation
adapter with the actual ID-based gh 2.92.0 contract.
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


def main(argv=None) -> int:
    # Single controlled compatibility injection.  All lifecycle, Project item
    # admission, native-parent projection, #2338 read-back and Ready publication
    # remain owned by the already-reviewed prepare_ready implementation.
    legacy._set_project_field = _set_project_field_v292
    return legacy.main(argv)


if __name__ == "__main__":
    raise SystemExit(main())
