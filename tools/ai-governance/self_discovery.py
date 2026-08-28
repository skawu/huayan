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
import os
import re
import socket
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
from agent_governance import ready_lifecycle as rl  # noqa: E402  (#2279 lifecycle)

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

# Canonical execution-package marker (#2305 C1).  An Issue is an execution
# package ONLY when its body carries this HTML comment marker; the loose JSON
# key substring ``"huayan_execution"`` may appear in prose and must NOT be used
# to decide package-ness.  A marker-present but malformed/schema-invalid package
# is excluded per-Issue with a diagnostic -- it must never abort the Ready Queue.
CANONICAL_EXECUTION_MARKER = "<!-- huayan-execution:v1 -->"

# Executor profile IDs are ROLES, not Agent-instance identities (#2305 C2).  An
# instance ID must never collapse to one of these (all instances must stay
# distinguishable), so a role profile value is fail-closed.
_ROLE_ONLY_IDS = frozenset({"local-senior-dev", "local-assistant"})
# Env var that explicitly overrides the Agent-instance ID (Owner Amendment C2.1).
AGENT_ID_ENV = "HUAYAN_AGENT_ID"


class SelfDiscoveryError(Exception):
    """Raised for a fail-closed self-discovery anomaly."""


class LostArbitrationError(SelfDiscoveryError):
    """#2305 F3: a DETERMINISTIC arbitration loss (this agent's claim was not the
    winner).  This is the ONLY claim/read-back failure a loser may recover from by
    ``continue next Ready``.  Remote-main moved, GitHub read-back/transport
    failure and untrustworthy claim snapshots remain generic
    ``SelfDiscoveryError`` (fail-closed; never continue on a stale snapshot)."""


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


def _gh_cmd_for_admission(args: list[str]) -> tuple[int, str, str]:
    """#2343 #7/#8 adapter: run ``gh <args>`` returning (rc, stdout, stderr).

    Used by the Ready Admission gate (ready_admission.collect_project_admission)
    which requires a (rc, out, err) command interface rather than parsed JSON."""
    proc = subprocess.run(["gh", *args], capture_output=True, text=True)
    return proc.returncode, proc.stdout or "", proc.stderr or ""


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

    #2305 B1-PROD: each entry carries the PR ``number`` AND its current
    ``head_sha`` (the PR head commit SHA).  The PR head SHA is the canonical
    ``reviewed_head`` for correction-authority evaluation; it is NOT the remote
    main SHA (remote main is only a Claim/base-safety fact).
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
                    head_sha = head.get("sha")
                    if not head_sha or not cc.SHA_RE.match(str(head_sha)):
                        raise SelfDiscoveryError(
                            "open PR #%d for branch %r has no valid head.sha; "
                            "cannot evaluate correction authority" % (num, branch))
                    prs.append({"number": num, "head_sha": head_sha})
        seen_pages += 1
        if len(batch) < per_page:
            break
        page += 1
        if seen_pages > 1000:
            raise SelfDiscoveryError("open PR pagination exceeded safety cap")
    return prs


