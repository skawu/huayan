#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Synchronize explicitly Owner-approved ProjectV2 single-select options.

The approval source is exactly one canonical machine block on an Owner-approved
GitHub Issue. The tool may only ADD the exact approved option names. Existing
option IDs/name/color/description are preserved so current Project item values
are not cleared by ``updateProjectV2Field``.

This is a Project schema-evolution actuator, not a product/version planner.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Any, Sequence

APPROVAL_MARKER = "<!-- huayan-project-options:v1 -->"
# Only actual ProjectV2 SINGLE_SELECT fields may be evolved by this tool.
# `产品版本` is a TEXT field in canonical Project #2 and is intentionally excluded.
_ALLOWED_FIELDS = frozenset({"WorkType", "ProductStage"})
_DEFAULT_COLOR = "GRAY"


class ProjectOptionError(RuntimeError):
    pass


def _run(cmd: Sequence[str], *, check: bool = True) -> subprocess.CompletedProcess:
    try:
        proc = subprocess.run(
            list(cmd), capture_output=True, text=True, encoding="utf-8",
            errors="replace")
    except OSError as exc:
        raise ProjectOptionError(f"cannot execute {cmd[0]!r}: {exc}") from exc
    if check and proc.returncode != 0:
        detail = (proc.stderr or proc.stdout or "").strip()
        raise ProjectOptionError(
            f"command failed rc={proc.returncode}: {' '.join(cmd)}"
            + (f" :: {detail}" if detail else ""))
    return proc


def _json_output(proc: subprocess.CompletedProcess, context: str) -> Any:
    try:
        payload = json.loads(proc.stdout)
    except json.JSONDecodeError as exc:
        raise ProjectOptionError(f"{context} invalid JSON: {exc}") from exc
    if isinstance(payload, dict) and payload.get("errors"):
        raise ProjectOptionError(
            f"{context} GraphQL error: "
            + json.dumps(payload["errors"], ensure_ascii=False))
    return payload


def _read_issue(repo: str, issue: int) -> dict[str, Any]:
    payload = _json_output(
        _run(["gh", "api", f"repos/{repo}/issues/{issue}"]), "Issue read")
    if not isinstance(payload, dict):
        raise ProjectOptionError("Issue payload unreadable")
    return payload


def _validate_issue_authority(issue_data: dict[str, Any], issue: int) -> str:
    if issue_data.get("state") != "open":
        raise ProjectOptionError(f"approval Issue #{issue} must be OPEN during mutation")
    if issue_data.get("author_association") != "OWNER":
        raise ProjectOptionError(
            f"approval Issue #{issue} is not owned by repository OWNER")
    body = str(issue_data.get("body") or "")
    if "Owner Gate: approved" not in body:
        raise ProjectOptionError(f"approval Issue #{issue} Owner Gate is not approved")
    return body


def _extract_approval(body: str) -> dict[str, Any]:
    count = body.count(APPROVAL_MARKER)
    if count != 1:
        raise ProjectOptionError(
            f"expected exactly one project-options approval marker, found {count}")
    tail = body.split(APPROVAL_MARKER, 1)[1]
    match = re.search(r"```(?:json)?\s*(\{.*?\})\s*```", tail, re.DOTALL)
    if not match:
        raise ProjectOptionError("project-options approval JSON block missing")
    try:
        payload = json.loads(match.group(1))
    except json.JSONDecodeError as exc:
        raise ProjectOptionError(f"project-options approval invalid JSON: {exc}") from exc
    if not isinstance(payload, dict):
        raise ProjectOptionError("project-options approval must be an object")
    return payload


def _validate_approval(payload: dict[str, Any], *, issue: int,
                       project_number: int) -> dict[str, list[str]]:
    required = {"schema_version", "kind", "issue", "project_number", "fields"}
    missing = sorted(required - set(payload))
    if missing:
        raise ProjectOptionError("approval missing: " + ", ".join(missing))
    if payload["schema_version"] != 1:
        raise ProjectOptionError("unsupported project-options approval schema")
    if payload["kind"] != "project-options-approval":
        raise ProjectOptionError("project-options approval kind mismatch")
    if payload["issue"] != issue:
        raise ProjectOptionError(
            f"approval issue mismatch: expected {issue}, got {payload['issue']!r}")
    if payload["project_number"] != project_number:
        raise ProjectOptionError(
            "approval project mismatch: "
            f"expected {project_number}, got {payload['project_number']!r}")
    fields = payload["fields"]
    if not isinstance(fields, dict) or not fields:
        raise ProjectOptionError("approval fields must be a non-empty object")

    normalized: dict[str, list[str]] = {}
    for field_name, values in fields.items():
        if field_name not in _ALLOWED_FIELDS:
            raise ProjectOptionError(
                f"field {field_name!r} is not allowed for single-select option evolution")
        if not isinstance(values, list) or not values:
            raise ProjectOptionError(f"field {field_name!r} values must be non-empty list")
        clean: list[str] = []
        seen: set[str] = set()
        for value in values:
            if not isinstance(value, str) or not value.strip():
                raise ProjectOptionError(
                    f"field {field_name!r} contains invalid option {value!r}")
            name = value.strip()
            if name in seen:
                raise ProjectOptionError(
                    f"field {field_name!r} contains duplicate option {name!r}")
            seen.add(name)
            clean.append(name)
        normalized[field_name] = clean
    return normalized


