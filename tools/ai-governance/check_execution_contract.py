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

Dependency eligibility consumes explicit GitHub dependency facts.  A dependency
is satisfied ONLY when the caller supplies an explicit terminal/satisfied fact
for that issue/PR number; missing, unknown, open, or inaccessible facts are
fail-closed excluded.  The absence of a dependency from an Open list is never
interpreted as completion on its own.
"""
import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True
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
DEPENDENCY_KEYS = {"issues", "prs"}


def _is_int_strict(x):
    """True only for an int that is not a Python bool.

    Python treats ``bool`` as an int subclass; machine integer fields must
    reject True/False so a literal ``true``/``false`` cannot masquerade as
    ``1``/``0``.
    """
    return isinstance(x, int) and not isinstance(x, bool)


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


def _check_required_field(block, field, expected_type):
    """Fail-closed presence/type check for a single required field."""
    if field not in block:
        raise ContractError("missing required field: %s" % field)
    value = block[field]
    if expected_type is int:
        if not _is_int_strict(value):
            raise ContractError("field %s must be an integer (not bool)" % field)
    elif not isinstance(value, expected_type):
        raise ContractError("field %s has wrong type (expected %s)"
                            % (field, expected_type.__name__))
    return value


def validate_schema(block):
    """Fail-closed validation of the block against the v1 contract.

    ``ordered_children`` is a required field; its absence is a ContractError,
    never a KeyError.  All integer machine fields explicitly reject bool.
    """
    required = {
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
        "ordered_children": list,
    }
    for field, expected_type in required.items():
        _check_required_field(block, field, expected_type)

    if block["schema_version"] != SCHEMA_VERSION:
        raise ContractError("unsupported schema_version %r (expected %d)"
                            % (block["schema_version"], SCHEMA_VERSION))
    if block["kind"] not in KINDS:
        raise ContractError("unsupported kind %r" % block["kind"])
    if block["state"] not in STATES:
        raise ContractError("unsupported state %r" % block["state"])
    if block["priority"] not in PRIORITIES:
        raise ContractError("unsupported priority %r" % block["priority"])
    if block["queue_order"] < 0:
        raise ContractError("queue_order must be a non-negative integer")
    if block["executor_profile"] not in EXECUTOR_PROFILES:
        raise ContractError("unsupported executor_profile %r" % block["executor_profile"])
    if block["base_policy"] not in BASE_POLICIES:
        raise ContractError("unsupported base_policy %r" % block["base_policy"])
    if block["owner_gate"] not in OWNER_GATES:
        raise ContractError("unsupported owner_gate %r" % block["owner_gate"])
    if block["max_rounds"] < 1:
        raise ContractError("max_rounds must be a positive integer")

    # ordered_children: required, non-empty, unique, integers (strict, no bool).
    children = block["ordered_children"]
    if not children:
        raise ContractError("ordered_children must not be empty")
    if not all(_is_int_strict(x) for x in children):
        raise ContractError("ordered_children must be a list of integers (not bool)")
    if len(set(children)) != len(children):
        raise ContractError("ordered_children must be unique")

    # package_id must be non-empty canonical string.
    if not isinstance(block["package_id"], str) or not block["package_id"].strip():
        raise ContractError("package_id must be a non-empty string")

    # dependencies must be an object with only canonical keys.
    deps = block["dependencies"]
    unknown_dep_keys = set(deps) - DEPENDENCY_KEYS
    if unknown_dep_keys:
        raise ContractError("dependencies has unknown key(s): %s"
                            % ", ".join(sorted(unknown_dep_keys)))
    for key in DEPENDENCY_KEYS:
        val = deps.get(key, [])
        if not isinstance(val, list):
            raise ContractError("dependencies.%s must be a list" % key)
        if not all(_is_int_strict(x) for x in val):
            raise ContractError("dependencies.%s must be a list of integers (not bool)"
                                % key)

    if block["planned_exit"] not in EXIT_STATES:
        raise ContractError("unsupported planned_exit %r" % block["planned_exit"])
    return True


def validate_route(block, registry):
    """Route existence check against registry.task_routes ids."""
    route_ids = {t.get("id") for t in registry.get("task_routes", [])}
    if block["route"] not in route_ids:
        raise ContractError("route %r not found in registry.task_routes" % block["route"])
    return True


def _dependency_fact_satisfied(fact):
    """Return True only when the explicit dependency fact is terminal/satisfied.

    ``fact`` is the caller-supplied explicit GitHub fact for one dependency.
    Only a fact that explicitly declares ``satisfied`` as true (plus a matching
    terminal state) counts; any missing/unknown/open state is fail-closed.
    """
    if not isinstance(fact, dict):
        return False
    if fact.get("satisfied") is not True:
        return False
    state = fact.get("state")
    ftype = fact.get("type")
    if ftype == "issue":
        return state == "closed"
    if ftype == "pr":
        return state == "merged"
    return False


def check_dependencies(block, dependency_facts):
    """Mechanical dependency satisfaction from explicit GitHub dependency facts.

    ``dependency_facts`` maps a dependency number to an explicit fact object:
      {"type": "issue", "state": "open"|"closed", "satisfied": bool}
      {"type": "pr", "state": "open"|"closed"|"merged", "satisfied": bool}
    A dependency is satisfied ONLY when its explicit fact exists and reports a
    terminal/satisfied state.  Missing, unknown, open, or inaccessible facts are
    fail-closed excluded.  Presence/absence in an Open list is not used here.
    """
    deps = block["dependencies"]
    missing = []
    unsatisfied = []
    for issue_num in deps.get("issues", []):
        fact = dependency_facts.get(issue_num)
        if fact is None:
            missing.append(("issue", issue_num))
            continue
        if not _dependency_fact_satisfied(fact):
            unsatisfied.append(("issue", issue_num, fact.get("state")))
    for pr_num in deps.get("prs", []):
        fact = dependency_facts.get(pr_num)
        if fact is None:
            missing.append(("pr", pr_num))
            continue
        if not _dependency_fact_satisfied(fact):
            unsatisfied.append(("pr", pr_num, fact.get("state")))
    if missing or unsatisfied:
        parts = []
        if missing:
            parts.append("no fact: %s"
                         % ", ".join("%s=%d" % (k, n) for k, n in missing))
        if unsatisfied:
            parts.append("not terminal/satisfied: %s"
                         % ", ".join("%s=%d(%s)" % (k, n, s)
                                     for k, n, s in unsatisfied))
        raise ContractError("unmet dependencies: " + "; ".join(parts))
    return True


def eligible(block, registry, executor_profile=None, dependency_facts=None):
    """Return True when the block is machine-eligible to enter the ready queue.

    Fail-closed: any anomaly raises ContractError which the resolver maps to an
    exclusion reason.  ``dependency_facts`` carries explicit GitHub facts; when
    a block declares dependencies but none are supplied, they are unmet.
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
    if dependency_facts is None:
        dependency_facts = {}
    check_dependencies(block, dependency_facts)
    return True


