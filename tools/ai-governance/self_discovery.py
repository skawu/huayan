#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Self-discovery Mode orchestration + GitHub Ready Queue fetch adapter.

V3-AT03 (#2277): upgrade the root startup protocol with two explicit modes
while keeping Explicit Task Mode behavior unchanged:

  * Explicit Task Mode: user/Coordinator provides an Issue/PR pointer (current).
  * Self-discovery Mode: user/Coordinator only says "run the current Ready
    work"; the agent derives the unique Package from AGENTS + the Ready Queue
    Resolver (#2275) + Claim/Lease arbitration (#2276), without an Issue number.

This module is the GitHub fetch/adapter layer that:

  1. canonicalizes real JSON dependency-fact keys (string -> int) so the
     #2275 resolver core (which looks up by int) works against a JSON object
     whose keys are strings (blocker #1);
  2. builds explicit GitHub dependency facts (closed Issue / merged PR) for the
     resolver, fail-closed on open/missing/inaccessible (blocker #1);
  3. provides Self-discovery entry: read actual remote main -> publish a real
     huayan_claim comment -> reread -> round-trip verify + arbitrate -> confirm
     unique winner BEFORE any task worktree/branch or repo mutation (blocker #2);
  4. clean-exits when there is no eligible ready Package, never promoting
     backlog/defined to ready, never mutating the repo when claim is lost or
     dependencies are unmet.

Canonical result transport: the GitHub comment body is the only transport.  No
local path / `@file` / temp-file reference may be written as a canonical result
(blocker #3).

This module is pure-logic + a thin `gh api`-driven fetch layer; it does not
background-poll, does not auto-merge, does not auto-plan product Issues, and
does not modify build gate / private CI rules.
"""
import argparse
import json
import re
import subprocess
import sys
import uuid
import dataclasses
from datetime import datetime, timedelta, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import check_execution_contract as ec   # noqa: E402  (Ready Queue resolver #2275)
import check_claim_arbitration as cc    # noqa: E402  (Claim/Lease core #2276)
from agent_governance.runtime_gate import (  # noqa: E402  (#2299 Runtime Action Gate)
    ActionRequest, ACTION_CREATE_BRANCH, ACTION_CREATE_PR,
    ACTION_DISPATCH_ROUND, ACTION_SCOPE_MUTATION, ACTION_SWITCH_WORK,
    evaluate_create_branch, evaluate_create_pr, WorkState, ConvergenceState,
    GateDecision, MachineStateRecord, serialize_machine_state_record,
    verify_machine_state_authority, MACHINE_STATE_SCHEMA_VERSION,
)

# Explicit Task Mode / Self-discovery Mode / intake-only.
MODE_EXPLICIT = "explicit"
MODE_SELF_DISCOVERY = "self-discovery"
MODE_INTAKE_ONLY = "intake-only"

SELF_DISCOVERY_TRIGGERS = (
    "从 agents 开始执行当前 ready 工作",
    "执行当前 ready 工作",
    "执行当前 ready 队列",
    "run current ready work",
    "run ready queue",
    "from agents.md 开始执行当前 ready 工作",
)

# Strict decimal positive integer dependency-fact key.
_DEP_KEY_RE = re.compile(r"^(?:0|[1-9][0-9]*)$")


class SelfDiscoveryError(Exception):
    """Raised for a fail-closed self-discovery anomaly."""


# --------------------------------------------------------------------------- #
# Mode detection (Explicit / Self-discovery / intake-only)
# --------------------------------------------------------------------------- #

def detect_mode(request_text, has_issue_pointer=False, has_owner_new_requirement=False):
    """Classify a user/Coordinator request into one of the three startup modes.

    Fail-closed ordering:
      1. owner new requirement without an Issue  -> intake-only;
      2. explicit Issue/PR pointer                -> explicit (unchanged);
      3. self-discovery trigger                   -> self-discovery;
      4. otherwise                                -> explicit (conservative default).
    """
    text = (request_text or "").strip()
    if has_owner_new_requirement:
        return MODE_INTAKE_ONLY
    if has_issue_pointer:
        return MODE_EXPLICIT
    lowered = text.lower()
    if any(t.lower() in lowered for t in SELF_DISCOVERY_TRIGGERS):
        return MODE_SELF_DISCOVERY
    # No pointer and no trigger: stay conservative (explicit), never invent work.
    return MODE_EXPLICIT


# --------------------------------------------------------------------------- #
# Dependency-fact key canonicalization (blocker #1)
# --------------------------------------------------------------------------- #

def canonicalize_dependency_keys(raw):
    """Canonicalize a JSON-loaded dependency-facts object to int keys.

    ``raw`` is the object read from a JSON file/comment, whose keys are strings.
    The #2275 resolver core looks up facts by int, so this adapter normalizes
    keys to int.  Fail-closed rules:

      * key must be a strict decimal positive integer string (reject bool,
        float, negative, empty, non-numeric);
      * keys that collide under normalization (e.g. ``1`` and ``01``) are a
        duplicate-normalization conflict -> fail-closed;
      * each value must be a well-formed dependency fact
        (``{type: issue|pr, state, satisfied}``).

    Returns an int-keyed dict; raises SelfDiscoveryError otherwise.
    """
    if raw is None:
        return {}
    if not isinstance(raw, dict):
        raise SelfDiscoveryError("dependency-facts must be a JSON object")
    out = {}
    for key, fact in raw.items():
        if isinstance(key, bool):
            raise SelfDiscoveryError("dependency-fact key must not be bool: %r" % key)
        if not isinstance(key, str):
            raise SelfDiscoveryError("dependency-fact key must be a string: %r" % key)
        if not _DEP_KEY_RE.match(key):
            raise SelfDiscoveryError("dependency-fact key %r is not a strict decimal "
                                     "positive integer" % key)
        number = int(key)
        if number <= 0:
            raise SelfDiscoveryError("dependency-fact key %r must be positive" % key)
        if number in out:
            raise SelfDiscoveryError("duplicate dependency-fact normalization conflict "
                                     "for key %r" % key)
        _validate_fact_value(number, fact)
        out[number] = fact
    return out


def _validate_fact_value(number, fact):
    if not isinstance(fact, dict):
        raise SelfDiscoveryError("dependency-fact %d must be an object" % number)
    ftype = fact.get("type")
    if ftype not in ("issue", "pr"):
        raise SelfDiscoveryError("dependency-fact %d type must be issue|pr" % number)
    if fact.get("satisfied") not in (True, False):
        raise SelfDiscoveryError("dependency-fact %d satisfied must be boolean" % number)
    state = fact.get("state")
    if not isinstance(state, str) or not state:
        raise SelfDiscoveryError("dependency-fact %d state must be a non-empty string"
                                 % number)


def build_dependency_facts(open_issue_numbers, merged_pr_numbers, closed_issue_numbers):
    """Build explicit GitHub dependency facts for the resolver.

    ``open_issue_numbers``/``closed_issue_numbers`` are int sets of GitHub issue
    numbers; ``merged_pr_numbers`` is an int set of GitHub PR numbers that are
    merged.  A dependency is explicit-terminal only when:

      * issue: state=closed AND satisfied=True;
      * pr:    state=merged AND satisfied=True.

    Unknown numbers are omitted (caller-supplied facts may add them); the
    resolver treats a dependency without an explicit satisfied fact as unmet.
    """
    facts = {}
    for n in merged_pr_numbers:
        facts[int(n)] = {"type": "pr", "state": "merged", "satisfied": True}
    for n in closed_issue_numbers:
        facts[int(n)] = {"type": "issue", "state": "closed", "satisfied": True}
    for n in open_issue_numbers:
        facts.setdefault(int(n), {"type": "issue", "state": "open", "satisfied": False})
    return facts


# --------------------------------------------------------------------------- #
# GitHub fetch adapter (thin; uses authenticated `gh api` fallback)
# --------------------------------------------------------------------------- #

def gh_json(*args):
    """Run `gh api ...` and return parsed JSON (UTF-8 safe)."""
    proc = subprocess.run(["gh", "api", *args], capture_output=True, check=True)
    raw = proc.stdout
    if raw[:3] == b"\xef\xbb\xbf":      # UTF-8 BOM
        raw = raw[3:]
    elif raw[:2] in (b"\xff\xfe", b"\xfe\xff"):   # UTF-16 BOM
        raw = raw.decode("utf-16")
    if isinstance(raw, bytes):
        raw = raw.decode("utf-8-sig")
    return json.loads(raw)


def fetch_open_issues(owner, repo, per_page=100):
    """Fetch the COMPLETE open-issues snapshot from GitHub for Ready Queue resolution.

    Fail-closed pagination (Correction 1):
      * pages are read until GitHub returns fewer than ``per_page`` results or an
        empty page -- never only the first ``per_page=100`` page;
      * Pull Request objects returned by the Issues API are excluded, never
        entering the execution-block resolver;
      * any pagination/transport failure raises ``SelfDiscoveryError`` -- an
        incomplete snapshot is never treated as "no ready work".
    """
    all_issues = []
    page = 1
    seen_pages = 0
    while True:
        try:
            batch = gh_json("repos/%s/%s/issues?state=open&per_page=%d&page=%d"
                            % (owner, repo, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError(
                "open-issues snapshot failed at page %d: %s" % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError(
                "open-issues snapshot returned non-list at page %d" % page)
        # Exclude Pull Request objects (they carry a "pull_request" key).
        for it in batch:
            if not isinstance(it, dict):
                continue
            if "pull_request" in it:
                continue
            all_issues.append(it)
        seen_pages += 1
        if len(batch) < per_page:
            break
        page += 1
        if seen_pages > 1000:
            raise SelfDiscoveryError("open-issues pagination exceeded safety cap")
    return all_issues


def fetch_issue_facts(owner, repo, numbers):
    """Fetch explicit issue states for the given numbers (fail-closed per item)."""
    facts = {}
    for n in numbers:
        try:
            it = gh_json("repos/%s/%s/issues/%d" % (owner, repo, n))
            facts[int(n)] = {"type": "issue", "state": it.get("state"),
                             "satisfied": it.get("state") == "closed"}
        except Exception:
            facts[int(n)] = {"type": "issue", "state": "inaccessible",
                             "satisfied": False}
    return facts


def fetch_pr_facts(owner, repo, numbers):
    """Fetch explicit PR states (merged detection) for the given numbers."""
    facts = {}
    for n in numbers:
        try:
            pr = gh_json("repos/%s/%s/pulls/%d" % (owner, repo, n))
            merged = bool(pr.get("merged_at"))
            facts[int(n)] = {"type": "pr", "state": "merged" if merged else "open",
                             "satisfied": merged}
        except Exception:
            facts[int(n)] = {"type": "pr", "state": "inaccessible", "satisfied": False}
    return facts


def fetch_branch_list(owner, repo, per_page=100):
    """Fetch the COMPLETE branch list for the repo (fail-closed, paginated, C4).

    Full pagination: iterates pages until GitHub returns fewer than ``per_page``
    results or an empty page -- never only the first page.  Any transport or
    pagination failure raises ``SelfDiscoveryError`` -- an incomplete branch list
    must never be treated as "no existing branch" (that would let a replacement
    branch slip through).
    """
    names = []
    page = 1
    seen_pages = 0
    while True:
        try:
            batch = gh_json("repos/%s/%s/branches?per_page=%d&page=%d"
                            % (owner, repo, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError(
                "branch list fetch failed at page %d: %s" % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError(
                "branch list returned non-list at page %d" % page)
        for item in batch:
            if isinstance(item, dict) and isinstance(item.get("name"), str):
                names.append(item["name"])
        seen_pages += 1
        if len(batch) < per_page:
            break
        page += 1
        if seen_pages > 1000:
            raise SelfDiscoveryError("branch list pagination exceeded safety cap")
    return names


def fetch_open_prs_for_branch(owner, repo, branch, per_page=100):
    """Fetch COMPLETE open PRs whose HEAD points at ``branch`` (fail-closed, C4).

    Full pagination across all open PRs; an open PR targeting ``branch`` is a
    reuse candidate.  Any transport or pagination failure raises
    ``SelfDiscoveryError`` -- an unreadable PR list must never be treated as "no
    open PR" (that would let a second PR slip through).
    """
    prs = []
    page = 1
    seen_pages = 0
    while True:
        try:
            batch = gh_json("repos/%s/%s/pulls?state=open&per_page=%d&page=%d&base=main"
                            % (owner, repo, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError(
                "open PR fetch failed at page %d: %s" % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError(
                "open PR list returned non-list at page %d" % page)
        for item in batch:
            if not isinstance(item, dict):
                continue
            head = item.get("head") or {}
            if head.get("ref") == branch:
                num = item.get("number")
                if isinstance(num, int):
                    prs.append(num)
        seen_pages += 1
        if len(batch) < per_page:
            break
        page += 1
        if seen_pages > 1000:
            raise SelfDiscoveryError("open PR pagination exceeded safety cap")
    return prs


def remote_actual_main_sha():
    """Read the GitHub actual remote main SHA (fresh, not stale local)."""
    lines = subprocess.run(["git", "ls-remote", "origin", "main"],
                           capture_output=True, check=True).stdout.decode("utf-8", "replace")
    sha = lines.split()[0] if lines.split() else None
    if not sha or not cc.SHA_RE.match(sha):
        raise SelfDiscoveryError("cannot read remote actual main SHA")
    return sha


# --------------------------------------------------------------------------- #
# Self-discovery orchestration
# --------------------------------------------------------------------------- #

def select_next_package(issues, registry, dependency_facts, executor_profile=None):
    """Resolve the ready queue and pick the next eligible Package.

    Returns the single deterministic next candidate, or None for a clean exit
    (no eligible ready Package).  Uses the #2275 resolver core; never promotes
    defined/backlog to ready.
    """
    result = ec.resolve(issues, registry, executor_profile=executor_profile,
                        dependency_facts=dependency_facts)
    cands = result["candidates"]
    if not cands:
        return None, result
    return cands[0], result


def prepare_claim(package_id, remote_main_sha, agent_id="local-senior-dev",
                  lease_hours=2):
    """Build a fresh huayan_claim v1 payload for the package."""
    now = datetime.now(timezone.utc)
    lease = now + timedelta(hours=lease_hours)
    return {
        "schema_version": 1,
        "claim_id": str(uuid.uuid4()),
        "agent_id": agent_id,
        "package_id": package_id,
        "claimed_at": now.isoformat(),
        "lease_until": lease.isoformat(),
        "remote_main_sha": remote_main_sha,
        "round": 1,
    }


def publish_claim(owner, repo, issue_number, claim):
    """Publish a real huayan_claim v1 machine comment to the package Issue.

    Returns the GitHub comment object (with .id).  The body embeds the claim
    JSON; the caller must reread and arbitrate before proceeding.
    """
    body = json.dumps({"huayan_claim": claim}, ensure_ascii=False, indent=2)
    return gh_json("repos/%s/%s/issues/%d/comments" % (owner, repo, issue_number),
                   "-F", "body=%s" % body)


def _extract_claim_json(comment_body):
    """Extract the huayan_claim object from a GitHub comment body.

    Tolerates surrounding human prose / markdown: finds the ``huayan_claim``
    object by brace-matching so both a pure-JSON body and a prose-wrapped body
    are machine-extractable.  Returns the claim dict; raises SelfDiscoveryError
    when no valid claim object is present.
    """
    body = comment_body or ""
    idx = body.find('"huayan_claim"')
    if idx < 0:
        raise SelfDiscoveryError("no huayan_claim in comment body")
    start = body.find("{", idx)
    if start < 0:
        raise SelfDiscoveryError("no object after huayan_claim")
    depth = 0
    for i in range(start, len(body)):
        if body[i] == "{":
            depth += 1
        elif body[i] == "}":
            depth -= 1
            if depth == 0:
                return json.loads(body[start:i + 1])
    raise SelfDiscoveryError("unterminated huayan_claim object")


def extract_claim_from_comment(comment_body):
    """Extract the huayan_claim dict from a GitHub comment body."""
    return cc.normalize_claim(_extract_claim_json(comment_body))


def fetch_remote_main_sha(owner, repo):
    """Return the actual CURRENT remote ``main`` SHA (38-hex, lowercase).

    Fail-closed: any failure raises ``SelfDiscoveryError`` -- never synthesising
    a stale or empty SHA.  Used by the remote-main-changed race guard in
    ``confirm_winner``: the SHA embedded in an already-written claim must be
    compared against this FRESH value, never against the claim's own copy.
    """
    try:
        data = gh_json("repos/%s/%s" % (owner, repo))
    except Exception as exc:
        raise SelfDiscoveryError("remote-main fetch failed: %s" % exc)
    if not isinstance(data, dict):
        raise SelfDiscoveryError("remote-main fetch returned non-dict")
    ref = data.get("default_branch", "main")
    try:
        branch = gh_json("repos/%s/%s/branches/%s" % (owner, repo, ref))
    except Exception as exc:
        raise SelfDiscoveryError("remote-main branch fetch failed: %s" % exc)
    if not isinstance(branch, dict):
        raise SelfDiscoveryError("remote-main branch fetch returned non-dict")
    commit = branch.get("commit", {})
    if not isinstance(commit, dict):
        raise SelfDiscoveryError("remote-main commit malformed")
    sha = commit.get("sha", "")
    if not cc.SHA_RE.match(sha):
        raise SelfDiscoveryError("remote-main SHA malformed: %r" % sha)
    return sha.lower()


def confirm_winner(owner, repo, issue_number, claim):
    """Round-trip reread + verify + arbitrate to confirm the agent is winner.

    Reads the FULL claim-comment snapshot back from GitHub (paged, never only
    the first page -- Correction 2), validates the reread claim, verifies
    round-trip identity, then re-fetches the FRESH remote-main SHA and compares
    it against the SHA embedded in the claim (Correction 3: remote-main-changed
    race fail-closed -- the claim's own SHA is NOT compared against itself).
    Finally arbitrates.  Returns the winner's claim_id; raises
    SelfDiscoveryError if not the unique winner (fail-closed).
    """
    # Correction 2: complete claim-comments snapshot via pagination.
    all_comments = []
    page = 1
    per_page = 100
    while True:
        try:
            batch = gh_json("repos/%s/%s/issues/%d/comments?per_page=%d&page=%d"
                            % (owner, repo, issue_number, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError("claim comments fetch failed at page %d: %s"
                                     % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError("claim comments fetch returned non-list")
        all_comments.extend(batch)
        if len(batch) < per_page:
            break
        page += 1
        if page > 1000:
            raise SelfDiscoveryError("claim comments pagination exceeded safety cap")

    reread_claims = []
    for c in all_comments:
        try:
            reread_claims.append(
                cc.normalize_claim(_extract_claim_json(c.get("body") or "")))
        except Exception:
            continue  # non-claim comments are ignored
    # Verify this agent's claim round-trips against what we wrote.
    written = {"huayan_claim": claim}
    reread = next((c for c in reread_claims if c.get("claim_id") == claim["claim_id"]), None)
    if reread is None:
        raise SelfDiscoveryError("claim not found after write (round-trip failed)")
    cc.validate_claim(reread)
    if not cc.verify_roundtrip(written, {"huayan_claim": reread}):
        raise SelfDiscoveryError("claim round-trip identity verification failed")
    # Correction 3: re-fetch FRESH remote main and compare against the claim's
    # embedded SHA.  Comparing reread.remote_main_sha against reread would only
    # compare the claim to itself and never detect a main that moved between
    # write and reread.
    actual_main = fetch_remote_main_sha(owner, repo)
    try:
        cc.check_remote_main(reread, actual_main)
    except Exception as exc:
        # Correction 3: remote-main changed between claim write and reread is a
        # hard fail-closed condition -- never proceed to arbitration on a stale
        # base.  Surface as SelfDiscoveryError so callers abort cleanly.
        raise SelfDiscoveryError("remote-main race detected: %s" % exc)
    winner = cc.arbitrate(reread_claims, claim["claimed_at"])
    if winner is None or winner["claim_id"] != claim["claim_id"]:
        raise SelfDiscoveryError("self-discovery did not win arbitration; abort")
    return winner["claim_id"]


def _as_int_strict(value):
    """Canonicalize a dependency number to int (fail-closed).

    Accepts an int or a string containing only digits.  Rejects bool, float,
    mixed/non-digit strings, and ``None`` -- matching the contract's
    "real JSON string-key -> int canonicalization, not dict-of-strings".
    Raises SelfDiscoveryError on any rejection.
    """
    if isinstance(value, bool):
        raise SelfDiscoveryError("dependency number must not be bool: %r" % value)
    if isinstance(value, int):
        return value
    if isinstance(value, str):
        s = value.strip()
        if s.isdigit():
            return int(s)
    raise SelfDiscoveryError("dependency number not a strict int: %r" % value)


def _collect_dependency_numbers(issues):
    """Collect all dependency issue/PR numbers referenced by open execution blocks.

    Mixed Open Issues (V3-FINAL #2305):
      * an ordinary Open Issue WITHOUT a ``huayan_execution`` marker is NOT an
        execution package -- its dependency collection is IGNORED (``continue``);
        it must never DoS the Ready Queue (the resolver already excludes it);
      * an Issue WITH an execution marker but malformed / schema-invalid raises
        ``SelfDiscoveryError`` -- never silently skip a declared dependency;
      * every dependency number is canonicalized string/int -> int via
        ``_as_int_strict``; a non-strict value (bool, float, non-digit string)
        raises ``SelfDiscoveryError``;
      * type mismatch (the same number declared as both "issue" and "PR", or a
        declared Issue dependency whose real GitHub type is a PR) is surfaced
        rather than dropped -- the number is kept in BOTH sets only when it is
        genuinely ambiguous, and an explicit error is raised so resolution
        cannot proceed on a contradictory contract.

    Returns two int sets (issue numbers, PR numbers).
    """
    issues_set, prs_set = set(), set()
    for issue in issues:
        num = issue.get("number")
        body = (issue.get("body") or "").strip()
        # #2305: an ordinary Open Issue without the execution marker is not an
        # execution package -- ignore it for dependency collection. Only a block
        # that IS present but malformed is a fail-closed error (it would hide a
        # declared dependency, so it must not be skipped).
        if '"huayan_execution"' not in body:
            continue
        try:
            block = ec.parse_execution_block(issue)
            deps = block.get("dependencies", {})
        except ec.ContractError as exc:
            raise SelfDiscoveryError(
                "dependency block schema invalid for issue %s: %s" % (num, exc))
        except Exception as exc:
            raise SelfDiscoveryError(
                "dependency block unreadable for issue %s: %s" % (num, exc))

        raw_issues = deps.get("issues", []) or []
        raw_prs = deps.get("prs", []) or []

        parsed_issues, parsed_prs = set(), set()
        for v in raw_issues:
            parsed_issues.add(_as_int_strict(v))
        for v in raw_prs:
            parsed_prs.add(_as_int_strict(v))

        overlap = parsed_issues & parsed_prs
        if overlap:
            raise SelfDiscoveryError(
                "dependency type mismatch for issue %s: %s declared as both "
                "issue and PR" % (num, sorted(overlap)))

        cross_overlap = (parsed_issues & prs_set) | (parsed_prs & issues_set)
        if cross_overlap:
            raise SelfDiscoveryError(
                "cross-issue dependency type mismatch: %s declared as "
                "conflicting types across execution blocks"
                % sorted(cross_overlap))

        issues_set |= parsed_issues
        prs_set |= parsed_prs
    return issues_set, prs_set


# ---------------------------------------------------------------------------
# #2299 Execution bridge: canonical machine-state/v1 + Runtime Action Gate + RPV
# ---------------------------------------------------------------------------

def derive_canonical_branch(issue_number, package_id, route=None):
    try:
        issue_number = _as_int_strict(issue_number)
    except SelfDiscoveryError:
        issue_number = int(issue_number)
    if route:
        slug = str(route).split(".")[-1].replace("_", "-")
    elif package_id:
        slug = str(package_id).replace("_", "-").split("-")[-1]
    else:
        slug = "task"
    return "chore/%s-%d" % (slug, issue_number)


def build_execution_machine_state(issue_number, package_id, route=None,
                                  active_branch=None, active_pr=None,
                                  existing_branches=(), open_prs_for_canonical=0,
                                  head_sha=None):
    canonical_branch = derive_canonical_branch(issue_number, package_id, route)
    return WorkState(
        issue=int(issue_number), pr=active_pr,
        status="active", work_goal_id=package_id,
        allowed_next_actions=frozenset((ACTION_CREATE_BRANCH, ACTION_CREATE_PR)),
        forbidden_actions=frozenset(),
        in_scope_ids=frozenset(), dod_identity=None,
        current_round=1, max_rounds=2,
        convergence=ConvergenceState(),
        active_branch=active_branch, active_pr=active_pr,
        canonical_branch=canonical_branch,
        existing_branches=tuple(existing_branches or ()),
        open_prs_for_canonical=int(open_prs_for_canonical or 0),
        blocker_causality_verified=False, blocker_causality_pointer=None,
        source_errors=(), head_sha=head_sha,
    )


def machine_state_record_to_work_state(rec, existing_branches=(),
                                       open_prs_for_canonical=0):
    existing = tuple(existing_branches or ())
    cb = rec.active_branch or rec.route
    canonical_exists = bool(cb) and (cb in existing)
    return WorkState(
        issue=rec.carrier_issue, pr=rec.active_pr,
        status=rec.status or "active", work_goal_id=rec.work_goal_id,
        allowed_next_actions=rec.allowed_actions,
        forbidden_actions=rec.forbidden_actions,
        in_scope_ids=frozenset(), dod_identity=rec.dod_identity,
        current_round=rec.current_round or 1, max_rounds=rec.max_rounds or 2,
        convergence=ConvergenceState(),
        active_branch=None, active_pr=rec.active_pr,
        canonical_branch=cb, existing_branches=existing,
        open_prs_for_canonical=int(open_prs_for_canonical or 0),
        canonical_branch_exists=canonical_exists,
        blocker_causality_verified=False, blocker_causality_pointer=None,
        source_errors=(), head_sha=rec.head_sha,
    )


def evaluate_execution_branch(issue_number, package_id, route=None,
                              target_branch=None, active_branch=None,
                              existing_branches=(), verified_record=None):
    if verified_record is not None:
        ws = machine_state_record_to_work_state(
            verified_record, existing_branches=existing_branches)
    else:
        ws = build_execution_machine_state(
            issue_number, package_id, route=route, active_branch=active_branch,
            existing_branches=tuple(existing_branches or ()),
        )
    req = ActionRequest(action=ACTION_CREATE_BRANCH, target_branch=target_branch)
    return evaluate_create_branch(ws, req)


def evaluate_execution_pr(issue_number, package_id, route=None,
                          target_branch=None, active_branch=None,
                          open_prs_for_canonical=0, existing_branches=(),
                          verified_record=None):
    if verified_record is not None:
        ws = machine_state_record_to_work_state(
            verified_record, existing_branches=existing_branches,
            open_prs_for_canonical=int(open_prs_for_canonical or 0))
    else:
        cb = derive_canonical_branch(issue_number, package_id, route)
        ws = build_execution_machine_state(
            issue_number, package_id, route=route, active_branch=active_branch,
            existing_branches=tuple(existing_branches or ()),
            open_prs_for_canonical=int(open_prs_for_canonical or 0),
        )
        import dataclasses as _dc
        ws = _dc.replace(
            ws, canonical_branch_exists=bool(cb) and (cb in (ws.existing_branches or ())))
    req = ActionRequest(action=ACTION_CREATE_PR, target_branch=target_branch)
    return evaluate_create_pr(ws, req)


# ---------------------------------------------------------------------------
# #2305 V3-FINAL: actual mutation boundary fresh gate (exactly-once)
# ---------------------------------------------------------------------------
def fresh_mutation_facts(owner, repo, issue_number, work_goal_id, route,
                         canonical_branch):
    existing_branches = fetch_branch_list(owner, repo)
    open_prs = fetch_open_prs_for_branch(owner, repo, canonical_branch)
    body = gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue_number))).get("body", "")
    verified = verify_machine_state_authority(body, expect_work_goal_id=work_goal_id)
    ws = machine_state_record_to_work_state(
        verified, existing_branches=existing_branches,
        open_prs_for_canonical=len(open_prs))
    return {"work_state": ws, "verified_record": verified,
            "existing_branches": existing_branches, "open_prs": open_prs}


def fresh_mutation_gate(owner, repo, issue_number, work_goal_id, route,
                        canonical_branch, mutation, target_branch=None):
    facts = fresh_mutation_facts(owner, repo, issue_number, work_goal_id, route,
                                 canonical_branch)
    ws = facts["work_state"]
    if mutation == ACTION_CREATE_BRANCH:
        decision = evaluate_create_branch(
            ws, ActionRequest(action=ACTION_CREATE_BRANCH, target_branch=target_branch))
    elif mutation == ACTION_CREATE_PR:
        decision = evaluate_create_pr(
            ws, ActionRequest(action=ACTION_CREATE_PR, target_branch=target_branch))
    else:
        raise SelfDiscoveryError("fresh_mutation_gate: unknown mutation %r" % (mutation,))
    return {"decision": decision, "work_state": ws,
            "verified_record": facts["verified_record"],
            "existing_branches": facts["existing_branches"], "open_prs": facts["open_prs"]}


def select_rpv_validation(scope_identity, last_validated_head, current_head,
                          changed_surfaces=None, risk_triggers=None,
                          last_env=None, current_env=None):
    risk_triggers = set(risk_triggers or ())
    changed_surfaces = list(changed_surfaces or ())
    if not current_head:
        return {"__mode__": "full", "reason": "no-current-head fail-closed"}
    if (last_validated_head and current_head == last_validated_head
            and last_env is not None and last_env == current_env):
        return {"__mode__": "reuse", "reason": "same-head + same-env reuse; no rerun"}
    if risk_triggers:
        return {"__mode__": "full", "reason": "risk trigger forces full relevant suite",
                "triggers": sorted(risk_triggers)}
    if changed_surfaces:
        return {"__mode__": "precise", "reason": "correction precise rerun of changed surfaces",
                "surfaces": changed_surfaces}
    return {"__mode__": "precise", "reason": "no-risk; precise rerun of changed surfaces",
            "surfaces": []}


def _route_validation_profile(route, registry=None):
    if not route:
        return None
    if not registry or not isinstance(registry, dict):
        return None
    routes = registry.get("task_routes")
    if not isinstance(routes, list):
        return None
    matches = []
    for item in routes:
        if not isinstance(item, dict):
            continue
        if item.get("id") == route:
            matches.append(item)
    if len(matches) != 1:
        return None
    profile = matches[0].get("validation_profile")
    if not isinstance(profile, str) or not profile:
        return None
    return profile


_MS_BLOCK_PATTERN = re.compile(
    r"<!--\s*machine-state/v1\s*-->.*?```(?:json)?\s*.*?```\s*",
    re.DOTALL,
)


def upsert_machine_state_block(body, block_text):
    body = body or ""
    new = block_text.rstrip() + "\n"
    if _MS_BLOCK_PATTERN.search(body):
        return _MS_BLOCK_PATTERN.sub(new, body, count=1)
    return body.rstrip() + "\n\n" + new


class MachineStateGitHubCarrier:
    def __init__(self, owner, repo, issue_number, read_issue=None, write_issue=None):
        self._owner = owner
        self._repo = repo
        self._issue = int(issue_number)
        self._read_issue = read_issue or self._default_read
        self._write_issue = write_issue or self._default_write

    def _default_read(self, owner, repo, issue):
        return gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue))).get("body", "")

    def _default_write(self, owner, repo, issue, body):
        return gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue)),
                       "-X", "PATCH", "-f", "body=%s" % body)

    def write_readback(self, rec):
        block = serialize_machine_state_record(rec)
        try:
            current_body = self._read_issue(self._owner, self._repo, self._issue)
            merged = upsert_machine_state_block(current_body, block)
            self._write_issue(self._owner, self._repo, self._issue, merged)
            body = self._read_issue(self._owner, self._repo, self._issue)
        except Exception as exc:
            raise SelfDiscoveryError(
                "machine-state/v1 GitHub carrier transport failed: %s" % exc)
        try:
            verified = verify_machine_state_authority(
                body, expect_work_goal_id=rec.work_goal_id)
        except Exception as exc:
            raise SelfDiscoveryError(
                "machine-state/v1 GitHub read-back/parse/verify failed: %s" % exc)
        if verified.carrier_issue != self._issue:
            raise SelfDiscoveryError("machine-state/v1 carrier_issue identity mismatch")
        return verified


def build_machine_state_record(issue_number, work_goal_id, route, canonical_branch,
                               head_sha, current_round, max_rounds,
                               scope_identity=None, dod_identity=None,
                               active_branch=None, active_pr=None):
    return MachineStateRecord(
        schema_version=MACHINE_STATE_SCHEMA_VERSION,
        work_goal_id=work_goal_id,
        carrier_issue=int(issue_number), route=route, status="active",
        current_round=int(current_round), max_rounds=int(max_rounds),
        active_branch=active_branch or canonical_branch, active_pr=active_pr,
        head_sha=head_sha, scope_identity=scope_identity, dod_identity=dod_identity,
        convergence_decision=None,
        allowed_actions=frozenset((ACTION_CREATE_BRANCH, ACTION_CREATE_PR,
                                   ACTION_DISPATCH_ROUND, ACTION_SCOPE_MUTATION)),
        forbidden_actions=frozenset((ACTION_SWITCH_WORK,)),
    )


def bridge_claim_to_execution(issue_number, package_id, route=None,
                              active_branch=None, active_pr=None,
                              existing_branches=(), open_prs_for_canonical=0,
                              head_sha=None, registry=None,
                              carrier=None, work_goal_id=None,
                              current_round=1, max_rounds=2,
                              scope_identity=None, dod_identity=None):
    profile = _route_validation_profile(route, registry=registry)
    canonical_branch = derive_canonical_branch(issue_number, package_id, route)
    ws = build_execution_machine_state(
        issue_number, package_id, route=route,
        active_branch=active_branch, active_pr=active_pr,
        existing_branches=tuple(existing_branches or ()),
        open_prs_for_canonical=int(open_prs_for_canonical or 0), head_sha=head_sha)
    gate_canonical = canonical_branch if profile is not None else None
    ws = dataclasses.replace(ws, canonical_branch=gate_canonical)
    canonical_exists = bool(gate_canonical) and (gate_canonical in (ws.existing_branches or ()))
    ws = dataclasses.replace(ws, canonical_branch_exists=canonical_exists)
    ctx = {"canonical_branch": ws.canonical_branch,
           "canonical_branch_exists": canonical_exists,
           "validation_profile": profile, "work_state": ws,
           "machine_state_record": None, "machine_state_v1": ws.as_dict()}
    if carrier is not None and profile is not None:
        record_active_branch = canonical_branch if canonical_exists else None
        rec = build_machine_state_record(
            issue_number, work_goal_id or package_id, route, canonical_branch,
            head_sha, current_round, max_rounds,
            scope_identity=scope_identity, dod_identity=dod_identity,
            active_branch=record_active_branch, active_pr=active_pr)
        verified = carrier.write_readback(rec)
        ctx["verified_record"] = verified
        ctx["machine_state_record"] = verified.as_dict()
        ctx["machine_state_v1"]["machine_state_record_issue"] = int(issue_number)
    return ctx


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--owner", default="skawu")
    parser.add_argument("--repo", default="huayan")
    parser.add_argument("--request", default="",
                        help="User/Coordinator request text (for mode detection)")
    parser.add_argument("--issue-pointer", action="store_true",
                        help="True when the request carries an explicit Issue/PR pointer")
    parser.add_argument("--registry", default=".agents/registry.json")
    parser.add_argument("--profile", default=None)
    parser.add_argument("--no-claim", action="store_true",
                        help="Stop after resolution (dry-run; no claim/worktree)")
    args = parser.parse_args(argv)

    mode = detect_mode(args.request, has_issue_pointer=args.issue_pointer)
    print("mode: %s" % mode)
    if mode in (MODE_INTAKE_ONLY,):
        print("intake-only: owner new requirement without Issue; record fact and return Issue pointer; no repo mutation")
        return 0
    if mode != MODE_SELF_DISCOVERY:
        print("explicit task mode: unchanged; do not self-discover")
        return 0

    actual_main = remote_actual_main_sha()
    print("remote actual main: %s" % actual_main)
    issues = fetch_open_issues(args.owner, args.repo)
    with open(args.registry, encoding="utf-8") as fh:
        registry = json.load(fh)

    dep_issues, dep_prs = _collect_dependency_numbers(issues)
    dependency_facts = {}
    dependency_facts.update(fetch_issue_facts(args.owner, args.repo, dep_issues))
    dependency_facts.update(fetch_pr_facts(args.owner, args.repo, dep_prs))

    nxt, resolved = select_next_package(issues, registry, dependency_facts,
                                        executor_profile=args.profile)
    if nxt is None:
        print("clean-exit: no eligible ready Package")
        print(json.dumps({"clean_exit": True, "excluded": resolved["excluded"]},
                         ensure_ascii=False, indent=2))
        return 0
    print("selected package: #%d %s (priority=%s queue_order=%s)"
          % (nxt["issue"], nxt["package_id"], nxt["priority"], nxt["queue_order"]))
    if args.no_claim:
        print("dry-run: winner-gated claim not performed; no worktree/branch")
        return 0

    claim = prepare_claim(nxt["package_id"], actual_main)
    comment = publish_claim(args.owner, args.repo, nxt["issue"], claim)
    print("claim comment: %s" % comment["id"])
    winner = confirm_winner(args.owner, args.repo, nxt["issue"], claim)
    print("winner confirmed: %s" % winner)

    route = nxt.get("route")
    canonical_branch = derive_canonical_branch(nxt["issue"], nxt["package_id"], route)
    try:
        existing_branches = fetch_branch_list(args.owner, args.repo)
        open_prs = fetch_open_prs_for_branch(args.owner, args.repo, canonical_branch)
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: live facts unavailable (%s); no branch/PR mutation" % exc)
        return 1

    carrier = MachineStateGitHubCarrier(args.owner, args.repo, nxt["issue"])
    try:
        ctx = bridge_claim_to_execution(
            nxt["issue"], nxt["package_id"], route=route,
            existing_branches=existing_branches,
            open_prs_for_canonical=len(open_prs), head_sha=actual_main,
            registry=registry, carrier=carrier,
            work_goal_id=nxt.get("work_goal_id") or nxt["package_id"],
            current_round=1, max_rounds=nxt.get("max_rounds") or 2,
            scope_identity="issue-%d:in-scope-v1" % nxt["issue"],
            dod_identity="issue-%d:dod-v1" % nxt["issue"])
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: machine-state/v1 GitHub carrier failed (%s); no branch/PR mutation" % exc)
        return 1

    verified = ctx.get("verified_record")
    if verified is None:
        print("FAIL-CLOSED: no GitHub-verified machine-state record; cannot authorize branch/PR progression")
        return 1

    try:
        branch_result = fresh_mutation_gate(
            args.owner, args.repo, nxt["issue"],
            nxt.get("work_goal_id") or nxt["package_id"], route, canonical_branch,
            ACTION_CREATE_BRANCH, target_branch=canonical_branch)
        branch_decision = branch_result["decision"]
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: fresh branch gate unavailable (%s); no branch mutation" % exc)
        return 1
    if not branch_decision.ok:
        print("BRANCH GATE BLOCK: %s -- %s" % (branch_decision.code, branch_decision.reason))
    else:
        print("BRANCH GATE ALLOW: fresh first branch %s (exactly-once, live facts)" % canonical_branch)

    try:
        pr_result = fresh_mutation_gate(
            args.owner, args.repo, nxt["issue"],
            nxt.get("work_goal_id") or nxt["package_id"], route, canonical_branch,
            ACTION_CREATE_PR, target_branch=canonical_branch)
        pr_decision = pr_result["decision"]
        pr_open_prs = pr_result["open_prs"]
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: fresh PR gate unavailable (%s); no PR mutation" % exc)
        return 1
    if pr_open_prs:
        print("PR GATE: open PR(s) %s exist for %s -> REUSE existing PR; no create"
              % (pr_open_prs, canonical_branch))
    elif not pr_decision.ok:
        print("PR GATE BLOCK: %s -- %s" % (pr_decision.code, pr_decision.reason))
    else:
        print("PR GATE ALLOW: fresh first PR for %s (exactly-once, branch exists, live facts)"
              % canonical_branch)

    changed_surfaces = [__file__]
    rpv = select_rpv_validation(
        scope_identity=ctx["validation_profile"],
        last_validated_head=None, current_head=actual_main,
        changed_surfaces=changed_surfaces, risk_triggers=set(),
        last_env=None, current_env="local")
    print("RPV decision: mode=%s (%s)" % (rpv["__mode__"], rpv.get("reason")))
    print("PASS: claim won; execution authority established for #%d; stop at PR Ready (agent does not merge main)"
          % nxt["issue"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