def _project_fields(project_owner: str, project_number: int) -> dict[str, Any]:
    query = (
        "query($login:String!,$project:Int!){"
        "user(login:$login){projectV2(number:$project){id fields(first:100){nodes{"
        "... on ProjectV2SingleSelectField{id name dataType options{id name color description}}"
        "... on ProjectV2Field{id name dataType}"
        "}}}}}"
    )
    payload = _json_output(_run([
        "gh", "api", "graphql",
        "-f", f"query={query}",
        "-f", f"login={project_owner}",
        "-F", f"project={project_number}",
    ]), "Project field read")
    data = payload.get("data") if isinstance(payload, dict) else None
    user = data.get("user") if isinstance(data, dict) else None
    project = user.get("projectV2") if isinstance(user, dict) else None
    if not isinstance(project, dict) or not project.get("id"):
        raise ProjectOptionError(f"Project #{project_number} not found/readable")

    by_name: dict[str, Any] = {}
    for field in ((project.get("fields") or {}).get("nodes") or []):
        if not isinstance(field, dict) or not field.get("name"):
            continue
        name = str(field["name"])
        if name in by_name:
            raise ProjectOptionError(f"duplicate Project field name {name!r}")
        by_name[name] = field
    return {"project_id": str(project["id"]), "fields": by_name}


def _validate_current_options(field_name: str,
                              field: dict[str, Any]) -> list[dict[str, str]]:
    if str(field.get("dataType") or "").upper() != "SINGLE_SELECT":
        raise ProjectOptionError(f"Project field {field_name!r} is not SINGLE_SELECT")
    options = field.get("options")
    if not isinstance(options, list):
        raise ProjectOptionError(f"Project field {field_name!r} options unreadable")
    out: list[dict[str, str]] = []
    names: set[str] = set()
    for option in options:
        if not isinstance(option, dict):
            raise ProjectOptionError(f"Project field {field_name!r} option unreadable")
        option_id = option.get("id")
        name = option.get("name")
        color = option.get("color")
        description = option.get("description")
        if not all(isinstance(v, str) for v in (option_id, name, color, description)):
            raise ProjectOptionError(
                f"Project field {field_name!r} option metadata incomplete")
        if name in names:
            raise ProjectOptionError(
                f"Project field {field_name!r} duplicate live option {name!r}")
        names.add(name)
        out.append({
            "id": option_id,
            "name": name,
            "color": color,
            "description": description,
        })
    return out


def _build_updated_options(existing: list[dict[str, str]], approved: list[str],
                           *, issue: int) -> tuple[list[dict[str, str]], list[str]]:
    current_names = {option["name"] for option in existing}
    additions = [name for name in approved if name not in current_names]
    updated = [dict(option) for option in existing]
    for name in additions:
        updated.append({
            "name": name,
            "color": _DEFAULT_COLOR,
            "description": f"Owner-approved via Issue #{issue}",
        })
    return updated, additions


def _graphql_with_input(query: str, variables: dict[str, Any],
                        context: str) -> dict[str, Any]:
    payload = {"query": query, "variables": variables}
    path: str | None = None
    try:
        with tempfile.NamedTemporaryFile(
                mode="w", encoding="utf-8", suffix=".json", delete=False) as fh:
            json.dump(payload, fh, ensure_ascii=False)
            path = fh.name
        result = _json_output(
            _run(["gh", "api", "graphql", "--input", path]), context)
        if not isinstance(result, dict):
            raise ProjectOptionError(f"{context} payload unreadable")
        return result
    finally:
        if path:
            Path(path).unlink(missing_ok=True)