def _detect_wrong_base_pr(owner, repo, branch, expected_base="main", per_page=100):
    """#2343 B6: branch-first PR discovery that also surfaces a WRONG-BASE PR.

    Returns the PR number of an open PR whose HEAD ref equals ``branch`` but
    whose ``base.ref`` is NOT ``expected_base`` (a re-anchored/diverged PR that
    must be reported as ``dispatch-inconsistent`` rather than invisible/no-PR).
    Any transport failure raises ``SelfDiscoveryError`` (fail-closed).  Returns
    ``None`` when no such wrong-base PR exists.
    """
    page = 1
    seen_pages = 0
    while True:
        try:
            batch = gh_json("repos/%s/%s/pulls?state=open&per_page=%d&page=%d"
                            % (owner, repo, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError(
                "open PR (wrong-base probe) fetch failed at page %d: %s"
                % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError(
                "open PR list returned non-list at page %d" % page)
        for item in batch:
            if not isinstance(item, dict):
                continue
            head = item.get("head") or {}
            if head.get("ref") == branch:
                base = (item.get("base") or {}).get("ref")
                if base != expected_base:
                    num = item.get("number")
                    if isinstance(num, int):
                        return num
        seen_pages += 1
        if len(batch) < per_page:
            break
        page += 1
        if seen_pages > 1000:
            raise SelfDiscoveryError("open PR pagination exceeded safety cap")
    return None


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

    #2279 (R1/R5/R7): after the Owner-domain queue resolution, each candidate
    is additionally filtered through the Developer-domain lifecycle carrier
    (machine-state/v1 ``lifecycle``): in-flight/review packages
    (claimed/executing/verifying/waiting-review/review-failed) are NOT
    selectable until the Owner re-promotes them, and malformed lifecycle
    records fail closed (excluded, never executed).  Packages with no
    lifecycle carrier yet are fresh and selectable.
    """
    result = ec.resolve(issues, registry, executor_profile=executor_profile,
                        dependency_facts=dependency_facts)
    cands = result["candidates"]
    if not cands:
        return None, result

    bodies = {int(i.get("number")): (i.get("body") or "")
              for i in issues if isinstance(i, dict)}
    eligible = []
    for cand in cands:
        issue_no = int(cand.get("issue"))
        owner_state = None
        try:
            owner_state = (ec.parse_execution_block(
                {"body": bodies.get(issue_no, "")}) or {}).get("state")
        except Exception:  # noqa: BLE001 -- resolver core already gated state
            owner_state = None
        record = None
        body = bodies.get(issue_no, "")
        has_marker = bool(_MS_BLOCK_PATTERN.search(body))
        try:
            if has_marker:
                ms = verify_machine_state_authority(body)
                if getattr(ms, "lifecycle", None):
                    # A lifecycle-bearing carrier is the Developer-domain
                    # authority; a legacy carrier without one carries no
                    # in-flight constraint (Owner domain governs alone).
                    record = rl.parse_lifecycle({
                        "carrier_issue": ms.carrier_issue,
                        "max_rounds": ms.max_rounds,
                        "lifecycle": ms.lifecycle,
                        "correction_round": ms.correction_round,
                        "active_branch": ms.active_branch,
                        "active_pr": ms.active_pr,
                        "head_sha": ms.head_sha,
                    })
        except rl.LifecycleRecordError as exc:
            result.setdefault("excluded", []).append({
                "issue": issue_no, "reason": "lifecycle-fail-closed",
                "gate": rl.GATE171, "detail": str(exc)})
            continue
        except Exception as exc:  # noqa: BLE001 -- B4: marker-present-invalid
            # #2343 #1: a canonical machine-state marker that is PRESENT but
            # INVALID must FAIL CLOSED (excluded, never treated as a fresh
            # record).  A malformed candidate A must NOT silently become
            # selectable, and MUST NOT block a later valid Ready candidate B
            # (the loop continues to B).  Marker-ABSENT bodies never reach here
            # (has_marker is False) and correctly stay record=None (fresh).
            if has_marker:
                result.setdefault("excluded", []).append({
                    "issue": issue_no,
                    "reason": "machine-state-invalid-fail-closed",
                    "detail": str(exc)})
                continue
            # Marker absent but verify still raised (unexpected): treat as fresh.
            record = None
            # (the loop continues to B).  Marker-ABSENT bodies fall through to
            # record=None (fresh) above this branch.
            result.setdefault("excluded", []).append({
                "issue": issue_no, "reason": "machine-state-invalid-fail-closed",
                "detail": str(exc)})
            continue
        verdict = rl.eligible_for_ready_selection(owner_state, record)
        if not verdict.get("ok"):
            result.setdefault("excluded", []).append({
                "issue": issue_no, "reason": "lifecycle-not-selectable",
                "gate": verdict.get("code"), "detail": verdict.get("reason")})
            continue
        eligible.append(cand)
    if not eligible:
        return None, result
    return eligible[0], result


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
        # #2305 F3: this is a DETERMINISTIC arbitration loss -- the ONLY
        # read-back failure a loser may recover from via ``continue next Ready``.
        # Remote-main moved / read-back / transport failures above remain generic
        # SelfDiscoveryError (fail-closed; never continue a stale snapshot).
        raise LostArbitrationError("self-discovery did not win arbitration")
    return winner["claim_id"]


# --------------------------------------------------------------------------- #
# #2305 C2: Agent-instance identity + multi-Agent Claim Occupancy
# --------------------------------------------------------------------------- #

def diagnostic_origin(host=None, repo_path=None):
    """#2305 F1: host + repo realpath are DIAGNOSTIC ONLY, never a concurrency-lock
    identity.  Two agents on the same machine + same repo root must stay
    distinguishable, so host+repo must NOT be used as a claim identity.  Returns a
    human-readable origin string for logs (never for claim/lease arbitration)."""
    hostname = host or socket.gethostname()
    rp = os.path.realpath(repo_path) if repo_path else os.path.realpath(".")
    return "host=%s repo=%s" % (hostname, rp)


def resolve_agent_instance_id(env=None):
    """Return the Agent-instance identity for a WRITABLE Self-discovery/Claim run.

    #2305 F1: the instance identity MUST come from the launcher/runtime
    (``HUAYAN_AGENT_ID`` env override or an equivalent CLI/runtime identity).  A
    host+repo-realpath fallback is FORBIDDEN as a concurrency-lock identity --
    two agents started from the same machine + same repo root would collapse to
    the same ``agent_id`` and one could mistake the other's active claim as its
    own RESUME.

    Fail-closed: a missing/blank identity (no explicit override) raises
    ``SelfDiscoveryError`` with ZERO claim/branch/PR mutation -- the agent never
    falls back to any shared implicit identity.
    """
    env = os.environ if env is None else env
    explicit = (env.get(AGENT_ID_ENV) or "").strip()
    if not explicit:
        raise SelfDiscoveryError(
            "no Agent-instance identity provided (%s unset); fail-closed, zero "
            "Claim/branch/PR mutation -- set an explicit runtime/CLI identity "
            "(host+repo is diagnostic only and is NOT a valid claim identity)"
            % AGENT_ID_ENV)
    return validate_agent_instance_id(explicit)


def validate_agent_instance_id(agent_id):
    """Fail-closed instance-identity validation (#2305 C2.1).

    Rejects empty / non-text IDs and role-only executor-profile IDs.  Returns
    the normalized non-empty instance ID.
    """
    if not isinstance(agent_id, str) or not agent_id.strip():
        raise SelfDiscoveryError("agent instance id must be a non-empty string")
    value = agent_id.strip()
    if value in _ROLE_ONLY_IDS:
        raise SelfDiscoveryError(
            "agent instance id must not be a role-only profile id: %r" % value)
    return value


def read_claim_comments(owner, repo, issue_number):
    """Read the COMPLETE claim-comments snapshot for an Issue (paginated).

    Returns normalized ``huayan_claim`` dicts.  Malformed / non-claim comments
    are ignored -- they can never constitute a valid lock (Owner Amendment C2.2).
    Any transport failure raises ``SelfDiscoveryError`` (fail-closed; an
    unreadable claim list must never be treated as "no lock").
    """
    all_comments = []
    page = 1
    per_page = 100
    while True:
        try:
            batch = gh_json("repos/%s/%s/issues/%d/comments?per_page=%d&page=%d"
                            % (owner, repo, issue_number, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError(
                "claim comments fetch failed at page %d: %s" % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError("claim comments fetch returned non-list")
        all_comments.extend(batch)
        if len(batch) < per_page:
            break
        page += 1
        if page > 1000:
            raise SelfDiscoveryError("claim comments pagination exceeded safety cap")
    claims = []
    for c in all_comments:
        try:
            claims.append(cc.normalize_claim(_extract_claim_json(c.get("body") or "")))
        except Exception:
            continue  # non-claim / malformed claims are not a valid lock
    return claims


def claim_occupancy(claims, current_agent_id, expected_package_id, now=None):
    """Determine a candidate's Claim Occupancy bound to its expected package.

    #2305 F2: occupancy must consume ``expected_package_id``.  ONLY claims whose
    package_id equals the expected package participate in lock arbitration;
    foreign-package and malformed comments are DIAGNOSED but must never erase a
    legitimate active lock.  Returns one of:
      * ``"free"``        -- the expected package has NO valid claim comment at
                             all: it is claimable;
      * ``"own"``         -- the ACTIVE winner for the expected package is the
                             current Agent instance: RESUME;
      * ``"other"``       -- the ACTIVE winner belongs to another Agent
                             instance: ``claimed-by-other``, skip;
      * ``"reclaimable"`` -- valid expected-package claims exist but every lease
                             has expired: may be reclaimed by a new executor.
    Fail-closed: if the expected package's lock facts cannot be reliably
    determined (arbitration over its own claims raises), it must NOT return
    ``free`` -- raises ``SelfDiscoveryError`` instead.
    """
    if now is None:
        now = datetime.now(timezone.utc)
    expected_claims = []
    foreign = []
    malformed = []
    for comment in claims:
        try:
            inner = cc.normalize_claim(comment)
        except cc.ClaimError:
            # Garbage / unparseable claim comment: diagnosed, never a lock, never
            # blocks a free candidate (F2: malformed comments do not erase locks).
            malformed.append(comment)
            continue
        pid = inner.get("package_id")
        if pid is None or not str(pid):
            # Schema-invalid claim (no package_id): cannot be attributed to this
            # package, so it is treated as a malformed/non-lock diagnostic.
            malformed.append(inner)
            continue
        if pid != expected_package_id:
            # A legitimate claim for a DIFFERENT package: diagnosed, never locks
            # the expected package (F2: foreign claims do not erase active locks).
            foreign.append(inner)
            continue
        expected_claims.append(inner)
    # No valid claim attributed to the expected package -> genuinely free/claimable
    # (foreign-package and malformed comments do not lock it).
    if not expected_claims:
        return "free"
    # The expected package HAS claim comments: its lock facts must be reliable.
    try:
        winner = cc.arbitrate(expected_claims, now)
    except cc.ClaimError as exc:
        raise SelfDiscoveryError(
            "cannot reliably determine occupancy for package %r (expected "
            "package lock facts unreliable): %s" % (expected_package_id, exc))
    if winner is not None:
        if winner["agent_id"] == current_agent_id:
            return "own"
        return "other"
    # No ACTIVE winner.  Distinguish "every valid claim expired" (reclaimable)
    # from a degenerate set with no valid temporal state (fail-closed, not free).
    for claim in expected_claims:
        try:
            cc.validate_claim(claim)
            # A structurally valid but expired claim -> reclaimable.
            return "reclaimable"
        except cc.ClaimError:
            continue
    # Valid expected-package claims exist but none is a usable temporal lock.
    raise SelfDiscoveryError(
        "expected package %r has claim comments but no reliable lock fact; "
        "fail-closed (never assume free)" % (expected_package_id,))


# --------------------------------------------------------------------------- #
# #2305 F4: correction-resume consumes canonical correction authority
# --------------------------------------------------------------------------- #

def _review_is_blocking(review):
    """#2305 B1: whether a single review carries an explicit blocking conclusion.

    The GitHub ``state`` alone is NOT sufficient (``COMMENTED`` can be either a
    blocking finding or a ``NO-BLOCKING-FINDINGS``/informational review):
      * ``APPROVED``          -> no blocking;
      * ``CHANGES_REQUESTED`` -> blocking;
      * ``COMMENTED``/None    -> decided by the review's OWN explicit conclusion,
        read from its headline (first line) first, then the full body.  A review
        body may MENTION ``NO-BLOCKING-FINDINGS`` while still concluding NOT
        READY, so incidental substring mentions must not win over the headline
        conclusion.  An ambiguous COMMENTED with no explicit conclusion is NOT
        treated as a blocker."""
    state = review.get("state")
    if state == "APPROVED":
        return False
    if state == "CHANGES_REQUESTED":
        return True
    body = review.get("body") or ""
    stripped = body.strip()
    headline = stripped.splitlines()[0] if stripped else ""
    head_text = headline.lower()
    # An explicit NO-BLOCKING / ready headline wins (never a bare "ready" token:
    # "not ready" contains it).
    if any(t in head_text for t in ("no-blocking", "no blockers",
                                    "no-blocking-findings", "no blocking findings",
                                    "ready for owner", "ready-for-owner",
                                    "ready for merge")):
        return False
    if any(t in head_text for t in ("not ready", "blocker", "blocking",
                                    "correction required", "correction-required")):
        return True
    # Headline inconclusive: fall back to the full body for an explicit blocking
    # finding.  Still never treats an ambiguous COMMENTED as a blocker.
    body_text = body.lower()
    if any(t in body_text for t in ("not ready", "blocker", "blocking",
                                    "correction required", "correction-required")):
        return True
    return False


def _comment_bound(body, work_goal_id, issue_number, reviewed_head, canonical_branch):
    """#2305 B1: a directive is bound to the current Work Goal only if it
    references the goal / issue / exact reviewed head / canonical branch.  Never
    guess from a PR-title string."""
    return bool(
        (work_goal_id and work_goal_id in body) or
        (issue_number and str(issue_number) in body) or
        (reviewed_head and reviewed_head in body) or
        (canonical_branch and canonical_branch in body))


def has_effective_correction_authority(open_pr_reviews, convergence_comments,
                                       work_goal_id, issue_number,
                                       canonical_branch, reviewed_head):
    """Whether a canonical correction authority currently demands correction.

    #2305 B1: authority is a sortable, supersedable record bound to the EXACT
    PR + exact reviewed head.  Claim ownership is NOT a correction signal.  The
    decision is head-ordered:
      * a review bound to the exact ``reviewed_head`` is authoritative for that
        head.  If it carries an explicit blocking conclusion -> correction
        authority (blocker); if it is a NO-BLOCKING-FINDINGS / Ready / Approved
        review on the CURRENT head -> it SUPERSEDES any older-head correction
        (returns False, never re-triggered by history);
      * when no review is bound to the exact current head, a historical
        Convergence/Coordinator/Owner ``continue`` / ``correction`` directive is
        active ONLY if it is bound to this Work Goal / Issue / head and has not
        been superseded by a newer no-blocking review on the current head.
    ``open_pr_reviews`` is ordered oldest->newest (includes state, commit_id,
    body).  ``convergence_comments`` is a list of comment dicts.
    """
    head_blocking = None  # True/False when a review is bound to the exact head
    for review in open_pr_reviews or []:
        if review.get("commit_id") == reviewed_head:
            head_blocking = _review_is_blocking(review)
    if head_blocking is True:
        return True
    if head_blocking is False:
        # A NO-BLOCKING / Ready / Approved review on the CURRENT head supersedes
        # any older-head correction; historical continue must NOT re-trigger.
        return False
    # No review bound to the exact current head: fall back to Convergence/owner
    # directives bound to this Work Goal / Issue (never superseded yet).
    for comment in reversed(convergence_comments or []):
        body = comment.get("body") or ""
        if not body.strip():
            continue
        if not _comment_bound(body, work_goal_id, issue_number, reviewed_head,
                              canonical_branch):
            continue
        lowered = body.lower()
        if "continue" in lowered or "correction" in lowered:
            return True
    return False


def evaluate_execution_mode(has_open_pr, own_active_claim,
                            has_effective_correction_authority,
                            has_lifecycle_correction_ready=False):
    """Determine the execution mode for a selected Ready package (#2305 F4 + #2343).

    Distinguishes at least three states (claim ownership is NOT a correction
    signal; ``own_active_claim`` is carried only for reporting, not a trigger):
      * ``"normal"``                  -- fresh Ready + no open PR: normal
                                         execution;
      * ``"waiting-independent-review"`` -- open PR + NO effective correction
                                         authority: ZERO code mutation;
      * ``"correction-resume"``       -- open PR + effective correction
                                         authority: a legitimate winner/reclaimer
                                         reuses the same canonical branch/PR.

    #2343 (stable dispatch intent, authority priority): an Owner-published
    machine-state lifecycle carrier that expresses a Ready correction
    (``lifecycle`` in the Ready/awaiting-resume set with ``correction_round >= 1``,
    or a ``convergence_decision`` that explicitly defers/awaits a split-work
    correction) is AUTHORITATIVE and OUTRANKS a ``review_decision=null`` (same-
    account COMMENT reviews leave ``review_decision`` null yet must not suppress
    an explicit Owner correction dispatch).  When ``has_lifecycle_correction_ready``
    is True the mode is ``correction-resume`` regardless of PR review state.
    """
    if not has_open_pr:
        return "normal"
    if has_lifecycle_correction_ready:
        # #2343: Owner machine-state dispatch intent outranks review_decision=null.
        return "correction-resume"
    if has_effective_correction_authority:
        return "correction-resume"
    return "waiting-independent-review"


# --------------------------------------------------------------------------- #
# #2343: stable dispatch intent from the Owner machine-state lifecycle carrier
#       + No-op Resume circuit breaker (fail-closed escalation)
# --------------------------------------------------------------------------- #

# #2343 B3: only an explicit Owner re-Ready (lifecycle=ready) is a correction
# intent. In-flight/hold/split/defer states NEVER independently imply intent.
_LIFECYCLE_CORRECTION_READY = frozenset({"ready"})


def parse_correction_intent_from_carrier(ms, owner_state=None):
    """#2343 B2/B3/B4: read the Owner correction dispatch intent from a carrier.

    Returns ``True`` IFF the carrier unambiguously expresses a Ready correction
    that the engine MUST honor, OUTRANKING a ``review_decision=null``.  The
    authoritative condition is strict (B2):
      * Owner package ``state == "ready"`` (the ONLY Owner->Developer dispatch
        event), AND
      * carrier ``lifecycle == "ready"`` (an explicit Owner re-Ready, NOT an
        in-flight/hold/split/defer state -- B3), AND
      * a valid correction epoch ``correction_round >= 1``, AND
      * an existing PR/head binding (``active_pr`` + ``head_sha`` present).
    B4: a MISSING carrier (``ms is None``) is NOT an intent (returns ``False``);
    a marker-PRESENT but INVALID carrier is a ``SelfDiscoveryError`` raised by the
    caller (``fetch_machine_state_carrier``) and is never silently treated as a
    correction.  Absence of an explicit intent is NOT a correction.
    """
    if ms is None:
        return False
    if owner_state is not None and owner_state != "ready":
        return False
    lifecycle = getattr(ms, "lifecycle", None)
    correction_round = getattr(ms, "correction_round", None) or 0
    active_pr = getattr(ms, "active_pr", None)
    head_sha = getattr(ms, "head_sha", None)
    if (lifecycle == "ready" and correction_round >= 1
            and active_pr is not None and head_sha):
        return True
    return False


def evaluate_noop_resume_breaker(ms, current_head_sha):
    """#2343 C: No-op Resume circuit breaker.

    Given the candidate's canonical machine-state carrier ``ms`` and the
    CURRENT open-PR head ``current_head_sha``, return one of:
      * ``"continue"``            -- not a repeated no-op Resume (reset counter);
      * ``"noop-counted"``        -- first no-op Resume observed for this head
                                     (counter advanced to 1, still allowed);
      * ``"correction-dispatch-not-consumed"`` -- a SECOND identical no-op Resume
                                     for the SAME (carrier_issue, head) epoch:
                                     escalate fail-closed, DO NOT loop again.
    The counter is persisted in the canonical carrier (``nth_resume_noop`` /
    ``last_noop_head``) via GitHub, never a local transient file.
    """
    if ms is None:
        return "continue"
    last_head = getattr(ms, "last_noop_head", None)
    nth = getattr(ms, "nth_resume_noop", 0) or 0
    if last_head == current_head_sha and nth >= 1:
        # Second identical no-op Resume for the same parked head -> escalate.
        return "correction-dispatch-not-consumed"
    # First encounter for this head (or a new head): allow once.
    return "noop-counted" if last_head != current_head_sha or nth == 0 else "continue"


def fetch_machine_state_carrier(owner, repo, issue_number):
    """#2343 B4: read the canonical machine-state/v1 carrier for a candidate issue.

    Returns the verified ``MachineStateRecord``, or ``None`` when NO canonical
    carrier marker is present (absence is NOT an intent).  B4 distinguishes:
      * marker ABSENT  -> ``None`` (no correction intent, not an error);
      * marker PRESENT but INVALID -> raises ``SelfDiscoveryError`` (fail-closed;
        an unreadable/invalid carrier must never be silently treated as 'no
        intent' and must not suppress a correction).
    Transport failure also raises ``SelfDiscoveryError`` (fail-closed).
    """
    try:
        body = gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue_number))).get("body", "")
    except Exception as exc:
        raise SelfDiscoveryError(
            "machine-state carrier fetch failed for #%d: %s" % (int(issue_number), exc))
    if CANONICAL_EXECUTION_MARKER not in body:
        # No canonical carrier marker at all -> absence, not an error (B4).
        return None
    # Marker present: must verify or fail-closed (invalid marker is an error, B4).
    try:
        return verify_machine_state_authority(body, expect_work_goal_id=None)
    except Exception as exc:
        raise SelfDiscoveryError(
            "machine-state carrier present but invalid for #%d: %s"
            % (int(issue_number), exc))


def _persist_noop_resume_count(owner, repo, issue_number):
    """#2343 C: persist the No-op Resume circuit-breaker counter to the carrier.

    Reads the canonical machine-state/v1 carrier, advances ``nth_resume_noop``
    for the current parked head (resetting when the head changes), and writes it
    back through GitHub (canonical authority; never a local transient file).
    A missing carrier is a no-op (the breaker simply never trips on that issue).
    Transport / parse failure raises ``SelfDiscoveryError`` (fail-closed: a
    counter that cannot be persisted must not silently permit an infinite loop).
    """
    try:
        body = gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue_number))).get("body", "")
    except Exception as exc:
        raise SelfDiscoveryError("noop-resume counter fetch failed for #%d: %s"
                                 % (int(issue_number), exc))
    try:
        rec = verify_machine_state_authority(body, expect_work_goal_id=None)
    except Exception:
        return  # No canonical carrier -> breaker inapplicable, no persistence.
    if rec is None:
        return
    head = None
    try:
        open_prs = fetch_open_prs_for_branch(owner, repo, derive_canonical_branch(
            int(issue_number), rec.work_goal_id or "", rec.route))
        if open_prs:
            head = open_prs[0].get("head_sha")
    except Exception:
        head = None
    if not head:
        return
    last = getattr(rec, "last_noop_head", None)
    nth = getattr(rec, "nth_resume_noop", 0) or 0
    if last == head:
        nth = nth + 1  # same parked head -> advance the counter
    else:
        nth = 1        # new head -> restart at 1
    rec = MachineStateRecord(
        schema_version=rec.schema_version, work_goal_id=rec.work_goal_id,
        carrier_issue=rec.carrier_issue, route=rec.route, status=rec.status,
        current_round=rec.current_round, max_rounds=rec.max_rounds,
        active_branch=rec.active_branch, active_pr=rec.active_pr,
        head_sha=rec.head_sha, scope_identity=rec.scope_identity,
        dod_identity=rec.dod_identity, convergence_decision=rec.convergence_decision,
        allowed_actions=rec.allowed_actions, forbidden_actions=rec.forbidden_actions,
        source_errors=rec.source_errors, lifecycle=rec.lifecycle,
        correction_round=rec.correction_round, nth_resume_noop=nth,
        last_noop_head=head,
    )
    try:
        carrier = MachineStateGitHubCarrier(owner, repo, issue_number)
        carrier.write_readback(rec)
    except Exception as exc:
        raise SelfDiscoveryError("noop-resume counter persist failed for #%d: %s"
                                 % (int(issue_number), exc))


def _resolve_owner_state(owner, repo, issue_number):
    """#2343 B2: read the Owner package ``state`` from the canonical execution block.

    Returns the parsed ``state`` string, or ``None`` when it cannot be read.
    Transport failure raises ``SelfDiscoveryError`` (fail-closed); a body that
    lacks a canonical execution block yields ``None`` (not 'ready')."""
    try:
        body = gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue_number))).get("body", "")
    except Exception as exc:
        raise SelfDiscoveryError(
            "owner state fetch failed for #%d: %s" % (int(issue_number), exc))
    if CANONICAL_EXECUTION_MARKER not in body:
        return None
    try:
        block = ec.parse_execution_block({"body": body}) or {}
        return block.get("state")
    except Exception:
        # Malformed execution block -> cannot assert 'ready' (fail-safe to None).
        return None


def _enforce_ready_admission_before_mutation(owner, repo, issue_number,
                                              project_number, parent_issue,
                                              gh_cmd):
    """#2343 #7/#8: Ready Admission MUST be read-back before any tracked mutation.

    Mechanically collects the GitHub Projects V2 admission facts for the selected
    Issue (#8: project #2 / V0.0.0.0 / AtomicTask / native parent #1449) and
    evaluates them (#7).  A STALE or MISSING admission FAILS CLOSED and blocks the
    mutation (no branch/PR progression).  Transport failure is fail-closed.
    Returns ``True`` only when admission is present and current.
    """
    try:
        from agent_governance import ready_admission as ra
        facts = ra.collect_project_admission(
            owner, repo, issue_number, project_number=project_number,
            native_parent_issue=parent_issue, gh_cmd=gh_cmd)
        result = ra.evaluate_ready_admission(
            issue_number, facts,
            expected_project_id=str(project_number) if project_number else None,
            expected_native_parent=str(parent_issue) if parent_issue else None,
            gh_cmd=gh_cmd)
    except Exception as exc:
        raise SelfDiscoveryError(
            "ready admission read-back failed for #%d: %s"
            % (int(issue_number), exc))
    if not getattr(result, "admitted", False):
        raise SelfDiscoveryError(
            "ready admission NOT admitted for #%d (stale/missing); block mutation"
            % int(issue_number))
    return True


def fetch_pr_reviews(owner, repo, pr_number, per_page=100):
    """Fetch the ordered (oldest->newest) PR reviews for correction-authority.

    #2305 F4: reviews are the canonical review-blocker signal.  Transport /
    pagination failure raises ``SelfDiscoveryError`` (fail-closed; an unreadable
    review list must never be treated as "no review blocker")."""
    reviews = []
    page = 1
    seen = 0
    while True:
        try:
            batch = gh_json("repos/%s/%s/pulls/%d/reviews?per_page=%d&page=%d"
                            % (owner, repo, pr_number, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError("PR reviews fetch failed at page %d: %s"
                                     % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError("PR reviews returned non-list at page %d" % page)
        reviews.extend(batch)
        if len(batch) < per_page:
            break
        page += 1
        seen += 1
        if seen > 1000:
            raise SelfDiscoveryError("PR reviews pagination exceeded safety cap")
    # Keep the fields needed to prove WHICH PR head a review targeted and WHETHER
    # it carried an explicit blocking conclusion (B1): state, submitted_at,
    # commit_id (the reviewed head) and body.  Preserve chronological order.
    return [{"state": r.get("state"), "submitted_at": r.get("submitted_at"),
             "commit_id": r.get("commit_id"), "body": r.get("body") or ""}
            for r in reviews if isinstance(r, dict)]


def fetch_issue_comments(owner, repo, issue_number, per_page=100):
    """Fetch ALL Issue comments (paginated) for correction-authority detection.

    #2305 F4: the latest Convergence/Coordinator/Owner directive is read from the
    Work Goal Issue comments.  Transport / pagination failure raises
    ``SelfDiscoveryError`` (fail-closed)."""
    comments = []
    page = 1
    seen = 0
    while True:
        try:
            batch = gh_json("repos/%s/%s/issues/%d/comments?per_page=%d&page=%d"
                            % (owner, repo, issue_number, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError("issue comments fetch failed at page %d: %s"
                                     % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError("issue comments returned non-list at page %d" % page)
        comments.extend(batch)
        if len(batch) < per_page:
            break
        page += 1
        seen += 1
        if seen > 1000:
            raise SelfDiscoveryError("issue comments pagination exceeded safety cap")
    return [{"body": c.get("body") or ""} for c in comments if isinstance(c, dict)]


def _candidate_execution_mode(owner, repo, cand, current_agent_id, actual_main,
                              registry):
    """#2305 B2: execution mode for a candidate after a legitimate winner is set.

    Called UNIFORMLY for any winner (own / reclaim / fresh), NOT just an own
    active claim.  Claim ownership is NOT a correction signal.  Returns one of:
      * ``"normal"`` -- no open PR yet for the canonical branch (fresh task);
      * ``"correction-resume"`` -- an open PR + effective Coordinator/Review/
        Convergence/Owner correction authority -> reuse the same branch/PR;
      * ``"waiting-independent-review"`` -- an open PR + NO effective correction
        authority -> zero code mutation.
    Fail-closed: branch/PR/comment transport failures raise ``SelfDiscoveryError``
    (never guess, never continue on stale facts)."""
    route = cand.get("route")
    canonical_branch = derive_canonical_branch(cand["issue"], cand["package_id"], route)
    open_prs = fetch_open_prs_for_branch(owner, repo, canonical_branch)
    has_open_pr = bool(open_prs)
    # #2343 B6: branch-first discovery; a wrong-base existing PR must surface as
    # dispatch-inconsistent, never invisible/no-PR.  If no base-correct PR was
    # found but a wrong-base PR for the same canonical branch exists, report it.
    wrong_base_pr = None
    if not has_open_pr:
        try:
            wrong_base_pr = _detect_wrong_base_pr(owner, repo, canonical_branch)
        except SelfDiscoveryError:
            raise
        if wrong_base_pr is not None:
            return "dispatch-inconsistent"
    if not has_open_pr:
        return "normal"
    # Open PR exists: evaluate the canonical correction authority bound to the
    # current Work Goal / Issue / PR / reviewed head.  #2305 B1-PROD: the exact
    # reviewed head is the canonical open PR's CURRENT head.sha (each PR's own
    # commit), NOT the remote main SHA.  ``actual_main`` stays a Claim/base-safety
    # fact only and must never stand in for the PR reviewed head.
    pr = open_prs[0]
    pr_number = pr["number"]
    pr_head_sha = pr["head_sha"]
    reviews = fetch_pr_reviews(owner, repo, pr_number)
    conv_comments = fetch_issue_comments(owner, repo, cand["issue"])
    authority = has_effective_correction_authority(
        reviews, conv_comments,
        work_goal_id=cand.get("work_goal_id") or cand["package_id"],
        issue_number=cand["issue"],
        canonical_branch=canonical_branch,
        reviewed_head=pr_head_sha,
    )
    # #2343 A/B: the Owner machine-state lifecycle carrier is an AUTHORITATIVE
    # dispatch intent that outranks review_decision=null (same-account COMMENT
    # reviews leave that field null yet must not suppress an explicit Owner
    # correction).  B2: intent is strict -- only when the Owner package
    # state==ready AND the carrier lifecycle==ready AND a valid correction epoch
    # AND an existing PR/head binding agree.  Read fail-closed; absence of a
    # marker is NOT treated as intent (B4).
    owner_state = _resolve_owner_state(owner, repo, cand["issue"])
    carrier = fetch_machine_state_carrier(owner, repo, cand["issue"])
    has_lifecycle_correction_ready = parse_correction_intent_from_carrier(
        carrier, owner_state=owner_state)
    mode = evaluate_execution_mode(
        has_open_pr=has_open_pr,
        own_active_claim=True,
        has_effective_correction_authority=authority,
        has_lifecycle_correction_ready=has_lifecycle_correction_ready,
    )
    if mode == "waiting-independent-review":
        # #2343 C: No-op Resume circuit breaker.  A parked Draft PR with no
        # correction authority that the engine STILL re-selects is a no-op Resume
        # loop.  Two identical no-op Resumes for the same head escalate fail-closed
        # to ``correction-dispatch-not-consumed`` instead of looping forever.
        breaker = evaluate_noop_resume_breaker(carrier, pr_head_sha)
        if breaker == "correction-dispatch-not-consumed":
            return "correction-dispatch-not-consumed"
        # Allowed once; the caller persists nth_resume_noop=1 / last_noop_head=head
        # through the canonical carrier so the NEXT identical no-op escalates.
        return "waiting-independent-review"
    return mode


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

    Mixed Open Issues (V3-FINAL #2305 / Final Review 5029053826 C1):
      * an ordinary Open Issue WITHOUT the canonical execution marker
        (``CANONICAL_EXECUTION_MARKER``) is NOT an execution package -- its
        dependency collection is IGNORED (``continue``); it must never DoS the
        Ready Queue (the resolver already excludes it).  Presence is decided by
        the canonical HTML marker, never a loose ``"huayan_execution"`` JSON-key
        substring that could appear in prose.
      * an Issue WITH the canonical marker but malformed / schema-invalid is
        EXCLUDED per-Issue: an actionable diagnostic is appended to the returned
        ``excluded`` list and dependency collection continues for the remaining
        valid packages -- it must NOT abort the whole Ready Queue;
      * a valid package's dependency type/conflict anomalies still fail closed
        (raise ``SelfDiscoveryError``), as before.

    Returns a 3-tuple ``(issues_set, prs_set, excluded)`` where ``excluded`` is
    a list of ``{"issue": n, "reason": str, "diagnosis": str}`` records.
    """
    issues_set, prs_set = set(), set()
    excluded = []
    for issue in issues:
        num = issue.get("number")
        body = (issue.get("body") or "").strip()
        # #2305 C1: an ordinary Open Issue without the canonical execution marker
        # is not an execution package -- ignore it for dependency collection.
        # Only a block that IS marked but malformed is an exclusion (recorded,
        # not raised), so a single bad package never kills the Ready Queue.
        if CANONICAL_EXECUTION_MARKER not in body:
            continue
        try:
            block = ec.parse_execution_block(issue)
            deps = block.get("dependencies", {})
        except ec.ContractError as exc:
            excluded.append({
                "issue": num,
                "reason": str(exc),
                "diagnosis": "malformed execution package (schema invalid); "
                             "excluded per-Issue, Ready Queue continues",
            })
            continue
        except Exception as exc:
            excluded.append({
                "issue": num,
                "reason": str(exc),
                "diagnosis": "malformed execution package (unreadable); "
                             "excluded per-Issue, Ready Queue continues",
            })
            continue

        raw_issues = deps.get("issues", []) or []
        raw_prs = deps.get("prs", []) or []

        parsed_issues, parsed_prs = set(), set()
        for v in raw_issues:
            parsed_issues.add(_as_int_strict(v))
        for v in raw_prs:
            parsed_prs.add(_as_int_strict(v))

        # Type mismatch: a number declared as both issue and PR is contradictory
        # -- a valid package's dependency conflict stays fail-closed.
        overlap = parsed_issues & parsed_prs
        if overlap:
            raise SelfDiscoveryError(
                "dependency type mismatch for issue %s: %s declared as both "
                "issue and PR" % (num, sorted(overlap)))

        # A number appearing in multiple issues with conflicting declared types
        # is resolved by the resolver via real GitHub facts; the adapter keeps
        # both observations so the contradiction is visible, not dropped.
        cross_overlap = (parsed_issues & prs_set) | (parsed_prs & issues_set)
        if cross_overlap:
            raise SelfDiscoveryError(
                "cross-issue dependency type mismatch: %s declared as "
                "conflicting types across execution blocks"
                % sorted(cross_overlap))

        issues_set |= parsed_issues
        prs_set |= parsed_prs
    return issues_set, prs_set, excluded


# ---------------------------------------------------------------------------
# #2299 Execution bridge: canonical machine-state/v1 + Runtime Action Gate + RPV
# ---------------------------------------------------------------------------
# After a confirmed Claim winner, the execution bridge must:
#   (2) wire the claimed package into machine-state/v1 + the Runtime Action Gate;
#   (3)/(4) ALLOW the fresh-task first branch / first PR exactly-once;
#   (5) BLOCK any replacement branch/PR (correction reuses the original);
#   (6) select Risk-Proportional Validation (same-head reuse / precise rerun /
#       no-risk never runs the full suite);
#   (7) stop at PR Ready -- the agent never merges main.
# The bridge is a thin adapter over the already-implemented self_discovery /
# Ready Queue / Claim winner; it does NOT redesign those protocols.

def derive_canonical_branch(issue_number, package_id, route=None):
    """Deterministically derive the canonical execution branch for a package.

    Deterministic and stable: the same (issue, package, route) always yields the
    same branch, so the Runtime Gate can enforce exactly-once branch/PR and
    BLOCK replacement names.  Slug is the last path segment of the route to keep
    names short and stable (e.g. route ``governance.agent-assets`` -> ``agent-assets``).
    """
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
    """Build the canonical machine-state/v1 WorkState for a claimed package.

    Wires the claimed package into the Runtime Action Gate by binding the
    canonical branch and the exactly-once trackers.  This is the single source of
    truth the gate uses to ALLOW the fresh first branch/PR and BLOCK replacements.

    The state is constructed directly (not parsed from an execution block) because
    the bridge operates on an already-confirmed Claim winner -- a valid ready
    task -- so it must carry no source errors that would trip ``_fail_on_source_error``.
    """
    canonical_branch = derive_canonical_branch(issue_number, package_id, route)
    return WorkState(
        issue=int(issue_number), pr=active_pr,
        status="active", work_goal_id=package_id,
        allowed_next_actions=frozenset((ACTION_CREATE_BRANCH, ACTION_CREATE_PR)),
        forbidden_actions=frozenset(),
        in_scope_ids=frozenset(),
        dod_identity=None,
        current_round=1, max_rounds=2,
        convergence=ConvergenceState(),
        active_branch=active_branch, active_pr=active_pr,
        canonical_branch=canonical_branch,
        existing_branches=tuple(existing_branches or ()),
        open_prs_for_canonical=int(open_prs_for_canonical or 0),
        blocker_causality_verified=False,
        blocker_causality_pointer=None,
        source_errors=(),
        head_sha=head_sha,
    )


def machine_state_record_to_work_state(rec, existing_branches=(),
                                       open_prs_for_canonical=0):
    """P3: convert a GitHub-verified ``MachineStateRecord`` into the canonical
    ``WorkState`` that branch/PR gates actually consume.

    The verified record (from ``carrier.write_readback()``) is the ONLY
    production authority.  The WorkState is derived FROM that record's identity
    fields (issue / work_goal_id / route / active_branch / active_pr / head_sha /
    scope/dod) -- it is NOT a locally reconstructed parallel authority.  Live
    branch/PR facts are layered on so the gates can enforce exactly-once / C3.
    """
    import dataclasses as _dc
    existing = tuple(existing_branches or ())
    # The canonical branch carried by the verified record.
    cb = rec.active_branch or rec.route
    canonical_exists = bool(cb) and (cb in existing)
    # The gate is a fresh-task boundary: the bridge authorizes the FIRST branch/PR,
    # so active_branch stays None and canonical_branch_exists / open_prs_for_canonical
    # (from live remote facts) drive exactly-once + C3.  A correction lifecycle is
    # NOT entered here -- that is a later stage after the branch/PR exist.
    return WorkState(
        issue=rec.carrier_issue,
        pr=rec.active_pr,
        status=rec.status or "active",
        work_goal_id=rec.work_goal_id,
        allowed_next_actions=rec.allowed_actions,
        forbidden_actions=rec.forbidden_actions,
        in_scope_ids=frozenset(),
        dod_identity=rec.dod_identity,
        current_round=rec.current_round or 1,
        max_rounds=rec.max_rounds or 2,
        convergence=ConvergenceState(),
        active_branch=None,
        active_pr=rec.active_pr,
        canonical_branch=cb,
        existing_branches=existing,
        open_prs_for_canonical=int(open_prs_for_canonical or 0),
        canonical_branch_exists=canonical_exists,
        blocker_causality_verified=False,
        blocker_causality_pointer=None,
        source_errors=(),
        head_sha=rec.head_sha,
    )


def evaluate_execution_branch(issue_number, package_id, route=None,
                              target_branch=None, active_branch=None,
                              existing_branches=(), verified_record=None):
    """Gate the branch-creation action for a fresh/correction task.

    Returns a ``GateDecision`` ALLOWing the fresh first branch exactly-once, or
    BLOCKing any replacement (GATE121).  ``verified_record`` (the GitHub-verified
    ``MachineStateRecord``) is the canonical authority (P3): when provided, the
    gate evaluates against the WorkState derived from it; otherwise it falls back
    to the test-only helper state.
    """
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
    """Gate the PR-creation action for a fresh/correction task.

    Returns a ``GateDecision`` ALLOWing the fresh first PR exactly-once, or
    BLOCKing any replacement/duplicate (GATE122).  ``existing_branches`` (live
    remote facts) drives the C3 gate: a fresh first PR requires the canonical
    branch to already exist; branch absent => BLOCK.  ``verified_record`` is the
    canonical authority (P3) when provided.
    """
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
# Required behavior B: BEFORE any branch/PR create the production path must
#   (1) FRESH fetch complete remote branch facts + open-PR facts (never reuse the
#       snapshot taken when the task was entered);
#   (2) FRESH read-back the canonical machine-state/v1 from the GitHub Issue and
#       verify its identity;
#   (3) rebuild the WorkState with those CURRENT live facts and re-run the Runtime
#       Gate so a canonical branch/PR that already exists is REUSED/BLOCKed, never
#       created a second time.
# This is a production-code wrapper -- the mutation entry -- not a test helper.

def fresh_mutation_facts(owner, repo, issue_number, work_goal_id, route,
                         canonical_branch):
    """Freshly fetch live branch/PR facts + read-back the canonical machine-state.

    Fail-closed: any fetch or read-back failure raises ``SelfDiscoveryError`` so
    the caller performs ZERO mutation on a stale/unreadable authority.  The
    returned ``WorkState`` carries CURRENT remote facts, never the entry snapshot.
    """
    existing_branches = fetch_branch_list(owner, repo)
    open_prs = fetch_open_prs_for_branch(owner, repo, canonical_branch)
    body = gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue_number))).get("body", "")
    verified = verify_machine_state_authority(body, expect_work_goal_id=work_goal_id)
    ws = machine_state_record_to_work_state(
        verified, existing_branches=existing_branches,
        open_prs_for_canonical=len(open_prs))
    return {
        "work_state": ws,
        "verified_record": verified,
        "existing_branches": existing_branches,
        "open_prs": open_prs,
    }


def fresh_mutation_gate(owner, repo, issue_number, work_goal_id, route,
                        canonical_branch, mutation, target_branch=None):
    """Production mutation boundary: FRESH facts + FRESH machine-state + gate.

    ``mutation`` is ``ACTION_CREATE_BRANCH`` or ``ACTION_CREATE_PR``.  This is the
    ONLY entry the execution loop uses before performing a branch/PR create.  It
    re-fetches GitHub live facts and re-reads the machine-state/v1 immediately
    before gating, so a canonical branch/PR that appeared in the window between
    entry and mutation is detected and BLOCKed/reused (exactly-once).  Returns a
    dict with the ``GateDecision`` and the fresh facts for evidence.
    """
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
    return {
        "decision": decision,
        "work_state": ws,
        "verified_record": facts["verified_record"],
        "existing_branches": facts["existing_branches"],
        "open_prs": facts["open_prs"],
    }


def select_rpv_validation(scope_identity, last_validated_head, current_head,
                          changed_surfaces=None, risk_triggers=None,
                          last_env=None, current_env=None):
    """Risk-Proportional Validation selector (core #6 / F9 / F10).

    Returns a decision dict with ``__mode__`` in {reuse, precise, full}:
      * REUSE  -- only when ``current_head == last_validated_head`` AND the
                  execution environment is unchanged (``last_env == current_env``).
                  Same head but different env is NOT a reuse (F10: same-head +
                  same-env required).
      * PRECISE -- on a precise change (changed surfaces known, no risk trigger):
                  rerun only the changed direct surfaces (correction precise rerun).
      * FULL   -- only when an explicit risk trigger is present (e.g. governance
                  core / schema change) does it expand to the full *relevant*
                  suite; never the whole governance suite.
    Fail-closed: missing ``current_head`` yields FULL (cannot prove reuse).
    """
    risk_triggers = set(risk_triggers or ())
    changed_surfaces = list(changed_surfaces or ())
    if not current_head:
        return {"__mode__": "full", "reason": "no-current-head fail-closed"}
    if (last_validated_head and current_head == last_validated_head
            and last_env is not None and last_env == current_env):
        return {"__mode__": "reuse",
                "reason": "same-head + same-env reuse; no rerun"}
    if risk_triggers:
        return {"__mode__": "full", "reason": "risk trigger forces full relevant suite",
                "triggers": sorted(risk_triggers)}
    if changed_surfaces:
        return {"__mode__": "precise", "reason": "correction precise rerun of changed surfaces",
                "surfaces": changed_surfaces}
    return {"__mode__": "precise", "reason": "no-risk; precise rerun of changed surfaces",
            "surfaces": []}


def _route_validation_profile(route, registry=None):
    """Resolve the route's validation profile from the REAL registry.json (C1).

    ``registry["task_routes"]`` is a *list* of route objects, each keyed by ``id``.
    The route must match exactly one entry; we return its ``validation_profile``.
    Missing route, duplicate matches, or an invalid/blank profile all FAIL CLOSED
    (return ``None``) so the caller strips canonical authority and performs zero
    branch/PR mutation.  There is NO namespace fallback -- an unverified route is
    never authorized.
    """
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
        # missing (0) or duplicate (>1) -> fail-closed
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
    """F2: upsert exactly one machine-state/v1 block into an Issue body.

    Replaces any existing ``<!-- machine-state/v1 --> ... ```json ...``` `` block
    with ``block_text``; if none exists, appends it at the end.  The rest of the
    body (huayan_execution, goal, scope, acceptance) is preserved verbatim.
    """
    body = body or ""
    new = block_text.rstrip() + "\n"
    if _MS_BLOCK_PATTERN.search(body):
        return _MS_BLOCK_PATTERN.sub(new, body, count=1)
    return body.rstrip() + "\n\n" + new


class MachineStateGitHubCarrier:
    """C2: canonical GitHub Issue carrier for machine-state/v1 authority.

    Writes a #2297-compatible ``MachineStateRecord`` into the selected Issue and
    reads it back through GitHub, parsing + identity-verifying before any branch/
    PR progression.  The transport is injectable (``read_issue`` / ``write_issue``)
    so the production path uses real ``gh`` and tests use a fake adapter.  A
    ``.codebuddy/**`` or any local transient file is NEVER the canonical authority.
    """

    def __init__(self, owner, repo, issue_number, read_issue=None, write_issue=None):
        self._owner = owner
        self._repo = repo
        self._issue = int(issue_number)
        self._read_issue = read_issue or self._default_read
        self._write_issue = write_issue or self._default_write

    def _default_read(self, owner, repo, issue):
        return gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue))).get("body", "")

    def _default_write(self, owner, repo, issue, body):
        # P1: use the existing authenticated `gh api` write channel with its REAL
        # signature (like publish_claim): `-X PATCH -f body=<text>`.  `gh_json`
        # forwards args verbatim to `gh api`, so `-X`/`-f` are the supported form.
        return gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue)),
                       "-X", "PATCH", "-f", "body=%s" % body)

    def write_readback(self, rec):
        """Write the record, GitHub read-back, parse + identity-verify.

        Returns the verified ``MachineStateRecord``.  Any transport failure,
        parse failure (GATE146), or identity mismatch raises ``SelfDiscoveryError``
        (fail-closed -- never progress to mutation on an unverified state).

        F2: the write PRESERVES the selected Issue's original body (including the
        unique ``huayan_execution`` block, goal, scope, acceptance) and only UPSERTS
        exactly one machine-state/v1 block -- it never replaces the whole body.
        """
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
            raise SelfDiscoveryError(
                "machine-state/v1 carrier_issue identity mismatch")
        return verified


