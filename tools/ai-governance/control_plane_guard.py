#!/usr/bin/env python3
from __future__ import annotations

import argparse
import hashlib
import json
import subprocess
from pathlib import Path

CONTROL_PATHS = ("AGENTS.md", ".agents", "tools/ai-governance")


class ControlPlaneError(RuntimeError):
    pass


def _run_git(repo: Path, *args: str) -> str:
    proc = subprocess.run(
        ["git", "-C", str(repo), *args],
        text=True,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        encoding="utf-8",
        errors="replace",
    )
    if proc.returncode != 0:
        detail = (proc.stderr or proc.stdout).strip()
        raise ControlPlaneError(f"git {' '.join(args)} failed: {detail}")
    return proc.stdout.strip()


def _resolve_commit(repo: Path, ref: str) -> str:
    return _run_git(repo, "rev-parse", "--verify", f"{ref}^{{commit}}")


def _object_id(repo: Path, commit: str, path: str) -> str:
    return _run_git(repo, "rev-parse", "--verify", f"{commit}:{path}")


def _fingerprint(repo: Path, commit: str) -> tuple[str, dict[str, str]]:
    objects = {path: _object_id(repo, commit, path) for path in CONTROL_PATHS}
    payload = "\n".join(f"{path}:{objects[path]}" for path in CONTROL_PATHS) + "\n"
    return hashlib.sha256(payload.encode("utf-8")).hexdigest(), objects


def snapshot(
    repo: Path,
    accepted_ref: str,
    work_ref: str,
    packet_control_plane_commit: str | None = None,
) -> dict[str, object]:
    accepted_commit = _resolve_commit(repo, accepted_ref)
    accepted_fingerprint, accepted_objects = _fingerprint(repo, accepted_commit)

    work_commit = _resolve_commit(repo, work_ref)
    try:
        work_fingerprint, work_objects = _fingerprint(repo, work_commit)
    except ControlPlaneError:
        work_fingerprint, work_objects = None, None

    packet_commit = None
    packet_fingerprint = None
    packet_objects = None
    packet_control_plane_stale = None
    if packet_control_plane_commit:
        packet_commit = _resolve_commit(repo, packet_control_plane_commit)
        packet_fingerprint, packet_objects = _fingerprint(repo, packet_commit)
        packet_control_plane_stale = packet_fingerprint != accepted_fingerprint

    return {
        "schema": "huayan.ads-control-plane-snapshot/v1",
        "accepted_ref": accepted_ref,
        "accepted_commit": accepted_commit,
        "accepted_fingerprint": accepted_fingerprint,
        "accepted_objects": accepted_objects,
        "packet_control_plane_commit": packet_commit,
        "packet_control_plane_fingerprint": packet_fingerprint,
        "packet_control_plane_objects": packet_objects,
        "packet_control_plane_stale": packet_control_plane_stale,
        "work_ref": work_ref,
        "work_commit": work_commit,
        "work_fingerprint": work_fingerprint,
        "work_objects": work_objects,
        "worktree_control_plane_stale": work_fingerprint != accepted_fingerprint,
    }


def main() -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Resolve/guard the accepted ADS control-plane independently of the current work branch. "
            "Refresh refs/remotes/origin/main before invoking this tool."
        )
    )
    parser.add_argument("--repo", default=".", help="Repository working tree")
    parser.add_argument("--accepted-ref", default="refs/remotes/origin/main")
    parser.add_argument("--work-ref", default="HEAD")
    parser.add_argument("--packet-control-plane-commit")
    parser.add_argument("--expect-fingerprint")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()

    repo = Path(args.repo).resolve()
    print("START ads-control-plane-guard", flush=True)
    try:
        print("PROGRESS resolve accepted control-plane", flush=True)
        data = snapshot(
            repo,
            args.accepted_ref,
            args.work_ref,
            args.packet_control_plane_commit,
        )
        if data["packet_control_plane_stale"] is True:
            print(
                "FAIL CONTROL_PLANE_STALE "
                f"packet={data['packet_control_plane_fingerprint']} "
                f"latest={data['accepted_fingerprint']}",
                flush=True,
            )
            return 42
        if (
            args.expect_fingerprint
            and data["accepted_fingerprint"] != args.expect_fingerprint
        ):
            print(
                "FAIL CONTROL_PLANE_STALE "
                f"expected={args.expect_fingerprint} actual={data['accepted_fingerprint']}",
                flush=True,
            )
            return 42

        if args.json:
            print(json.dumps(data, ensure_ascii=False, sort_keys=True), flush=True)
        else:
            print(
                "PROGRESS "
                f"accepted_commit={data['accepted_commit']} "
                f"fingerprint={data['accepted_fingerprint']} "
                f"worktree_stale={str(data['worktree_control_plane_stale']).lower()} "
                f"packet_stale={str(data['packet_control_plane_stale']).lower()}",
                flush=True,
            )
        print("DONE ads-control-plane-guard", flush=True)
        return 0
    except (ControlPlaneError, OSError) as exc:
        print(f"FAIL CONTROL_PLANE_UNREADABLE {exc}", flush=True)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