def _update_single_select_field(field_id: str,
                                options: list[dict[str, str]]) -> None:
    query = (
        "mutation($fieldId:ID!,$options:[ProjectV2SingleSelectFieldOptionInput!]){"
        "updateProjectV2Field(input:{fieldId:$fieldId,singleSelectOptions:$options}){"
        "projectV2Field{... on ProjectV2SingleSelectField{id name}}"
        "}}"
    )
    _graphql_with_input(
        query, {"fieldId": field_id, "options": options},
        "Project single-select option update")


def _option_names(options: list[dict[str, str]]) -> set[str]:
    return {option["name"] for option in options}


def sync_project_options(repo: str, issue: int, project_number: int,
                         project_owner: str) -> dict[str, Any]:
    issue_data = _read_issue(repo, issue)
    body = _validate_issue_authority(issue_data, issue)
    approval = _validate_approval(
        _extract_approval(body), issue=issue, project_number=project_number)

    before = _project_fields(project_owner, project_number)
    snapshots: dict[str, list[dict[str, str]]] = {}
    expected_names: dict[str, set[str]] = {}
    added: dict[str, list[str]] = {}

    # Preflight every approved field before any mutation. This prevents a mixed
    # approval containing a TEXT/unknown field from partially updating earlier
    # SINGLE_SELECT fields before failing.
    for field_name in approval:
        field = before["fields"].get(field_name)
        if not isinstance(field, dict) or not field.get("id"):
            raise ProjectOptionError(f"Project field {field_name!r} not found")
        _validate_current_options(field_name, field)

    for field_name, approved_values in approval.items():
        field = before["fields"][field_name]
        existing = _validate_current_options(field_name, field)
        snapshots[field_name] = existing
        expected_names[field_name] = _option_names(existing) | set(approved_values)
        updated, additions = _build_updated_options(existing, approved_values, issue=issue)
        if additions:
            # Re-read before overwrite-style update. If the field changed since the
            # initial snapshot, fail before writing rather than erasing a concurrent delta.
            live_field = _project_fields(project_owner, project_number)["fields"].get(field_name)
            if not isinstance(live_field, dict):
                raise ProjectOptionError(f"Project field {field_name!r} disappeared before write")
            live_options = _validate_current_options(field_name, live_field)
            if live_options != existing:
                raise ProjectOptionError(
                    f"Project field {field_name!r} changed concurrently before write")
            _update_single_select_field(str(field["id"]), updated)
            added[field_name] = additions

    after = _project_fields(project_owner, project_number)
    for field_name, approved_values in approval.items():
        field = after["fields"].get(field_name)
        if not isinstance(field, dict):
            raise ProjectOptionError(f"Project field {field_name!r} disappeared")
        current = _validate_current_options(field_name, field)
        current_by_name = {option["name"]: option for option in current}
        actual_names = set(current_by_name)
        if actual_names != expected_names[field_name]:
            unexpected = sorted(actual_names - expected_names[field_name])
            missing = sorted(expected_names[field_name] - actual_names)
            raise ProjectOptionError(
                f"Project field {field_name!r} read-back delta mismatch; "
                f"unexpected={unexpected}, missing={missing}")
        for value in approved_values:
            if value not in current_by_name:
                raise ProjectOptionError(
                    f"Project field {field_name!r} missing approved option {value!r} after write")
        for old in snapshots[field_name]:
            live = current_by_name.get(old["name"])
            if not live or live.get("id") != old["id"]:
                raise ProjectOptionError(
                    f"Project field {field_name!r} existing option identity changed: "
                    f"{old['name']!r}")

    return {
        "ok": True,
        "code": "PROJECT-OPTIONS0",
        "issue": issue,
        "project_number": project_number,
        "added": added,
    }


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Sync explicitly Owner-approved ProjectV2 single-select options")
    parser.add_argument("--issue", type=int, required=True)
    parser.add_argument("--repo", default="skawu/huayan")
    parser.add_argument("--project-number", type=int, default=2)
    parser.add_argument("--project-owner", default="skawu")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    try:
        result = sync_project_options(
            args.repo, args.issue, args.project_number, args.project_owner)
    except ProjectOptionError as exc:
        result = {
            "ok": False,
            "code": "PROJECT-OPTIONS-BLOCK",
            "issue": args.issue,
            "reason": str(exc),
        }
        print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
              else f"BLOCK [PROJECT-OPTIONS] {exc}")
        return 1

    print(json.dumps(result, ensure_ascii=False, indent=2) if args.json
          else f"PASS [PROJECT-OPTIONS0] Issue #{args.issue}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