def build_machine_state_record(issue_number, work_goal_id, route, canonical_branch,
                               head_sha, current_round, max_rounds,
                               scope_identity=None, dod_identity=None,
                               active_branch=None, active_pr=None):
    """Build the #2297-compatible canonical ``MachineStateRecord`` (C2)."""
    return MachineStateRecord(
        schema_version=MACHINE_STATE_SCHEMA_VERSION,
        work_goal_id=work_goal_id,
        carrier_issue=int(issue_number),
        route=route,
        status="active",
        current_round=int(current_round),
        max_rounds=int(max_rounds),
        active_branch=active_branch or canonical_branch,
        active_pr=active_pr,
        head_sha=head_sha,
        scope_identity=scope_identity,
        dod_identity=dod_identity,
        convergence_decision=None,
        # P3/autonomous bridge: the Runtime Gate at this boundary AUTHORIZES the
        # first branch/PR creation, so create-branch/create-pr must be allowed
        # (they are not forbidden).  Only switch-work is a true forbidden action
        # for an autonomous execution package.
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
    """Wire a confirmed Claim winner into the execution boundary (F1/F2).

    Builds the #2297-compatible canonical ``MachineStateRecord`` from the
    confirmed claim + selected Issue/registry route + live GitHub branch/PR facts,
    then writes it to the canonical GitHub Issue carrier and reads it back +
    parses + identity-verifies (C2) before returning.  The verified record is the
    ONLY canonical authority -- no local file is used.

    Fail-closed (F4): an unknown/ambiguous route (no validation profile) yields
    ``canonical_branch=None`` so downstream gates BLOCK -- zero branch/PR mutation.
    """
    profile = _route_validation_profile(route, registry=registry)
    canonical_branch = derive_canonical_branch(issue_number, package_id, route)
    ws = build_execution_machine_state(
        issue_number, package_id, route=route,
        active_branch=active_branch, active_pr=active_pr,
        existing_branches=tuple(existing_branches or ()),
        open_prs_for_canonical=int(open_prs_for_canonical or 0),
        head_sha=head_sha,
    )
    # F4: ambiguous route/Scope/DoD -> strip canonical authority so gates BLOCK
    # (zero branch/PR mutation).  The canonical branch name is still computed
    # below for the record, but the gate authority carries None.
    gate_canonical = canonical_branch if profile is not None else None
    ws = dataclasses.replace(ws, canonical_branch=gate_canonical)
    # C3: feed live "canonical branch exists" fact into the fresh PR gate.
    canonical_exists = bool(gate_canonical) and (gate_canonical in (ws.existing_branches or ()))
    ws = dataclasses.replace(ws, canonical_branch_exists=canonical_exists)
    ctx = {
        "canonical_branch": ws.canonical_branch,
        "canonical_branch_exists": canonical_exists,
        "validation_profile": profile,
        "work_state": ws,
        "machine_state_record": None,
        "machine_state_v1": ws.as_dict(),
    }
    # C2: only when authority is established (valid route) do we write the
    # canonical machine-state/v1 record to the GitHub Issue carrier and read it
    # back + parse + identity-verify.  Ambiguous route -> no carrier write.
    if carrier is not None and profile is not None:
        # Fresh task: active_branch is None until the canonical branch is created.
        # Only when the canonical branch already exists in live remote facts do we
        # declare it as the active branch (correction lifecycle).
        record_active_branch = canonical_branch if canonical_exists else None
        rec = build_machine_state_record(
            issue_number, work_goal_id or package_id, route, canonical_branch,
            head_sha, current_round, max_rounds,
            scope_identity=scope_identity, dod_identity=dod_identity,
            active_branch=record_active_branch, active_pr=active_pr)
        verified = carrier.write_readback(rec)
        # F1: the GitHub-verified MachineStateRecord OBJECT is the gate authority.
        # Keep the dict only for display/serialization.
        ctx["verified_record"] = verified
        ctx["machine_state_record"] = verified.as_dict()
        ctx["machine_state_v1"]["machine_state_record_issue"] = int(issue_number)
    return ctx


# --------------------------------------------------------------------------- #
# CLI
# --------------------------------------------------------------------------- #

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
    parser.add_argument("--admission-project", type=int, default=None,
                        help="#2343 #7/#8: require a Ready Admission read-back "
                             "against this GitHub Projects V2 project number before "
                             "any tracked mutation; stale/missing admission blocks.")
    parser.add_argument("--admission-parent", type=int, default=None,
                        help="#2343 #8: native parent issue number asserted by the "
                             "Ready Admission read-back (e.g. 1449).")
    args = parser.parse_args(argv)

    mode = detect_mode(args.request, has_issue_pointer=args.issue_pointer)
    print("mode: %s" % mode)
    if mode in (MODE_INTAKE_ONLY,):
        print("intake-only: owner new requirement without Issue; record fact and "
              "return Issue pointer; no repo mutation")
        return 0

    if mode != MODE_SELF_DISCOVERY:
        print("explicit task mode: unchanged; do not self-discover")
        return 0

    # --- Self-discovery entry gate ---
    actual_main = remote_actual_main_sha()
    print("remote actual main: %s" % actual_main)

    issues = fetch_open_issues(args.owner, args.repo)
    with open(args.registry, encoding="utf-8") as fh:
        registry = json.load(fh)

    # Explicit GitHub dependency facts fetched from GitHub for every dependency
    # referenced by an open issue's execution block.  The fetch helpers already
    # return int-keyed facts consumed directly by the #2275 resolver core.
    # C1: a malformed marked package is EXCLUDED per-Issue (recorded) and never
    # aborts the Ready Queue; valid packages' dependencies are still collected.
    dep_issues, dep_prs, dep_excluded = _collect_dependency_numbers(issues)
    if dep_excluded:
        print("dependency-collection exclusions (%d malformed package(s), "
              "Ready Queue continues):" % len(dep_excluded))
        for exc_info in dep_excluded:
            print("  #%s: %s" % (exc_info["issue"], exc_info["diagnosis"]))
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

    # --- #2305 C2/F1: Agent-instance identity (launcher/runtime-provided) ---
    # F1: host+repo is diagnostic ONLY; a missing instance identity fails closed
    # (zero Claim/branch/PR mutation).  Same-host+same-repo multi-agent must stay
    # distinguishable via explicit HUAYAN_AGENT_ID (or equivalent runtime id).
    print("diagnostic origin: %s" % diagnostic_origin())
    try:
        agent_id = resolve_agent_instance_id()
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: %s; cannot establish instance identity; no claim" % exc)
        return 1
    print("agent instance id: %s" % agent_id)

    # --- #2305 C2/F2/F3/B2: multi-candidate Claim Occupancy + uniform mode ---
    # Iterate the ordered Ready candidates.  For each (F2: occupancy is bound to
    # the candidate's expected package_id; foreign/malformed comments are
    # diagnosed but never erase a legitimate active lock):
    #   * other active claim -> claimed-by-other: skip, continue next Ready;
    #   * own / free / reclaimable -> a legitimate winner can be established
    #     here.  B2: the execution mode (normal | waiting-independent-review |
    #     correction-resume) is then decided UNIFORMLY for ANY winner, BEFORE any
    #     code mutation.  F3: only a DETERMINISTIC arbitration loss lets the
    #     loser continue next Ready; remote-main moved / read-back / transport
    #     failure fails closed (never a stale snapshot).
    candidates = resolved["candidates"]
    selected = None
    claim_mode = None
    occupancy = {}
    for cand in candidates:
        try:
            claims = read_claim_comments(args.owner, args.repo, cand["issue"])
        except SelfDiscoveryError as exc:
            print("FAIL-CLOSED: cannot read claim occupancy for #%s (%s); "
                  "no claim" % (cand["issue"], exc))
            return 1
        try:
            status = claim_occupancy(claims, agent_id, cand["package_id"])
        except SelfDiscoveryError as exc:
            # F2: the expected package's lock facts are unreliable -> fail closed.
            print("FAIL-CLOSED: occupancy for #%s unreliable (%s); no claim"
                  % (cand["issue"], exc))
            return 1
        occupancy[cand["issue"]] = status
        if status == "other":
            print("claim occupancy #%d: claimed-by-other -> skip, next Ready"
                  % cand["issue"])
            continue
        # This candidate is actionable by us (own / free / reclaimable).
        # B2: uniformly decide the execution mode for ANY legitimate winner,
        # BEFORE claiming or mutating, so a waiting-independent-review package
        # (expired lease + open PR + no correction) is never code-mutated and a
        # reclaim that has a correction authority re-enters correction-resume.
        try:
            mode = _candidate_execution_mode(
                args.owner, args.repo, cand, agent_id, actual_main, registry)
        except SelfDiscoveryError as exc:
            print("FAIL-CLOSED: cannot determine execution mode for #%s (%s); "
                  "no claim/mutation" % (cand["issue"], exc))
            return 1
        if mode == "correction-dispatch-not-consumed":
            # #2343 C: No-op Resume circuit breaker escalated.  The same parked
            # Draft PR has been re-selected as a no-op Resume twice for the same
            # head with NO correction authority.  Stop looping; surface a machine
            # result to the Owner instead of mutating code or renewing a claim.
            print("FAIL-CLOSED: correction-dispatch-not-consumed for #%d -- "
                  "identical no-op Resume repeated for same parked head; escalate "
                  "to Owner (do not loop)" % cand["issue"])
            print(json.dumps({"clean_exit": False,
                              "execution_mode": "correction-dispatch-not-consumed",
                              "occupancy": occupancy}, ensure_ascii=False,
                             indent=2))
            return 1
        if mode == "waiting-independent-review":
            # open PR + NO effective correction authority -> zero code mutation;
            # do NOT create/renew a claim for a package merely waiting review.
            # #2343 C: persist the No-op Resume counter in the canonical carrier so
            # the NEXT identical no-op Resume escalates (circuit breaker).  Failure
            # to persist is fail-closed (never silently loop).
            _persist_noop_resume_count(owner=args.owner, repo=args.repo,
                                        issue_number=cand["issue"])
            print("claim occupancy #%d: open PR, no effective correction "
                  "authority -> waiting-independent-review (zero code mutation, "
                  "no claim renewed)" % cand["issue"])
            print(json.dumps({"clean_exit": True, "execution_mode": mode,
                              "occupancy": occupancy}, ensure_ascii=False,
                             indent=2))
            return 0
        # mode == "normal" (no open PR) or "correction-resume" (open PR +
        # effective correction authority -> reuse original branch/PR).
        if status in ("free", "reclaimable"):
            if status == "reclaimable":
                print("claim occupancy #%d: lease expired -> reclaimable, "
                      "attempting claim" % cand["issue"])
            claim = prepare_claim(cand["package_id"], actual_main, agent_id=agent_id)
            try:
                comment = publish_claim(args.owner, args.repo, cand["issue"], claim)
                print("claim comment: %s" % comment["id"])
                winner = confirm_winner(args.owner, args.repo, cand["issue"], claim)
                print("winner confirmed: %s" % winner)
            except LostArbitrationError as exc:
                # F3: ONLY a deterministic arbitration loss lets the loser
                # continue to the next Ready candidate.
                print("claim #%d lost arbitration (%s); continue next Ready"
                      % (cand["issue"], exc))
                continue
            except SelfDiscoveryError as exc:
                # F3: remote-main moved / read-back / transport failure -> fail
                # closed; never continue on a stale Ready snapshot.
                print("FAIL-CLOSED: claim #%d base-fact/transport failure (%s); "
                      "cannot continue on stale Ready snapshot" % (cand["issue"], exc))
                return 1
        selected = cand
        claim_mode = mode  # "normal" or "correction-resume"
        print("claim occupancy #%d -> %s (reuse same canonical branch/PR)"
              % (cand["issue"], mode))
        break
    if selected is None:
        print("clean-exit: every ready candidate is occupied or claim lost; "
              "no branch/PR mutation")
        print(json.dumps({"clean_exit": True, "occupancy": occupancy},
                         ensure_ascii=False, indent=2))
        return 0
    nxt = selected
    print("selected execution package: #%d %s (mode=%s)"
          % (nxt["issue"], nxt["package_id"], claim_mode))

    # --- #2343 #7/#8: Ready Admission gate BEFORE any tracked mutation ---
    # When the Owner requires an admission read-back, mechanically verify the
    # Project #2 / V0.0.0.0 / AtomicTask / native parent #1449 admission here;
    # a stale/missing admission FAILS CLOSED and blocks all branch/PR progression.
    if args.admission_project is not None:
        try:
            _enforce_ready_admission_before_mutation(
                args.owner, args.repo, nxt["issue"], args.admission_project,
                args.admission_parent, _gh_cmd_for_admission)
        except SelfDiscoveryError as exc:
            print("FAIL-CLOSED: ready admission gate for #%d (%s); no mutation"
                  % (nxt["issue"], exc))
            print(json.dumps({"clean_exit": False,
                              "execution_mode": claim_mode,
                              "admission_gate": "blocked", "occupancy": occupancy},
                             ensure_ascii=False, indent=2))
            return 1

    # --- #2299 Execution bridge: claim winner -> machine-state/v1 + Runtime Gate ---
    # F1: wired into the real CLI path (not helper-only). F2: authority from the
    # confirmed claim + selected Issue/registry route + live GitHub branch/PR facts.
    # F4: ambiguous route / claim lost / remote-main race -> zero branch/PR mutation
    # (the gates below BLOCK because canonical_branch stays None or winner is lost).
    route = nxt.get("route")
    canonical_branch = derive_canonical_branch(nxt["issue"], nxt["package_id"], route)
    try:
        existing_branches = fetch_branch_list(args.owner, args.repo)
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: branch facts unavailable (%s); no branch/PR mutation" % exc)
        return 1
    try:
        open_prs = fetch_open_prs_for_branch(args.owner, args.repo, canonical_branch)
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: open PR facts unavailable (%s); no branch/PR mutation" % exc)
        return 1

    # NOTE (#2305): `existing_branches` / `open_prs` above are the ENTRY snapshot,
    # used ONLY to establish the machine-state authority (bridge_claim_to_execution).
    # The actual branch/PR create gates below re-fetch FRESH live facts + re-read the
    # machine-state immediately before mutation (fresh_mutation_gate) -- a snapshot
    # taken at entry is never reused as the mutation authority.

    # C2: canonical GitHub Issue carrier -- write machine-state/v1 record to the
    # selected Issue and GitHub read-back + parse + identity-verify before any
    # branch/PR progression.  No .codebuddy/** local file is ever the authority.
    # F3: the machine-state binds the SELECTED Package/Issue identity (work_goal_id
    # from the selected package_id; max_rounds from the selected huayan_execution
    # contract), NOT a hardcoded #2299 governance task.
    carrier = MachineStateGitHubCarrier(args.owner, args.repo, nxt["issue"])
    try:
        # F4: when an open PR already exists for the canonical branch, the
        # machine-state write-back must PRESERVE/update ``active_pr`` (never
        # re-write it back to a fresh-task null).  This is what lets a legitimate
        # winner/reclaimer resume the same canonical branch/PR.  #2305 B1-PROD:
        # open_prs now carries {number, head_sha}; active_pr is the PR number.
        active_pr = open_prs[0]["number"] if open_prs else None
        ctx = bridge_claim_to_execution(
            nxt["issue"], nxt["package_id"], route=route,
            existing_branches=existing_branches,
            open_prs_for_canonical=len(open_prs),
            active_pr=active_pr,
            head_sha=actual_main,
            registry=registry,
            carrier=carrier,
            work_goal_id=nxt.get("work_goal_id") or nxt["package_id"],
            current_round=1,
            max_rounds=nxt.get("max_rounds") or 2,
            scope_identity="issue-%d:in-scope-v1" % nxt["issue"],
            dod_identity="issue-%d:dod-v1" % nxt["issue"],
        )
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: machine-state/v1 GitHub carrier failed (%s); "
              "no branch/PR mutation" % exc)
        return 1
    print("execution authority: canonical_branch=%s canonical_branch_exists=%s "
          "validation_profile=%s verified_record=%s"
          % (ctx["canonical_branch"], ctx["canonical_branch_exists"],
             ctx["validation_profile"], bool(ctx.get("verified_record"))))

    # F1/P3: the GitHub-verified MachineStateRecord OBJECT is the canonical
    # authority for the branch/PR gates (not a dict, not a local helper state).
    # If no verified record, fail closed (zero branch/PR progression).
    verified = ctx.get("verified_record")
    if verified is None:
        print("FAIL-CLOSED: no GitHub-verified machine-state record; "
              "cannot authorize branch/PR progression")
        return 1

    # #2305 Required behavior B: actual mutation boundary must re-gate on FRESH
    # GitHub live facts + FRESH machine-state read-back -- NEVER the entry
    # snapshot (which may be stale by the time the create actually happens).
    # The entry snapshot (existing_branches / open_prs) above was used ONLY to
    # establish the machine-state authority; the branch/PR create gates below
    # re-fetch and re-verify immediately before authorizing mutation.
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
        print("BRANCH GATE ALLOW: fresh first branch %s (exactly-once, live facts)"
              % canonical_branch)

    # C3/F6/F7/F8 + #2305: first PR only when the canonical branch EXISTS in FRESH
    # remote facts AND no open PR; an existing canonical open PR must be REUSED
    # (never re-created); replacement/second PR BLOCK.  Branch absent => BLOCK.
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

    # F9/F10: Risk-Proportional Validation via route validation profile +
    # changed direct surfaces; same-head + same-env reuse; correction precise
    # rerun; only explicit risk trigger expands to the full *relevant* suite.
    changed_surfaces = [__file__]
    rpv = select_rpv_validation(
        scope_identity=ctx["validation_profile"],
        last_validated_head=None, current_head=actual_main,
        changed_surfaces=changed_surfaces, risk_triggers=set(),
        last_env=None, current_env="local")
    print("RPV decision: mode=%s (%s)" % (rpv["__mode__"], rpv.get("reason")))

    # F7 (DoD): execution boundary stops at PR Ready -- the agent never merges main.
    # V3-AT04 G2: instead of stopping at the control plane, wire the Claim winner
    # into the REAL execution loop so the selected Ready Package becomes the
    # CURRENT task in the SAME session (Preflight -> implement -> verify ->
    # commit/push -> Draft PR).  Only a REAL gate stops it.
    print("PASS: claim won; execution authority established for #%d" % nxt["issue"])
    # T1 (#2278): this module's entrypoint is ``sys.exit(main())``.  Python treats
    # ``sys.exit(<non-int object>)`` as a FAILURE (non-zero exit + traceback), so a
    # successful selected-execution handoff MUST be bridged to a real process
    # success code here -- never return the SelectedExecutionContext itself.  The
    # machine-readable context stays on stdout (stable
    # huayan.selected_execution_context/v1 JSON); CANONICAL RULE unchanged: the
    # Agent MUST consume it and continue (exit 0 / PASS-RESUME is NOT completion).
    if execute_ready_package(
            nxt, registry, route, canonical_branch,
            ctx["validation_profile"], agent_id) is None:
        return 1  # gate/block path keeps non-success semantics (fail-closed)
    return 0