def resolve(issues, registry, executor_profile=None, dependency_facts=None):
    """Deterministic ready-queue resolution over a list of issues.

    Pure function: no I/O, no state.  Returns
      {candidates: [...], excluded: [...]}
    sorted deterministically (P0>P1>P2>P3 -> queue_order asc -> issue number asc).
    ``dependency_facts`` is the explicit GitHub dependency-fact map (see
    ``check_dependencies``); dependencies without an explicit satisfied fact
    fail closed.
    """
    if dependency_facts is None:
        dependency_facts = {}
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
            eligible(block, registry, executor_profile=executor_profile,
                     dependency_facts=dependency_facts)
        except ContractError as exc:
            excluded.append({"issue": number, "reason": str(exc),
                             "diagnosis": "eligibility failure"})
            continue
        candidates.append({
            "issue": number,
            "package_id": block["package_id"],
            "work_goal_id": block.get("work_goal_id") or block["package_id"],
            "max_rounds": block["max_rounds"],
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
    parser.add_argument("--dependency-facts", default=None,
                        help="Path to explicit GitHub dependency facts JSON "
                             "(map number -> {type,state,satisfied})")
    parser.add_argument("--profile", default=None,
                        help="Restrict candidates to this executor_profile")
    parser.add_argument("--dry-run", action="store_true", default=True,
                        help="Read-only; never writes any state")
    args = parser.parse_args(argv)

    # #2745 门禁分治 A（裁定 D93-b=A）：输入缺失/空 JSON/非法 JSON 一律 **fail-closed + 用法提示**，
    # 不再抛 traceback（此前空输入 ⇒ JSONDecodeError 崩溃）。
    try:
        if args.input:
            with open(args.input, encoding="utf-8") as fh:
                issues = json.load(fh)
        else:
            issues = json.load(sys.stdin)

        with open(args.registry, encoding="utf-8") as fh:
            registry = json.load(fh)

        dependency_facts = {}
        if args.dependency_facts:
            with open(args.dependency_facts, encoding="utf-8") as fh:
                dependency_facts = json.load(fh)
    except (OSError, json.JSONDecodeError) as exc:
        print("[ERROR] 输入读取失败：%s" % (exc,), file=sys.stderr)
        print("        用法：--input <issues.json>（或经 stdin）与 --registry <registry.json> 必传，"
              "且必须为合法 JSON", file=sys.stderr)
        return 2

    result = resolve(issues, registry, executor_profile=args.profile,
                     dependency_facts=dependency_facts)
    result["tool"] = "check_execution_contract"
    result["schema_version"] = SCHEMA_VERSION
    result["dry_run"] = True
    result["note"] = "read-only resolver; no Claim/Lease/worktree/task performed"
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0


if __name__ == "__main__":
    sys.exit(main())
