#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Q16 repository-safety gate for the Agent temporary workspace.

Contract (Owner Decision, #2552 Q16 / HR-04 Assist #2 packet):

* the only repository-local Agent scratch root is ``<repo>/temp/``;
* ``temp/`` MAY persist and be reused across tasks -- physical deletion is NOT
  a completion requirement;
* formal deliverables stay in canonical repository paths, never in ``temp/``;
* ``temp/`` is ``authority=false``: Claim / Result / recovery / correction can
  never depend on it;
* the existing ``.gitignore`` ``temp/`` protection must remain effective;
* nothing under ``temp/`` may ever become tracked / staged / force-added /
  committed / part of a PR diff / a release artifact -- i.e. the git history
  must prove exclusion;
* pre-commit / pre-push / pre-Result invoke ONE repository-safety check (this
  module) and any violation BLOCKs;
* restart / correction rebuilds from GitHub + the remote SAME branch / SAME PR
  and ignores stale ``temp/`` contents.

This is a check-only helper: it never mutates the repository.

CLI::

    python tools/ai-governance/temp_workspace_guard.py --gate [--base REF] [--json]

Exit codes: 0 = PASS, 1 = BLOCK, 2 = usage/transport error.
"""
from __future__ import annotations

import argparse
import json
import subprocess
import sys
from pathlib import Path

TEMP_ROOT = "temp/"
POLICY_SCHEMA_VERSION = "agent-temporary-workspace-v1"
REGISTRY_POLICY_KEY = "agent_temporary_workspace"
GUARD_PATH = "tools/ai-governance/temp_workspace_guard.py"

REQUIRED_PROHIBITIONS = (
    "tracked",
    "staged",
    "force-added",
    "committed",
    "pr-diff",
    "release-artifact",
)
REQUIRED_RECOVERY = "github-and-remote-branch-only"


class TempGuardError(Exception):
    """Raised when the guard cannot establish a fact (fail-closed)."""


def _git(root: Path, args: list[str]) -> subprocess.CompletedProcess:
    return subprocess.run(["git"] + args, cwd=str(root), capture_output=True,
                          text=True, encoding="utf-8", errors="replace")


def _lines(text: str) -> list[str]:
    return [line for line in (text or "").splitlines() if line.strip()]


# --------------------------------------------------------------------------- #
# primitive facts
# --------------------------------------------------------------------------- #

def gitignore_protects(root: Path) -> bool:
    """True when the ignore rules make ``temp/`` content untrackable."""
    probe = TEMP_ROOT + ".q16-ignore-probe"
    proc = _git(root, ["check-ignore", "-q", probe])
    return proc.returncode == 0


def tracked_temp_paths(root: Path) -> list[str]:
    """Paths under temp/ known to the index (tracked == proof of force-add)."""
    proc = _git(root, ["ls-files", "--", TEMP_ROOT])
    if proc.returncode != 0:
        raise TempGuardError(f"git ls-files failed: {proc.stderr.strip()}")
    return _lines(proc.stdout)


def staged_temp_paths(root: Path) -> list[str]:
    """Paths under temp/ present in the index but not yet committed, plus any
    staged add/modify/rename targeting temp/."""
    out: set[str] = set()
    names = _git(root, ["diff", "--cached", "--name-only", "--", TEMP_ROOT])
    if names.returncode != 0:
        raise TempGuardError(f"git diff --cached failed: {names.stderr.strip()}")
    out.update(_lines(names.stdout))
    status = _git(root, ["diff", "--cached", "--name-status"])
    if status.returncode != 0:
        raise TempGuardError(f"git diff --cached failed: {status.stderr.strip()}")
    for line in _lines(status.stdout):
        parts = line.split("\t")
        if len(parts) >= 2 and any(
                part.startswith(TEMP_ROOT) for part in parts[1:]):
            out.add(parts[1])
    return sorted(out)


def committed_temp_paths(root: Path, base: str) -> list[str]:
    """Paths under temp/ introduced between *base* and HEAD (PR-diff surface)."""
    proc = _git(root, ["diff", "--name-only", f"{base}...HEAD", "--", TEMP_ROOT])
    if proc.returncode != 0:
        raise TempGuardError(f"git diff {base}...HEAD failed: {proc.stderr.strip()}")
    return _lines(proc.stdout)


def temp_paths_exist(root: Path) -> list[str]:
    """Physical temp/ content (allowed; persistence is not a violation)."""
    base = root / "temp"
    if not base.exists():
        return []
    return [p.relative_to(root).as_posix() for p in sorted(base.rglob("*"))]


def registry_policy(root: Path) -> dict:
    """Load ``governance_policies.agent_temporary_workspace`` (fail-closed)."""
    registry = root / ".agents/registry.json"
    if not registry.exists():
        raise TempGuardError("registry.json missing")
    try:
        data = json.loads(registry.read_bytes().decode("utf-8-sig"))
    except (ValueError, OSError) as exc:
        raise TempGuardError(f"registry.json unreadable: {exc}")
    policies = data.get("governance_policies") or {}
    policy = policies.get(REGISTRY_POLICY_KEY)
    if not isinstance(policy, dict):
        raise TempGuardError(
            f"Registry governance_policies.{REGISTRY_POLICY_KEY} missing")
    return policy


def assert_policy_contract(policy: dict) -> None:
    """Machine-proof of ``authority=false`` and GitHub-only recovery."""
    if policy.get("schema_version") != POLICY_SCHEMA_VERSION:
        raise TempGuardError("temp workspace policy schema_version drift")
    if policy.get("root") != TEMP_ROOT:
        raise TempGuardError("temp workspace policy root drift")
    if policy.get("authority") is not False:
        raise TempGuardError("temp workspace must be authority=false")
    if policy.get("persistent") is not True:
        raise TempGuardError("temp workspace must be persistent")
    if policy.get("recovery") != REQUIRED_RECOVERY:
        raise TempGuardError("temp recovery must be GitHub+remote only")
    prohibited = tuple(policy.get("prohibited") or ())
    for item in REQUIRED_PROHIBITIONS:
        if item not in prohibited:
            raise TempGuardError(f"temp prohibition missing: {item}")
    if policy.get("git_ignored") is not True:
        raise TempGuardError("temp must stay git-ignored")


# --------------------------------------------------------------------------- #
# gate
# --------------------------------------------------------------------------- #

def safety_gate(root: Path, *, base: str = "origin/main") -> dict:
    """Run the whole Q16 repository-safety gate and return a report dict."""
    checks: dict[str, dict] = {}
    violations: list[str] = []

    policy = registry_policy(root)
    try:
        assert_policy_contract(policy)
        checks["policy_contract"] = {"ok": True}
    except TempGuardError as exc:
        checks["policy_contract"] = {"ok": False, "reason": str(exc)}
        violations.append(f"policy: {exc}")

    ignored = gitignore_protects(root)
    checks["gitignore_effective"] = {"ok": ignored}
    if not ignored:
        violations.append("gitignore: temp/ protection is not effective")

    tracked = tracked_temp_paths(root)
    checks["no_tracked_temp"] = {"ok": not tracked, "paths": tracked}
    for p in tracked:
        violations.append(f"tracked: {p}")

    staged = staged_temp_paths(root)
    checks["no_staged_temp"] = {"ok": not staged, "paths": staged}
    for p in staged:
        violations.append(f"staged: {p}")

    committed = committed_temp_paths(root, base)
    checks["no_pr_diff_temp"] = {"ok": not committed, "paths": committed,
                                 "base": base}
    for p in committed:
        violations.append(f"pr-diff: {p}")

    # persistence is explicitly allowed -- recorded, never a violation
    checks["persistent_temp_allowed"] = {
        "ok": True, "paths": temp_paths_exist(root),
        "note": "physical deletion is not a completion requirement"}

    ok = not violations and all(
        c["ok"] for k, c in checks.items() if k != "persistent_temp_allowed")
    return {
        "gate": "agent-temporary-workspace-q16",
        "schema_version": POLICY_SCHEMA_VERSION,
        "ok": ok,
        "violations": violations,
        "checks": checks,
        "authority": policy.get("authority"),
        "recovery": policy.get("recovery"),
    }


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--gate", action="store_true",
                        help="run the repository-safety gate")
    parser.add_argument("--base", default="origin/main",
                        help="merge-base ref for the PR-diff surface")
    parser.add_argument("--json", action="store_true",
                        help="emit the machine report")
    args = parser.parse_args(argv)

    if not args.gate:
        parser.error("--gate is required")

    root = Path(__file__).resolve().parents[2]
    try:
        report = safety_gate(root, base=args.base)
    except TempGuardError as exc:
        if args.json:
            print(json.dumps({"ok": False, "violations": [f"fail-closed: {exc}"],
                              "gate": "agent-temporary-workspace-q16"},
                             ensure_ascii=False))
        else:
            print(f"[TEMP-GATE] BLOCK fail-closed: {exc}", file=sys.stderr)
        return 1

    if args.json:
        print(json.dumps(report, ensure_ascii=False, indent=1))
    else:
        for check, info in report["checks"].items():
            print(f"[TEMP-GATE] {check}: {'PASS' if info.get('ok') else 'FAIL'}")
        for v in report["violations"]:
            print(f"[TEMP-GATE] violation: {v}")
        print(f"[TEMP-GATE] {'PASS' if report['ok'] else 'BLOCK'}")
    return 0 if report["ok"] else 1


if __name__ == "__main__":
    raise SystemExit(main())
