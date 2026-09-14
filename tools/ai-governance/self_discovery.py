#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Stable Self-discovery entrypoint (Native-v2 hard cutover, RB-06).

Imported API stays backward-compatible by re-exporting self_discovery_core
read-only helpers. The ordinary generic Developer request enters the ONE
Native-v2 global queue ONLY: Ready -> exactly-one Work Control v2 -> pre-Claim
resolver -> Claim v2 -> post-Claim resolver -> non-terminal execution context.
Queue empty is a normal terminal for the run and NEVER a v1 fallback signal.
The legacy v1 bootstrap survives only behind the explicit ``--legacy-audit``
bounded switch.
"""
from __future__ import annotations

import re
import sys

import self_discovery_core as _core

for _name in dir(_core):
    if not _name.startswith("__"):
        globals()[_name] = getattr(_core, _name)


_DEVELOPER_ROLE_MARKERS = (
    "项目高级开发工程师",
    "高级开发工程师",
    "hr-dev-01",
    "local-senior-dev",
)


def _normalized_request(text):
    """Normalize only spacing/case for generic-entry intent detection."""
    return re.sub(r"\s+", "", (text or "").strip().lower())


def _is_developer_current_work_request(request_text):
    """Recognize the canonical generic Developer entry without absorbing Owners.

    The role marker is mandatory.  Therefore generic Owner prompts such as
    ``作为产品负责人，执行当前工作`` never become Developer Self-discovery work.
    """
    normalized = _normalized_request(request_text)
    if not normalized:
        return False
    has_developer_role = any(marker.replace(" ", "") in normalized
                             for marker in _DEVELOPER_ROLE_MARKERS)
    if not has_developer_role:
        return False
    return ("执行当前工作" in normalized
            or "执行当前ready工作" in normalized
            or "执行当前ready队列" in normalized)


def detect_mode(request_text, has_issue_pointer=False,
                has_owner_new_requirement=False):
    """Compatibility-aware startup mode detection for the stable entrypoint.

    Preserve the core fail-closed ordering, but restore the long-standing
    HR-DEV-01 natural-language entry used by project operation.
    """
    if has_owner_new_requirement:
        return MODE_INTAKE_ONLY
    if has_issue_pointer:
        return MODE_EXPLICIT
    if _is_developer_current_work_request(request_text):
        return MODE_SELF_DISCOVERY
    return _core.detect_mode(
        request_text,
        has_issue_pointer=has_issue_pointer,
        has_owner_new_requirement=has_owner_new_requirement,
    )


def _arg_value(argv, flag):
    try:
        idx = argv.index(flag)
    except ValueError:
        return None
    return argv[idx + 1] if idx + 1 < len(argv) else None


def _is_generic_ready(argv):
    if "--issue-pointer" in argv:
        return False
    if "--ready" in argv:
        return True
    request = _arg_value(argv, "--request")
    if request is None:
        return False
    return detect_mode(request) == MODE_SELF_DISCOVERY


def _paged_native_v2_gh_json(cmd, context):
    """Native-v2 transport with complete OPEN-Issue inventory pagination."""
    import native_v2 as _nv2

    inventory = "repos/skawu/huayan/issues?state=open&per_page=100"
    if not cmd or cmd[-1] != inventory:
        return _nv2._gh_json(cmd, context)

    out = []
    page = 1
    while True:
        page_cmd = list(cmd)
        page_cmd[-1] = f"{inventory}&page={page}"
        batch = _nv2._gh_json(page_cmd, f"{context} page {page}")
        if not isinstance(batch, list):
            raise _nv2.NativeV2Error(
                f"OPEN Issue inventory page {page} is not a list")
        out.extend(batch)
        if len(batch) < 100:
            return out
        page += 1
        if page > 1000:
            raise _nv2.NativeV2Error(
                "OPEN Issue inventory pagination exceeded safety cap")


def main(argv=None):
    args = list(sys.argv[1:] if argv is None else argv)
    if "--legacy-audit" in args:
        if _is_generic_ready(args):
            args = [a for a in args if a != "--legacy-audit"]
        else:
            from bootstrap_remote_main import _legacy_bootstrap_main
            return _legacy_bootstrap_main(args[args.index("--legacy-audit") + 1:]
                                          if args.index("--legacy-audit") + 1
                                          < len(args) else [])

    from native_v2_production_session import run_native_v2_session
    forward = []
    profile = _arg_value(args, "--profile")
    if profile:
        forward += ["--profile", profile]
    agent_id = _arg_value(args, "--agent-id")
    issue = _arg_value(args, "--issue-pointer")
    if agent_id:
        forward += ["--agent-id", agent_id]
    if issue:
        forward += ["--issue", issue]
    if "--no-claim" in args:
        forward += ["--no-claim"]
    return run_native_v2_session(forward, gh_json=_paged_native_v2_gh_json)


if __name__ == "__main__":
    raise SystemExit(main())
