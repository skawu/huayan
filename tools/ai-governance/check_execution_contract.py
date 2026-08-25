#!/usr/bin/env python3
"""Ready Queue resolver for the huayan_execution v1 machine contract (read-only).

V3-AT01 (#2275): parse the canonical execution block embedded in GitHub Issue
bodies, fail-closed validate its schema against the v1 contract, and produce a
deterministic ready-queue candidate list.  This tool is read-only: it never
writes Claim/Lease comments, never creates local queue state, never checks out
worktrees, and never starts a task.

Contract source: #2274 `huayan_execution` v1 block (see docs/architecture or the
V3.0 parent issue).  GitHub remains the only task database; local state files
are forbidden.

The parser/selection core accepts already-fetched GitHub JSON (via --input FILE
or stdin) so credentials/network are not coupled into the pure logic.  A thin
CLI wrapper may feed `gh api ...` output into it.
"""
import argparse
import json
import sys

SCHEMA_VERSION = 1
KIND = "execution-package"
KINDS = {"execution-package"}
STATES = {"defined", "ready", "blocked", "superseded", "deferred"}
PRIORITIES = {"P0", "P1", "P2", "P3"}
PRIORITY_RANK = {"P0": 0, "P1": 1, "P2": 2, "P3": 3}
EXECUTOR_PROFILES = {"local-senior-dev", "local-assistant"}
BASE_POLICIES = {"remote-main-at-claim", "declared-head"}
OWNER_GATES = {"not-required", "approved", "pending"}
EXIT_STATES = {"completed", "partial", "blocked", "needs-decision",
               "superseded", "deferred"}

# Fields that must be present and type-validated for a machine block to be usable.
REQUIRED_FIELDS = {
    "schema_version": int,
    "kind": str,
    "package_id": str,
    "state": str,
    "priority": str,
    "queue_order": int,
    "executor_profile": str,
    "route": str,
    "dependencies": dict,
    "base_policy": str,
    "owner_gate": str,
    "max_rounds": int,
    "planned_exit": str,
}


class ContractError(Exception):
    """Raised for a malformed execution block (fail-closed)."""


def parse_execution_block(issue):
    """Extract the unique huayan_execution block from an issue body.

    Returns the inner ``huayan_execution`` dict on success.  Raises
    ContractError on missing, duplicated, or malformed JSON so callers can
    classify and exclude.  Works with arbitrary surrounding human prose.
    """
    body = (issue.get("body") or "").strip()
    if not body:
        raise ContractError("issue body is empty (no execution block)")

    marker_count = body.count('"huayan_execution"')
    if marker_count == 0:
        raise ContractError("no huayan_execution marker in issue body")
    if marker_count > 1:
        raise ContractError("duplicate huayan_execution block found (must be unique)")

    marker_pos = body.find('"huayan_execution"')
    block = _extract_object_at(body, marker_pos)
    if not isinstance(block, dict) or "huayan_execution" not in block:
        raise ContractError("block does not contain huayan_execution object")
    inner = block["huayan_execution"]
    if not isinstance(inner, dict):
        raise ContractError("huayan_execution is not an object")
    return inner


def _extract_object_at(body, marker_pos):
    """Locate the object that owns the huayan_execution marker and parse it.

    The marker key ``"huayan_execution"`` sits inside its own object literal,
    so the closest preceding ``{`` is the start of that object.  We use
    ``raw_decode`` to parse exactly one JSON value from that point (tolerating
    surrounding human prose before/after the block).
    """
    start = body.rfind("{", 0, marker_pos)
    if start < 0:
        raise ContractError("cannot locate execution block object")
    decoder = json.JSONDecoder()
    try:
        obj, _end = decoder.raw_decode(body[start:])
    except json.JSONDecodeError as exc:
        raise ContractError("malformed huayan_execution JSON: %s" % exc)
    return obj


def validate_schema(block):
    """Fail-closed validation of the block against the v1 contract."""
    for field, expected_type in REQUIRED_FIELDS.items():
        if field not in block:
            raise ContractError("missing required field: %s" % field)
        if not isinstance(block[field], expected_type):
            raise ContractError("field %s has wrong type (expected %s)"
                                % (field, expected_type.__name__))
    if block["schema_version"] != SCHEMA_VERSION:
        raise ContractError("unsupported schema_version %r (expected %d)"
                            % (block["schema_version"], SCHEMA_VERSION))
    if block["kind"] not in KINDS:
        raise ContractError("unsupported kind %r" % block["kind"])
    if block["state"] not in STATES:
        raise ContractError("unsupported state %r" % block["state"])
    if block["priority"] not in PRIORITIES:
        raise ContractError("unsupported priority %r" % block["priority"])
    if not isinstance(block["queue_order"], int) or block["queue_order"] < 0:
        raise ContractError("queue_order must be a non-negative integer")
    if block["executor_profile"] not in EXECUTOR_PROFILES:
        raise ContractError("unsupported executor_profile %r" % block["executor_profile"])
    if block["base_policy"] not in BASE_POLICIES:
        raise ContractError("unsupported base_policy %r" % block["base_policy"])
    if block["owner_gate"] not in OWNER_GATES:
        raise ContractError("unsupported owner_gate %r" % block["owner_gate"])
    if not isinstance(block["max_rounds"], int) or block["max_rounds"] < 1:
        raise ContractError("max_rounds must be a positive integer")
    if block["planned_exit"] not in EXIT_STATES:
        raise ContractError("unsupported planned_exit %r" % block["planned_exit"])
    deps = block["dependencies"]
    if not isinstance(deps, dict):
        raise ContractError("dependencies must be an object")
    for key in ("issues", "prs"):
        val = deps.get(key, [])
        if not isinstance(val, list) or not all(isinstance(x, int) for x in val):
            raise ContractError("dependencies.%s must be a list of integers" % key)
    if not isinstance(block["ordered_children"], list) or not all(
            isinstance(x, int) for x in block["ordered_children"]):
        raise ContractError("ordered_children must be a list of integers")
    return True