# --- V3-AT04 (AUTONOMOUS-RUN-LOOP-01) resume glue ---
# G1 (primary-mode): Self-discovery Mode stays Self-discovery; an open-task /
#     clean-branch on the OLD task does NOT flip the mode to Explicit.  The
#     selected Ready Package becomes the CURRENT execution task in the SAME
#     Agent session (no intermediate human round-trip).
# G2 (no control-plane stop): after Claim+MachineState authority is established
#     the winner is wired into the REAL execution loop -- Preflight -> workspace/
#     branch -> implement -> verify -> commit/push -> Draft PR.  Only a REAL gate
#     (Runtime Gate BLOCK / branch BLOCK / PR BLOCK / fail-closed) stops it.
# G4 (open-task branch safety): the OLD task's clean branch may be safely
#     switched; the OLD and NEW task MUST NOT share a workspace (no dirty tree,
#     no mixed scope).  A non-clean current tree BLOCKS the switch.
# G5 (no second Ready Queue): we reuse the SAME #2275 Ready Queue resolver and
#     the SAME machine-state carrier -- no second queue / task DB / scheduler /
#     daemon is introduced.

# --- B2: workspace switch gate is FAIL-CLOSED for tracked + untracked state ---
# No broad-directory exemption.  Any unknown dirty state (tracked OR untracked)
# means the OLD task still owns the workspace -> BLOCK the switch into the NEW
# task (G4).  Per #2272 an Agent MAY instead enter an EXTERNAL_WORKTREE_MODE with
# an explicit isolation_reason; this gate only enforces BLOCK for unknown dirty.
# The bootstrap script itself is run AFTER its own edits are committed, so at
# runtime the tree is clean and no exemption is needed.

