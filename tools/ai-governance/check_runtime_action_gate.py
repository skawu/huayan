#!/usr/bin/env python3
"""Unified Runtime Action Gate CLI (AI-HARDEN-WORKSTATE-GATE-01, #2294 / #2297).

This is the single machine entry point that turns the documented AI norms
(root AGENTS.md + autonomous-execution.md A..E) into a pre-action ALLOW/BLOCK
decision. ``--issue`` / ``--pr`` are *selectors* only; the canonical Work State
is resolved by a WorkStateResolver (GitHub + local git), never self-reported.
Any unreadable/conflicting/ambiguous canonical fact fails closed with a stable
code (GATE144), per reviewer Round-2 finding R1.

#2297 (AI-L4-AUTHORITY-RECEIPT-01): ``--write`` routes a mutation through the
controlled writable closure ``mutate_adapter_target``. The decision is NEVER
taken from a caller-supplied receipt — the resolver re-derives canonical state
and re-evaluates the gate before any write. A hand-crafted ALLOW receipt is
useless because the mutation boundary recomputes and rejects stale/mismatched
receipt fingerprints (GATE145).

Exit codes:
  0  ALLOW  (decision.ok is True)
  1  BLOCK  (decision.ok is False)
  2  usage / unknown action
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path
from typing import Sequence

from agent_governance.runtime_gate import (
    ACTION_CREATE_BRANCH,
    ACTION_CREATE_PR,
    ACTION_DISPATCH_ROUND,
    ACTION_SCOPE_MUTATION,
    ACTION_SWITCH_WORK,
    GitHubWorkStateResolver,
    GateReceipt,
    ActionRequest,
    KNOWN_ACTIONS,
    resolve_runtime_gate,
)
from agent_governance.adapter_render import mutate_adapter_target
from agent_governance.registry import Registry


def _build_request(args: argparse.Namespace) -> ActionRequest:
    payload: dict = {}
    if args.target_branch:
        payload["target_branch"] = args.target_branch
    if args.target_work_goal:
        payload["target_work_goal"] = args.target_work_goal
    if args.proposed_scope:
        payload["proposed_scope_ids"] = frozenset(args.proposed_scope.split(","))
    if args.mutation_is_blocker:
        payload["mutation_is_blocker"] = True
    if args.mutation_causality:
        payload["mutation_causality"] = args.mutation_causality
    return ActionRequest(action=args.action, issue=args.issue, pr=args.pr, **payload)


def main(argv: Sequence[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        prog="check_runtime_action_gate",
        description="Pre-action Runtime Action Gate (fail-closed).",
    )
    parser.add_argument("--action", required=True, choices=sorted(KNOWN_ACTIONS),
                        help="action to evaluate")
    parser.add_argument("--issue", type=int, default=None,
                        help="GitHub Issue selector (canonical fact source, not self-report)")
    parser.add_argument("--pr", type=int, default=None,
                        help="GitHub PR selector (canonical fact source, not self-report)")
    parser.add_argument("--target-branch", default=None,
                        help="create-branch/switch-work target branch")
    parser.add_argument("--target-work-goal", default=None,
                        help="switch-work target Work Goal (must equal current)")
    parser.add_argument("--proposed-scope", default=None,
                        help="scope-mutation: comma-separated proposed scope ids")
    parser.add_argument("--mutation-is-blocker", action="store_true",
                        help="scope-mutation: this is a new blocker (needs causality)")
    parser.add_argument("--mutation-causality", default=None,
                        help="scope-mutation: canonical causality evidence for a new blocker")
    parser.add_argument("--check-convergence", action="store_true",
                        help="R4: also require a valid canonical Convergence Review record")
    parser.add_argument("--json", action="store_true", help="emit JSON receipt")
    # #2297: controlled writable closure — only meaningful for adapter mutations.
    parser.add_argument("--write", action="store_true",
                        help="#2297: route a mutation through mutate_adapter_target "
                             "(resolver recompute + atomic write); requires --adapter-id")
    parser.add_argument("--adapter-id", default=None, help="#2297 --write: adapter id")
    parser.add_argument("--route-id", default=None, help="#2297 --write: route id")
    parser.add_argument("--phase", default="implement", help="#2297 --write: phase")
    parser.add_argument("--changed-paths", default=None,
                        help="#2297 --write: comma-separated changed paths")
    args = parser.parse_args(argv)

    resolver = GitHubWorkStateResolver()
    ws = resolver.resolve(issue=args.issue, pr=args.pr)
    req = _build_request(args)
    # F4/#2297: every dispatched action here is a mutation / progression on the
    # work state, so the gate receipt is mandatory (the gate itself is the receipt).
    receipt: GateReceipt = resolve_runtime_gate(req, ws)
    if args.check_convergence:
        from agent_governance.runtime_gate import evaluate_convergence
        conv = evaluate_convergence(ws, ActionRequest(action=req.action))
        if not conv.ok:
            receipt = GateReceipt(action=req.action, decision=conv, work_state=ws)

    if args.write:
        if not receipt.ok:
            print(f"BLOCK [{receipt.code}] {receipt.decision.reason} (write denied)")
            return 1
        if not (args.adapter_id and args.route_id and args.changed_paths):
            print("ALLOW: controlled write authorized; pass --adapter-id/--route-id/"
                  "--changed-paths to mutate_adapter_target (mutation-boundary recompute)")
            return 0
        registry = Registry.load(Path.cwd())
        ok, msg, result = mutate_adapter_target(
            registry,
            adapter_id=args.adapter_id,
            route_id=args.route_id,
            phase=args.phase,
            changed_paths=args.changed_paths.split(","),
            resolver=resolver, req=req, gate_receipt=receipt,
        )
        if args.json:
            print(json.dumps({
                "ok": ok,
                "message": msg,
                "runtime_gate_receipt": (
                    result.runtime_gate_receipt if result is not None else None),
            }, ensure_ascii=False, indent=2))
        else:
            print(("WRITE-OK: " if ok else "WRITE-BLOCKED: ") + msg)
        return 0 if ok else 1

    if args.json:
        print(json.dumps(receipt.as_dict(), ensure_ascii=False, indent=2))
    else:
        verdict = "ALLOW" if receipt.ok else "BLOCK"
        print(f"{verdict} [{receipt.code}] {receipt.decision.reason}")
        if not receipt.ok and ws.source_errors:
            print("source_errors: " + "; ".join(ws.source_errors))

    return 0 if receipt.ok else 1


if __name__ == "__main__":
    sys.exit(main())