def validate_route(block, registry):
    """Route existence check against registry.task_routes ids."""
    route_ids = {t.get("id") for t in registry.get("task_routes", [])}
    if block["route"] not in route_ids:
        raise ContractError("route %r not found in registry.task_routes" % block["route"])
    return True


def check_dependencies(block, open_issue_numbers, open_pr_numbers):
    """Mechanical dependency satisfaction.  Unmet deps make a block ineligible."""
    deps = block["dependencies"]
    missing_issues = [i for i in deps.get("issues", []) if i not in open_issue_numbers]
    missing_prs = [i for i in deps.get("prs", []) if i not in open_pr_numbers]
    if missing_issues or missing_prs:
        raise ContractError(
            "unmet dependencies: issues=%s prs=%s" % (missing_issues, missing_prs))
    return True


def eligible(block, open_issue_numbers, open_pr_numbers, registry,
             executor_profile=None):
    """Return True when the block is machine-eligible to enter the ready queue.

    Fail-closed: any anomaly raises ContractError which the resolver maps to an
    exclusion reason.
    """
    validate_schema(block)
    validate_route(block, registry)
    if block["state"] != "ready":
        raise ContractError("state=%s (only state=ready is explicitly eligible)"
                            % block["state"])
    if block["owner_gate"] == "pending":
        raise ContractError("owner_gate=pending blocks execution")
    if executor_profile and block["executor_profile"] != executor_profile:
        raise ContractError("executor_profile=%s does not match profile %s"
                            % (block["executor_profile"], executor_profile))
    check_dependencies(block, open_issue_numbers, open_pr_numbers)
    return True


def resolve(issues, registry, executor_profile=None,
            open_issue_numbers=None, open_pr_numbers=None):
    """Deterministic ready-queue resolution over a list of issues.

    Pure function: no I/O, no state.  Returns
      {candidates: [...], excluded: [...]}
    sorted deterministically (P0>P1>P2>P3 -> queue_order asc -> issue number asc).
    """
    if open_issue_numbers is None:
        open_issue_numbers = {i.get("number") for i in issues}
    if open_pr_numbers is None:
        open_pr_numbers = set()

    candidates = []
    excluded = []
    for issue in issues:
        number = issue.get("number")
        try:
            block = parse_execution_block(issue)
        except ContractError as exc:
            excluded.append({"issue": number, "reason": str(exc),
                             "diagnosis": "parse/marker failure"})
            continue
        try:
            eligible(block, open_issue_numbers, open_pr_numbers, registry,
                     executor_profile=executor_profile)
        except ContractError as exc:
            excluded.append({"issue": number, "reason": str(exc),
                             "diagnosis": "eligibility failure"})
            continue
        candidates.append({
            "issue": number,
            "package_id": block["package_id"],
            "priority": block["priority"],
            "queue_order": block["queue_order"],
            "route": block["route"],
            "ordered_children": block["ordered_children"],
        })

    candidates.sort(key=lambda c: (
        PRIORITY_RANK.get(c["priority"], 99),
        c["queue_order"],
        c["issue"],
    ))
    return {"candidates": candidates, "excluded": excluded}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input", help="Path to GitHub Open Issues JSON (or use stdin)",
                        default=None)
    parser.add_argument("--registry", default=".agents/registry.json",
                        help="Path to .agents/registry.json")
    parser.add_argument("--open-prs", type=int, nargs="*", default=[],
                        help="Open PR numbers for dependency resolution")
    parser.add_argument("--profile", default=None,
                        help="Restrict candidates to this executor_profile")
    parser.add_argument("--dry-run", action="store_true", default=True,
                        help="Read-only; never writes any state")
    args = parser.parse_args(argv)

    if args.input:
        with open(args.input, encoding="utf-8") as fh:
            issues = json.load(fh)
    else:
        issues = json.load(sys.stdin)

    with open(args.registry, encoding="utf-8") as fh:
        registry = json.load(fh)

    result = resolve(issues, registry, executor_profile=args.profile,
                     open_pr_numbers=set(args.open_prs))
    result["tool"] = "check_execution_contract"
    result["schema_version"] = SCHEMA_VERSION
    result["dry_run"] = True
    result["note"] = "read-only resolver; no Claim/Lease/worktree/task performed"
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