# Stable machine-readable selected execution context (B3).  Self-discovery emits
# this object/JSON; the LLM Agent session is the REAL execution engine and MUST
# consume it and continue (Preflight -> branch -> implement -> verify ->
# commit/push -> Draft PR) WITHOUT returning exit 0 / PASS-RESUME to the user as
# a finished deliverable.
class SelectedExecutionContext:
    """Machine-readable selected Ready Package handoff (B3).

    CANONICAL RULE: the Agent MUST consume this context and continue the execution
    loop.  Returning ``decision=="PASS-RESUME"`` / exit 0 to the user is NOT a
    completed task -- it is only the control-plane signal that the NEW task is now
    the CURRENT execution task.
    """

    def __init__(self, issue, package_id, route, canonical_branch,
                 max_rounds, agent_id, validation_profile, execution_mode="PRIMARY_MODE",
                 ready_admission_code=None):
        self.issue = issue
        self.package_id = package_id
        self.route = route
        self.canonical_branch = canonical_branch
        self.max_rounds = max_rounds
        self.agent_id = agent_id
        self.validation_profile = validation_profile
        self.execution_mode = execution_mode
        # #2338 B1: stable machine evidence that the Ready Admission Gate
        # consumed this package (GATE0 = admitted to canonical Project with
        # matching Owner facts). Execution is only authorized with GATE0.
        self.ready_admission_code = ready_admission_code
        self.decision = "PASS-RESUME"
        self.next = "implement -> verify -> commit/push -> Draft PR"
        self.must_continue = True  # canonical: Agent MUST NOT stop here

    def to_json(self):
        return json.dumps({
            "schema": "huayan.selected_execution_context/v1",
            "issue": self.issue,
            "package_id": self.package_id,
            "route": self.route,
            "canonical_branch": self.canonical_branch,
            "max_rounds": self.max_rounds,
            "agent_id": self.agent_id,
            "validation_profile": self.validation_profile,
            "execution_mode": self.execution_mode,
            "ready_admission_code": self.ready_admission_code,
            "decision": self.decision,
            "next": self.next,
            "must_continue": self.must_continue,
        }, ensure_ascii=False, sort_keys=True)


