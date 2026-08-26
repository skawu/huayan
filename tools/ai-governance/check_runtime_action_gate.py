#!/usr/bin/env python3
"""Runtime Action Gate checker (Issue #2294, Work Goal AI-HARDEN-WORKSTATE-GATE-01).

Single unified machine entry that turns the canonical Work State of an Atomic Task
into an ALLOW/BLOCK decision *before* a write action is dispatched.

Concept call:
  python -B tools/ai-governance/check_runtime_action_gate.py \
      --action <action> --issue <n> [--pr <n>]

where ``<action>`` is one of:
  dispatch-round, switch-work, create-branch, create-pr, scope-mutation

Deterministic output only:
  ALLOW  + machine receipt, or
  BLOCK  <stable-code> + reason + evidence pointer.

This is read-only and tool-neutral: it never writes, never compiles bytecode
(run with ``python -B``), never touches GitHub/network, and consumes the shared
``agent_governance.runtime_gate`` resolver -- it never re-implements Work State
or gate logic.
"""
from __future__ import annotations

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.runtime_gate import (
    WorkState,
    ActionRequest,
    GateReceipt,
    resolve_runtime_gate,
)

SUPPORTED_ACTIONS = (
    "dispatch-round",
    "switch-work",
    "create-branch",
    "create-pr",
    "scope-mutation",
)


def _work_state_from_args(args: argparse.Namespace) -> WorkState:
    """Build a canonical WorkState from the CLI's explicit machine facts.

    Only explicit, positional machine facts are accepted; there is no inference
    from GitHub. Missing optional facts keep the fail-closed defaults.
    """
    return WorkState(
        work_goal_id=args.work_goal,
        carrier_issue=str(args.issue),
        route_id=args.route or "",
        executor_id=args.executor or "",
        status=args.status or "active",
        rounds_used=int(args.rounds_used or 0),
        max_rounds=int(args.max_rounds or 0),
        convergence_required=bool(args.convergence_required),
        active_branch=args.active_branch or "",
        active_pr=args.active_pr or "",
        scope_fingerprint=args.scope_fingerprint or "",
    )


def _request_from_args(args: argparse.Namespace) -> ActionRequest:
    return ActionRequest(
        action=args.action,
        target_issue=str(args.issue),
        target_work_goal=args.target_work_goal or args.work_goal or "",
        target_pr=args.pr or "",
        target_branch=args.branch or "",
    )


def check(args: argparse.Namespace, reporter: Reporter) -> GateReceipt:
    """Resolve the gate and record any BLOCK as a Reporter ERROR (stable code)."""
    state = _work_state_from_args(args)
    request = _request_from_args(args)
    receipt = resolve_runtime_gate(state, request)
    if not receipt.allow:
        reporter.error(receipt.code, f"{receipt.reason} ({receipt.evidence})")
    return receipt


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Huayan Runtime Action Gate: ALLOW/BLOCK before a write action.",
    )
    parser.add_argument("--action", required=True, choices=SUPPORTED_ACTIONS,
                        help="action family to gate")
    parser.add_argument("--issue", required=True, help="carrier Issue number")
    parser.add_argument("--pr", default="", help="target PR number (for create-pr)")
    parser.add_argument("--branch", default="", help="target branch name (for create-branch)")
    parser.add_argument("--work-goal", default="", help="current Work Goal id")
    parser.add_argument("--target-work-goal", default="", help="target Work Goal (switch-work / scope-mutation)")
    parser.add_argument("--route", default="", help="current route id")
    parser.add_argument("--executor", default="", help="executor id (single-agent serialization)")
    parser.add_argument("--status", default="active",
                        help="current Work Goal status (default active)")
    parser.add_argument("--rounds-used", default="0", help="material rounds used")
    parser.add_argument("--max-rounds", default="0", help="Work Goal max rounds")
    parser.add_argument("--convergence-required", action="store_true",
                        help="set when a Convergence Review record is mandatory")
    parser.add_argument("--active-branch", default="", help="existing active branch")
    parser.add_argument("--active-pr", default="", help="existing open PR")
    parser.add_argument("--scope-fingerprint", default="", help="canonical Scope/DoD fingerprint")

    args = parser.parse_args(argv)
    reporter = Reporter()
    receipt = check(args, reporter)
    reporter.emit()
    if receipt.allow:
        print(f"RECEIPT: ALLOW action={receipt.action} code=ALLOW")
    else:
        print(f"RECEIPT: BLOCK action={receipt.action} code={receipt.code} evidence={receipt.evidence}")
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
