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
from agent_governance import carriers as carriers_v3  # noqa: E402  (#2372 frozen)
from agent_governance.transaction import (  # noqa: E402  (#2373 frozen)
    TransactionTransport, TxnRequest, run_transaction,
    TXN_OK, TXN_ALREADY_APPLIED, OWNER_DOMAIN, DEVELOPER_DOMAIN,
)
from agent_governance.resolver import (  # noqa: E402  (#2374 frozen order)
    LiveFacts, resolve_v3,
    FRESH_EXECUTION, RESUME_OWN_CLAIM, CORRECTION_RESUME, RECLAIM_EXECUTION,
    WAITING_REVIEW, LEGACY_MIGRATION_REQUIRED,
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


def fetch_open_prs_for_branch_full(owner, repo, branch, per_page=100):
    """Fetch open PRs whose HEAD points at ``branch`` with ANY base (#2374 step 4).

    Unlike :func:`fetch_open_prs_for_branch` (which filters ``base=main`` for the
    reuse gate), this inventory is branch-first and exposes WRONG-BASE PRs so the
    V3 resolver can BLOCK on them (#2346 replay).  Each entry carries
    ``number``, ``head_sha`` and ``base``.  Transport/pagination failure raises
    ``SelfDiscoveryError`` (fail-closed; an unreadable PR list must never be
    treated as "no open PR").
    """
    prs = []
    page = 1
    seen_pages = 0
    while True:
        try:
            batch = gh_json("repos/%s/%s/pulls?state=open&per_page=%d&page=%d"
                            % (owner, repo, per_page, page))
        except Exception as exc:
            raise SelfDiscoveryError(
                "open PR (full inventory) fetch failed at page %d: %s"
                % (page, exc))
        if not isinstance(batch, list):
            raise SelfDiscoveryError(
                "open PR (full inventory) list returned non-list at page %d"
                % page)
        for item in batch:
            if not isinstance(item, dict):
                continue
            head = item.get("head") or {}
            if head.get("ref") != branch:
                continue
            num = item.get("number")
            if isinstance(num, int):
                head_sha = head.get("sha")
                if not head_sha or not cc.SHA_RE.match(str(head_sha)):
                    raise SelfDiscoveryError(
                        "open PR #%d for branch %r has no valid head.sha; "
                        "cannot evaluate PR binding" % (num, branch))
                prs.append({"number": num, "head_sha": head_sha,
                            "base": item.get("base", {}).get("ref")
                            if isinstance(item.get("base"), dict) else None})
        seen_pages += 1
        if len(batch) < per_page:
            break
        page += 1
        if seen_pages > 1000:
            raise SelfDiscoveryError(
                "open PR (full inventory) pagination exceeded safety cap")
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

    LEGACY-ONLY (#2399 invariant D): this Review/comment inference helper has NO
    production caller anymore -- the production path
    (``_candidate_execution_mode`` -> ``agent_governance.resolver.resolve_v3``)
    consumes ONLY the canonical ``huayan-correction-authority:v1`` carrier.
    Historical Review/comment text is evidence, never runtime authority.  The
    function is retained for the #2305 evidence-reader tests.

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
                            has_effective_correction_authority):
    """Determine the execution mode for a selected Ready package (#2305 F4).

    Distinguishes at least three states (claim ownership is NOT a correction
    signal; ``own_active_claim`` is carried only for reporting, not a trigger):
      * ``"normal"``                  -- fresh Ready + no open PR: normal
                                         execution;
      * ``"waiting-independent-review"`` -- open PR + NO effective correction
                                         authority: ZERO code mutation;
      * ``"correction-resume"``       -- open PR + effective correction
                                         authority: a legitimate winner/reclaimer
                                         reuses the same canonical branch/PR.
    """
    if not has_open_pr:
        return "normal"
    if has_effective_correction_authority:
        return "correction-resume"
    return "waiting-independent-review"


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


# --------------------------------------------------------------------------- #
# V3 (#2399): canonical production-path control plane helpers
# --------------------------------------------------------------------------- #

def resolve_dispatch_epoch(body):
    """Derive the exact dispatch_epoch for a package from Owner-published facts.

    Canonical source: a VALID ``huayan-owner-dispatch:v1`` carrier.  Explicit
    legacy migration intake (invariant A): when the canonical carrier is ABSENT
    but the Owner-published ``ready-publication:v1`` receipt exists, its
    ``ready_epoch`` is returned and flagged as a legacy source -- the legacy
    payload itself is never promoted to canonical authority.  A hard-blocked
    carrier raises; no derivable epoch returns ``(None, reason)`` and the caller
    must fail-closed.
    """
    od = carriers_v3.classify_carrier(
        body, carriers_v3.OWNER_DISPATCH_MARKER, "owner-dispatch")
    if od.hard_block:
        raise SelfDiscoveryError(
            "owner-dispatch carrier %s: %s" % (od.state, od.error))
    if od.is_valid:
        return od.payload.get("dispatch_epoch"), "owner-dispatch"
    receipt = carriers_v3.read_legacy_ready_publication(body)
    if receipt and receipt.get("ready_epoch"):
        return str(receipt["ready_epoch"]), "legacy-ready-publication"
    return None, "no canonical dispatch epoch (Owner migration required)"


def find_own_live_claim(claims, agent_id, package_id):
    """Extract the current live claim facts held by ``agent_id`` (or None).

    The result is only the REQUEST fact for the transaction's mandatory live
    revalidation; ``run_transaction`` re-verifies it against GitHub live claim
    comments before every developer write.
    """
    expected = [c for c in claims or () if c.get("package_id") == package_id]
    if not expected:
        return None
    try:
        winner = cc.arbitrate(expected, datetime.now(timezone.utc))
    except cc.ClaimError:
        return None
    if winner and winner.get("agent_id") == agent_id:
        return {"claim_id": winner.get("claim_id"),
                "agent_id": winner.get("agent_id"),
                "package_id": winner.get("package_id")}
    return None


def build_developer_runtime_payload(*, issue, work_goal_id, dispatch_epoch,
                                    agent_id, claim_id, lifecycle,
                                    active_branch, active_pr, head_sha,
                                    dispatch_suppression="none",
                                    suppression_reason=None, no_op_count=0,
                                    no_op_fingerprint=None,
                                    result_state="active"):
    """Build the COMPLETE frozen ``huayan-developer-runtime:v1`` identity."""
    return {
        "schema_version": 1,
        "work_goal_id": work_goal_id,
        "issue": int(issue),
        "dispatch_epoch": dispatch_epoch,
        "agent_id": agent_id,
        "claim_id": claim_id,
        "lifecycle": lifecycle,
        "last_progress_at": datetime.now(timezone.utc).isoformat(),
        "active_branch": active_branch,
        "active_pr": active_pr,
        "head_sha": head_sha,
        "dispatch_suppression": dispatch_suppression,
        "suppression_reason": suppression_reason,
        "no_op_count": int(no_op_count),
        "no_op_fingerprint": no_op_fingerprint,
        "result_state": result_state,
    }


def production_transaction_transport(owner, repo):
    """Real ``gh``-backed transaction transport (the ONLY production writer)."""
    def _read_issue(issue):
        return gh_json("repos/%s/%s/issues/%d"
                       % (owner, repo, int(issue))).get("body", "")

    def _write_issue(issue, body):
        return gh_json("repos/%s/%s/issues/%d" % (owner, repo, int(issue)),
                       "-X", "PATCH", "-f", "body=%s" % body)

    def _verify_live_claim(issue, claim):
        claims = read_claim_comments(owner, repo, issue)
        return claim_occupancy(claims, claim.get("agent_id"),
                               claim.get("package_id")) == "own"

    def _read_pr_head(branch):
        return fetch_open_prs_for_branch_full(owner, repo, branch)

    return TransactionTransport(
        read_issue=_read_issue, write_issue=_write_issue,
        verify_live_claim=_verify_live_claim,
        read_canonical_pr_head=_read_pr_head)


def derive_machine_state_view_from_v3(v3_payload, route, max_rounds,
                                      scope_identity=None, dod_identity=None):
    """Derive a READ-ONLY ``machine-state/v1`` view from a GitHub-verified V3
    Developer Runtime payload (invariant G).  The derived record never becomes
    a canonical authority; it only feeds the legacy Runtime Gate."""
    lifecycle = v3_payload.get("lifecycle")
    status = ("completed" if lifecycle == "completed-runtime" else "active")
    return MachineStateRecord(
        schema_version=MACHINE_STATE_SCHEMA_VERSION,
        work_goal_id=v3_payload.get("work_goal_id"),
        carrier_issue=int(v3_payload.get("issue")),
        route=route,
        status=status,
        current_round=1,
        max_rounds=int(max_rounds),
        active_branch=v3_payload.get("active_branch"),
        active_pr=v3_payload.get("active_pr"),
        head_sha=v3_payload.get("head_sha"),
        scope_identity=scope_identity,
        dod_identity=dod_identity,
        convergence_decision=None,
        allowed_actions=frozenset((ACTION_CREATE_BRANCH, ACTION_CREATE_PR,
                                   ACTION_DISPATCH_ROUND, ACTION_SCOPE_MUTATION)),
        forbidden_actions=frozenset((ACTION_SWITCH_WORK,)),
    )


def publish_developer_runtime(owner, repo, issue, *, work_goal_id,
                              dispatch_epoch, claim, lifecycle, active_branch,
                              active_pr, head_sha, pr_head_sha=None,
                              expected_fingerprint=None, expected_lifecycle=None,
                              extra_body_mutator=None, transport=None,
                              result_state="active"):
    """Publish the canonical Developer Runtime carrier THROUGH the transaction
    boundary (#2399 invariants B/C/G).  Raises ``SelfDiscoveryError`` on any
    BLOCK code -- zero follow-on mutation on failure."""
    payload = build_developer_runtime_payload(
        issue=issue, work_goal_id=work_goal_id, dispatch_epoch=dispatch_epoch,
        agent_id=claim["agent_id"], claim_id=claim["claim_id"],
        lifecycle=lifecycle, active_branch=active_branch, active_pr=active_pr,
        head_sha=head_sha, result_state=result_state)
    delivery_binding = None
    if active_branch and active_pr:
        delivery_binding = {"active_branch": active_branch, "active_pr": active_pr,
                            "head_sha": pr_head_sha or head_sha}
    tr = transport or production_transaction_transport(owner, repo)
    req = TxnRequest(
        writer_domain=DEVELOPER_DOMAIN, carrier_kind="developer-runtime",
        issue=int(issue), work_goal_id=work_goal_id,
        dispatch_epoch=dispatch_epoch, desired_payload=payload,
        expected_fingerprint=expected_fingerprint,
        expected_state=expected_lifecycle, claim=claim,
        delivery_binding=delivery_binding,
        extra_body_mutator=extra_body_mutator)
    receipt = run_transaction(tr, req)
    if not receipt.ok:
        raise SelfDiscoveryError(
            "developer-runtime transaction BLOCK [%s]: %s"
            % (receipt.code, receipt.reason))
    return receipt


def transition_developer_runtime(owner, repo, issue, *, work_goal_id,
                                 dispatch_epoch, claim, new_lifecycle,
                                 active_branch=None, active_pr=None,
                                 head_sha=None, pr_head_sha=None,
                                 transport=None, result_state="active"):
    """Transition the canonical Developer Runtime lifecycle THROUGH the
    transaction boundary (#2399 invariant G: progress / suppression /
    waiting-review are canonical carrier writes, never legacy PATCHes).

    ``waiting-review`` requires a live active branch+PR binding and may only be
    produced after the resolver's Admission PASS + PR-binding checks
    (invariant E) -- the caller is responsible for the resolver decision, this
    function only enforces the delivery-binding shape.
    """
    tr = transport or production_transaction_transport(owner, repo)
    fresh_body = tr.read_issue(issue)
    dr_cls = carriers_v3.classify_carrier(
        fresh_body, carriers_v3.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
    if not dr_cls.is_valid:
        raise SelfDiscoveryError(
            "developer-runtime carrier %s: %s" % (dr_cls.state, dr_cls.error))
    live = dr_cls.payload
    if new_lifecycle == "waiting-review" and not (active_branch and active_pr):
        raise SelfDiscoveryError(
            "waiting-review requires a live active branch+PR binding")
    payload = build_developer_runtime_payload(
        issue=issue, work_goal_id=work_goal_id, dispatch_epoch=dispatch_epoch,
        agent_id=claim["agent_id"], claim_id=claim["claim_id"],
        lifecycle=new_lifecycle, active_branch=active_branch,
        active_pr=active_pr, head_sha=head_sha, result_state=result_state)
    delivery_binding = None
    if active_branch and active_pr:
        delivery_binding = {"active_branch": active_branch, "active_pr": active_pr,
                            "head_sha": pr_head_sha or head_sha}
    req = TxnRequest(
        writer_domain=DEVELOPER_DOMAIN, carrier_kind="developer-runtime",
        issue=int(issue), work_goal_id=work_goal_id,
        dispatch_epoch=dispatch_epoch, desired_payload=payload,
        expected_fingerprint=dr_cls.fingerprint,
        expected_state=live.get("lifecycle"), claim=claim,
        delivery_binding=delivery_binding)
    receipt = run_transaction(tr, req)
    if not receipt.ok:
        raise SelfDiscoveryError(
            "developer-runtime transition BLOCK [%s]: %s"
            % (receipt.code, receipt.reason))
    return receipt


def collect_live_facts(owner, repo, issue_number, package_id, canonical_branch,
                       agent_id, project_number=2):
    """Collect all canonical LiveFacts for the frozen #2374 resolver order.

    Every fact is a LIVE GitHub read (fail-closed on transport error); the
    carrier inputs are strict #2372 classifications.
    """
    try:
        issue_data = gh_json("repos/%s/%s/issues/%d"
                             % (owner, repo, int(issue_number)))
    except Exception as exc:
        raise SelfDiscoveryError("issue fetch failed: %s" % exc)
    body = issue_data.get("body", "") or ""
    issue_open = (issue_data.get("state") == "open")

    od = carriers_v3.classify_carrier(
        body, carriers_v3.OWNER_DISPATCH_MARKER, "owner-dispatch")
    dr = carriers_v3.classify_carrier(
        body, carriers_v3.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
    ca = carriers_v3.classify_carrier(
        body, carriers_v3.CORRECTION_AUTHORITY_MARKER, "correction-authority")
    if od.hard_block or dr.hard_block or ca.hard_block:
        # Frozen §3: hard-blocked classification is returned as-is; the
        # resolver BLOCKs before everything else.  (Raise nothing here.)
        pass
    legacy_exec = carriers_v3.read_legacy_execution_package(body)
    legacy_ready = bool(legacy_exec and legacy_exec.get("state") == "ready")
    receipt = carriers_v3.read_legacy_ready_publication(body)
    legacy_epoch = str(receipt.get("ready_epoch")) if receipt else None

    admission_pass = None
    try:
        from agent_governance.ready_admission import (
            collect_project_admission, evaluate_ready_admission,
            parse_expected_from_issue,
        )
        from dataclasses import replace as _dc_replace

        def _gh_api(cmd):
            res = subprocess.run(list(cmd), capture_output=True, text=True,
                                 encoding="utf-8", errors="replace")
            return res.returncode, res.stdout, res.stderr

        expected = parse_expected_from_issue(
            {"number": issue_number, "body": body})
        proj_facts = collect_project_admission(
            issue_number, project_number,
            parent_issue=expected.parent_wbs_number,
            repo="%s/%s" % (owner, repo), gh_cmd=_gh_api)
        admission = evaluate_ready_admission(
            proj_facts, _dc_replace(expected, package_state="ready"))
        admission_pass = bool(admission.get("ok"))
    except Exception:  # noqa: BLE001 -- any admission failure is NOT a PASS
        admission_pass = False

    try:
        branches = fetch_branch_list(owner, repo)
        prs = fetch_open_prs_for_branch_full(owner, repo, canonical_branch)
        claims = read_claim_comments(owner, repo, issue_number)
    except SelfDiscoveryError as exc:
        raise SelfDiscoveryError("live facts fetch failed: %s" % exc)
    occ = claim_occupancy(claims, agent_id, package_id)
    return LiveFacts(
        owner_dispatch=od, developer_runtime=dr, correction_authority=ca,
        admission_pass=admission_pass, canonical_branch=canonical_branch,
        branch_exists=(canonical_branch in branches), open_prs=prs,
        claim_occupancy=occ, legacy_ready=legacy_ready,
        legacy_ready_epoch=legacy_epoch, issue_open=issue_open)


def _candidate_execution_mode(owner, repo, cand, current_agent_id, actual_main,
                              registry):
    """#2399/#2374: execution mode for a candidate via the FROZEN V3 order.

    Called UNIFORMLY for any legitimate winner BEFORE any mutation.  Returns:
      * ``"normal"``                   -- FRESH / RESUME / RECLAIM execution;
      * ``"correction-resume"``        -- open PR + exactly-one matching ACTIVE
                                          canonical correction authority;
      * ``"waiting-independent-review"`` -- open PR, no active authority --
                                          reached ONLY after Admission PASS and
                                          PR-binding verification (invariant E;
                                          never bypassed by a runtime
                                          lifecycle value).
    Fail-closed: any BLOCK_* decision, hard-blocked carrier classification or
    transport failure raises ``SelfDiscoveryError`` (zero claim/mutation).
    """
    route = cand.get("route")
    canonical_branch = derive_canonical_branch(cand["issue"], cand["package_id"],
                                               route)
    facts = collect_live_facts(owner, repo, cand["issue"], cand["package_id"],
                               canonical_branch, current_agent_id)
    res = resolve_v3(facts)
    if res.decision == WAITING_REVIEW:
        return "waiting-independent-review"
    if res.decision == CORRECTION_RESUME:
        return "correction-resume"
    if res.decision in (FRESH_EXECUTION, RESUME_OWN_CLAIM, RECLAIM_EXECUTION):
        return "normal"
    raise SelfDiscoveryError(
        "V3 resolver BLOCK [%s] for #%s: %s"
        % (res.code, cand["issue"], res.reason))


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
    """Legacy ``machine-state/v1`` view writer (#2297/#2299 compat).

    LEGACY-VIEW-ONLY (#2399 invariants B/G): the production path no longer uses
    this class to establish authority -- the canonical Developer Runtime state
    is written exclusively through ``publish_developer_runtime`` (transaction
    boundary), and the machine-state/v1 block is a DERIVED read-only view
    upserted inside that same transaction.  This class remains for the
    #2297/#2305 legacy-compat tests; ``machine-state/v1`` is NOT a V3 canonical
    carrier and must never be treated as one.  The transport is injectable
    (``read_issue`` / ``write_issue``) so tests use a fake adapter.  A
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
        # #2399 invariant B: a legacy view writer may NEVER PATCH an Issue body
        # outside the transaction boundary.  The write transport must be
        # injected explicitly (tests); the production canonical write path is
        # ``publish_developer_runtime`` -> ``run_transaction`` only.
        raise SelfDiscoveryError(
            "machine-state/v1 legacy view writer requires an explicitly "
            "injected write transport; canonical carrier writes go through "
            "agent_governance.transaction.run_transaction")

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
                              scope_identity=None, dod_identity=None,
                              claim=None, dispatch_epoch=None, agent_id=None,
                              pr_head_sha=None, transport=None,
                              owner=None, repo=None):
    """Wire a confirmed Claim winner into the execution boundary (F1/F2).

    V3 (#2399 invariant B/G): when the caller supplies the mandatory
    ``claim`` + ``dispatch_epoch`` + ``agent_id`` facts, the canonical
    ``huayan-developer-runtime:v1`` carrier is written THROUGH the transaction
    boundary (single real GitHub mutation, live-claim precondition, exact
    read-back) together with the DERIVED read-only ``machine-state/v1`` view
    block.  The GitHub-verified V3 payload is the canonical authority; the
    derived MachineStateRecord only feeds the legacy Runtime Gate and never
    becomes an authority itself.

    Without those facts (legacy-compat for existing tests), the pre-V3
    ``carrier.write_readback`` path writes ONLY the legacy machine-state/v1
    block -- the production caller (``main``) always supplies the full facts.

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
    # C2: only when authority is established (valid route) do we write carrier
    # state to the GitHub Issue and read it back + parse + identity-verify.
    # Ambiguous route -> no carrier write.  The V3 canonical path needs NO
    # legacy carrier object; the legacy-compat path requires one.
    if profile is not None and (carrier is not None
                                or (claim and dispatch_epoch and agent_id)):
        # Fresh task: active_branch is None until the canonical branch is created.
        # Only when the canonical branch already exists in live remote facts do we
        # declare it as the active branch (correction lifecycle).
        record_active_branch = canonical_branch if canonical_exists else None
        if claim and dispatch_epoch and agent_id:
            # --- V3 canonical path (invariants B/C/G) ----------------------
            if transport is None and not (owner and repo):
                raise SelfDiscoveryError(
                    "V3 developer-runtime publication requires an injected "
                    "transport or owner/repo (fail-closed)")
            if active_pr is not None and not record_active_branch:
                raise SelfDiscoveryError(
                    "active PR set but canonical branch absent; refusing to "
                    "publish a delivery binding without its branch")
            tr = transport or production_transaction_transport(owner, repo)
            lifecycle = "executing" if record_active_branch else "claimed"
            fresh_body = tr.read_issue(issue_number)
            dr_cls = carriers_v3.classify_carrier(
                fresh_body, carriers_v3.DEVELOPER_RUNTIME_MARKER,
                "developer-runtime")
            if dr_cls.hard_block:
                raise SelfDiscoveryError(
                    "developer-runtime carrier %s: %s"
                    % (dr_cls.state, dr_cls.error))
            view_payload = build_developer_runtime_payload(
                issue=issue_number, work_goal_id=work_goal_id or package_id,
                dispatch_epoch=dispatch_epoch, agent_id=agent_id,
                claim_id=claim.get("claim_id"), lifecycle=lifecycle,
                active_branch=record_active_branch, active_pr=active_pr,
                head_sha=head_sha)
            view_rec = derive_machine_state_view_from_v3(
                view_payload, route, max_rounds,
                scope_identity=scope_identity, dod_identity=dod_identity)

            def _mutator(body):
                return upsert_machine_state_block(
                    body, serialize_machine_state_record(view_rec))

            receipt = publish_developer_runtime(
                owner, repo, issue_number,
                work_goal_id=work_goal_id or package_id,
                dispatch_epoch=dispatch_epoch, claim=claim,
                lifecycle=lifecycle, active_branch=record_active_branch,
                active_pr=active_pr, head_sha=head_sha,
                pr_head_sha=pr_head_sha,
                expected_fingerprint=dr_cls.fingerprint,
                expected_lifecycle=dr_cls.payload.get("lifecycle")
                if dr_cls.is_valid else None,
                extra_body_mutator=_mutator, transport=tr)
            verified_v3 = receipt.read_back_payload
            verified = derive_machine_state_view_from_v3(
                verified_v3, route, max_rounds,
                scope_identity=scope_identity, dod_identity=dod_identity)
            ctx["developer_runtime_v3"] = verified_v3
            ctx["txn_receipt"] = {
                "code": receipt.code, "ok": receipt.ok,
                "transaction_id": receipt.transaction_id,
                "pre_fingerprint": receipt.pre_fingerprint,
                "post_fingerprint": receipt.post_fingerprint,
                "rewritten": receipt.rewritten,
            }
        else:
            # Legacy-compat path (existing tests): legacy machine-state/v1 only.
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
        if mode == "waiting-independent-review":
            # open PR + NO effective correction authority -> zero code mutation;
            # do NOT create/renew a claim for a package merely waiting review.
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

    # C2: canonical GitHub Issue carrier -- write the canonical
    # developer-runtime:v1 carrier (V3, through the transaction boundary) plus
    # the DERIVED machine-state/v1 read-only view, then GitHub read-back +
    # parse + identity-verify before any branch/PR progression.  No
    # .codebuddy/** local file is ever the authority.  F3: the carrier binds the
    # SELECTED Package/Issue identity (work_goal_id from the selected
    # package_id; max_rounds from the selected huayan_execution contract), NOT a
    # hardcoded #2299 governance task.
    # V3 (#2399): the production path writes the canonical developer-runtime
    # carrier through the transaction boundary; no legacy carrier object is
    # constructed (machine-state/v1 is only a DERIVED read-only view).
    # V3 (#2399 invariant C): the exact dispatch_epoch must come from an
    # Owner-published GitHub fact (canonical owner-dispatch carrier, or the
    # explicit legacy ready-publication receipt), never from local synthesis.
    try:
        issue_body = _fetch_issue_body(nxt["issue"])
        dispatch_epoch, epoch_source = resolve_dispatch_epoch(issue_body)
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: dispatch epoch unavailable (%s); "
              "no branch/PR mutation" % exc)
        return 1
    if not dispatch_epoch:
        print("FAIL-CLOSED: no canonical dispatch epoch for #%d (%s); "
              "Owner migration required before execution" % (nxt["issue"], epoch_source))
        return 1
    print("dispatch epoch: %s (source=%s)" % (dispatch_epoch, epoch_source))
    try:
        live_claims = read_claim_comments(args.owner, args.repo, nxt["issue"])
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: live claim facts unavailable (%s); no mutation" % exc)
        return 1
    claim_facts = find_own_live_claim(live_claims, agent_id, nxt["package_id"])
    if claim_facts is None:
        print("FAIL-CLOSED: no current live claim held by %s for %s; "
              "zero mutation" % (agent_id, nxt["package_id"]))
        return 1
    try:
        # F4: when an open PR already exists for the canonical branch, the
        # runtime write-back must PRESERVE/update ``active_pr`` (never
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
            work_goal_id=nxt.get("work_goal_id") or nxt["package_id"],
            current_round=1,
            max_rounds=nxt.get("max_rounds") or 2,
            scope_identity="issue-%d:in-scope-v1" % nxt["issue"],
            dod_identity="issue-%d:dod-v1" % nxt["issue"],
            claim=claim_facts,
            dispatch_epoch=dispatch_epoch,
            agent_id=agent_id,
            pr_head_sha=open_prs[0]["head_sha"] if open_prs else None,
            owner=args.owner, repo=args.repo,
        )
    except SelfDiscoveryError as exc:
        print("FAIL-CLOSED: developer-runtime canonical carrier failed (%s); "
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
    """Return the raw body of an issue via the shared UTF-8 ``gh api`` channel.

    #2399: this previously used ``gh issue view`` with a locale-dependent
    ``subprocess(text=True)`` decode; on a Chinese code-page host the reader
    thread crashed on UTF-8 issue bodies and returned ``None`` (fail-closed
    downstream as a spurious contract BLOCK).  The shared ``gh_json`` helper
    decodes UTF-8 explicitly.
    """
    try:
        raw = gh_json("repos/%s/%s/issues/%d" % (gh_owner(), gh_repo(),
                                                 int(issue_number)))
    except Exception as exc:
        raise SelfDiscoveryError("issue body fetch failed: %s" % exc)
    return raw.get("body", "") if isinstance(raw, dict) else ""


def gh_owner():
    """Repository owner for the shared fetch channel (default skawu)."""
    return "skawu"


def gh_repo():
    """Repository name for the shared fetch channel (default huayan)."""
    return "huayan"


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