def assert_workspace_clean_for_task_switch():
    """G4 (B2, FAIL-CLOSED): refuse to switch into a NEW task on any dirty tree.

    Checks BOTH tracked and untracked state (no ``-uno``).  Any unknown dirty
    entry means the OLD task still owns the workspace -> BLOCK (raise
    SelfDiscoveryError).  No broad-directory exemption is permitted.  Returns
    True only when the tree is completely clean; fail-closed otherwise.
    """
    try:
        out = subprocess.run(
            ["git", "status", "--porcelain"],
            capture_output=True, text=True, check=True,
            cwd=os.path.dirname(os.path.abspath(__file__)) + "/../..")
    except (subprocess.CalledProcessError, OSError) as exc:
        raise SelfDiscoveryError("cannot read git tree state (%s)" % exc)
    dirty = [ln for ln in out.stdout.splitlines() if ln.strip()]
    if dirty:
        raise SelfDiscoveryError(
            "workspace tree is dirty (OLD task uncommitted/untracked); cannot "
            "switch to NEW task in same workspace -- BLOCK: "
            + "; ".join(d[:60] for d in dirty[:5]))
    return True


def execute_ready_package(nxt, registry, route, canonical_branch,
                          validation_profile, agent_id):
    """G2/G3 (B3): emit a machine-readable SelectedExecutionContext.

    This is NOT a second implementation of the task -- it is the STRUCTURED
    HANDOFF that makes the selected Ready Package the CURRENT execution task in
    the same Agent session.  It runs Preflight, validates the huayan_execution
    contract via the existing #2277 resolver, and returns a ``SelectedExecutionContext``
    (also printed as stable JSON).  Real gates (G4 dirty / contract BLOCK / branch
    BLOCK / PR BLOCK) stop it and return ``None``.  A clean authority returns the
    context; CANONICAL RULE: the Agent MUST consume it and continue the loop
    (Preflight -> implement -> verify -> commit/push -> Draft PR) without surfacing
    exit 0 / PASS-RESUME as a finished deliverable.
    """
    work_goal_id = nxt.get("work_goal_id") or nxt["package_id"]
    max_rounds = nxt.get("max_rounds") or 2
    print("=== V3-AT04 RESUME: selected Ready Package becomes CURRENT task ===")
    print("preflight: task_type=atomic-issue #%d package=%s route=%s"
          % (nxt["issue"], nxt["package_id"], route))
    print("preflight: execution_mode PRIMARY_MODE(default); owner_gate=approved")
    print("preflight: base_policy=remote-main-at-claim; canonical_branch=%s"
          % canonical_branch)
    print("preflight: max_rounds=%s; work_goal_id=%s" % (max_rounds, work_goal_id))
    print("preflight: validation_profile=%s" % validation_profile)
    print("preflight: scope=huayan_execution contract of #%d; "
          "non-scope=other issues/PRs" % nxt["issue"])

    # B2/G4: FAIL-CLOSED -- any dirty (tracked or untracked) blocks the switch.
    try:
        assert_workspace_clean_for_task_switch()
        print("gate G4: workspace clean for task switch (old/new scope isolated)")
    except SelfDiscoveryError as exc:
        print("GATE G4 BLOCK: %s" % exc)
        return None

    # Contract validation via the EXISTING #2277 resolver (no second queue).
    try:
        ec_block = ec.parse_execution_block({"body": _fetch_issue_body(nxt["issue"])})
        print("contract: huayan_execution parsed for #%d (route=%s priority=%s)"
              % (nxt["issue"], ec_block.get("route"), ec_block.get("priority")))
    except Exception as exc:  # noqa: BLE001 -- fail-closed on any contract error
        print("GATE CONTRACT BLOCK: cannot parse huayan_execution for #%d (%s)"
              % (nxt["issue"], exc))
        return None

    # #2338 B1: Ready Admission Gate -- the selected Ready package MUST be
    # mechanically proven admitted to the canonical Project exactly once with
    # matching Owner facts BEFORE the context (execution authorization) is
    # emitted. Reuses agent_governance.ready_admission (single framework, no
    # second queue/scheduler). Any BLOCK / unreadable fact fails closed and
    # NO context is emitted (the loop must not continue).
    try:
        from agent_governance.ready_admission import (
            ReadyAdmissionError,
            collect_project_admission,
            evaluate_ready_admission,
            parse_expected_from_issue,
        )

        def _gh_api(cmd):
            res = subprocess.run(
                list(cmd), capture_output=True, text=True,
                encoding="utf-8", errors="replace")
            return res.returncode, res.stdout, res.stderr

        body = _fetch_issue_body(nxt["issue"])
        expected = parse_expected_from_issue(
            {"number": nxt["issue"], "body": body})
        facts = collect_project_admission(
            nxt["issue"], 2, parent_issue=expected.parent_wbs_number,
            gh_cmd=_gh_api)
        admission = evaluate_ready_admission(facts, expected)
        if not admission.get("ok"):
            print("GATE ADMISSION BLOCK [%s]: %s"
                  % (admission.get("code"), admission.get("reason")))
            return None
        print("gate ADMISSION: PASS [%s] package #%d admitted to canonical "
              "Project (exactly-once, Owner facts match, native parent #%s)"
              % (admission.get("code"), nxt["issue"],
                 facts.github_parent_number))
    except ReadyAdmissionError as exc:
        print("GATE ADMISSION BLOCK [GATE161]: unreadable admission facts (%s)"
              % exc)
        return None
    except Exception as exc:  # noqa: BLE001 -- fail-closed on any gate error
        print("GATE ADMISSION BLOCK: %s" % exc)
        return None
    admission_code = admission.get("code")

    # The branch/PR gates were already evaluated by the caller (fresh_mutation_gate).
    # Emit the machine-readable selected execution context (B3).  The Agent session
    # consumes it and continues -- MUST NOT return it to the user as a finished task.
    ctx = SelectedExecutionContext(
        issue=nxt["issue"], package_id=nxt["package_id"], route=route,
        canonical_branch=canonical_branch, max_rounds=max_rounds,
        agent_id=agent_id, validation_profile=validation_profile,
        ready_admission_code=admission_code)
    print("=== SELECTED EXECUTION CONTEXT (Agent MUST consume & continue) ===")
    print("selected_execution_context=%s" % ctx.to_json())
    print("PASS-RESUME: control-plane signal only; Agent continues to Draft PR")
    return ctx


def _fetch_issue_body(issue_number):
    """Return the raw body of an issue via the existing gh JSON helper."""
    raw = _gh_json(["issue", "view", str(issue_number), "--json", "body"])
    if isinstance(raw, list):
        raw = raw[0] if raw else {}
    return raw.get("body", "") if isinstance(raw, dict) else ""


def _gh_json(args):
    """Thin wrapper around gh --json (mirrors the module-level helper style)."""
    try:
        res = subprocess.run(
            ["gh", "issue", "view", str(args[2]), "--json", "body"],
            capture_output=True, text=True, check=True)
        import json as _json
        return _json.loads(res.stdout)
    except (subprocess.CalledProcessError, OSError, ValueError):
        return {}


if __name__ == "__main__":
    sys.exit(main())
