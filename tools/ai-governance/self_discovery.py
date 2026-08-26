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
from datetime import datetime, timedelta, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

import check_execution_contract as ec   # noqa: E402  (Ready Queue resolver #2275)
import check_claim_arbitration as cc    # noqa: E402  (Claim/Lease core #2276)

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
    """Fetch open issues (snapshot) from GitHub for Ready Queue resolution."""
    return gh_json("repos/%s/%s/issues?state=open&per_page=%d" % (owner, repo, per_page))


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


def confirm_winner(owner, repo, issue_number, claim):
    """Round-trip reread + verify + arbitrate to confirm the agent is winner.

    Reads the claim comment(s) back from GitHub, validates the reread claim,
    verifies round-trip identity, checks remote-main safety, and arbitrates.
    Returns the winner's claim_id.  Raises SelfDiscoveryError if not the unique
    winner (fail-closed; do NOT create any worktree/branch).
    """
    comments = gh_json("repos/%s/%s/issues/%d/comments" % (owner, repo, issue_number))
    reread_claims = []
    for c in comments:
        try:
            reread_claims.append(cc.normalize_claim(_extract_claim_json(c.get("body") or "")))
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
    cc.check_remote_main(reread, claim["remote_main_sha"])
    winner = cc.arbitrate(reread_claims, claim["claimed_at"])
    if winner is None or winner["claim_id"] != claim["claim_id"]:
        raise SelfDiscoveryError("self-discovery did not win arbitration; abort")
    return winner["claim_id"]


def _collect_dependency_numbers(issues):
    """Collect all dependency issue/PR numbers referenced by open execution blocks.

    Parses each open issue's huayan_execution block (when present) and returns
    two int sets (issue numbers, PR numbers).  Malformed/missing blocks are
    skipped; only machine-readable blocks contribute dependencies.
    """
    issues_set, prs_set = set(), set()
    for issue in issues:
        try:
            block = ec.parse_execution_block(issue)
            deps = block.get("dependencies", {})
        except ec.ContractError:
            continue
        issues_set.update(deps.get("issues", []))
        prs_set.update(deps.get("prs", []))
    return issues_set, prs_set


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

    # --- Winner-gated claim ---
    claim = prepare_claim(nxt["package_id"], actual_main)
    comment = publish_claim(args.owner, args.repo, nxt["issue"], claim)
    print("claim comment: %s" % comment["id"])
    winner = confirm_winner(args.owner, args.repo, nxt["issue"], claim)
    print("winner confirmed: %s" % winner)
    print("PASS: claim won; safe to create task worktree/branch for #%d" % nxt["issue"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
