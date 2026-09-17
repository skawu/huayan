#!/usr/bin/env python3
"""Validation tiers — risk-proportional plan selection (RB-03, Q17).

Frozen tier semantics:
- focused: exactly the packet-specified focused checks (default);
- impacted: focused + directly-impacted modules' suites, de-duplicated by id;
- full: blocked unless an explicit Owner trigger is supplied.

This module only selects a plan. It never executes tests, creates a queue, or
becomes a second validation authority.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent

TIERS = ("focused", "impacted", "full")


def _dedupe_checks(checks: list[dict[str, Any]]) -> list[dict[str, Any]]:
    """Preserve order while preventing duplicate test invocations."""
    seen: set[str] = set()
    result: list[dict[str, Any]] = []
    for check in checks:
        check_id = str(check.get("id") or "")
        if check_id and check_id in seen:
            continue
        if check_id:
            seen.add(check_id)
        result.append(check)
    return result


def plan_for_tier(
    tier: str,
    *,
    focused_plan: dict[str, Any],
    impacted_plan: dict[str, Any] | None = None,
    full_plan: dict[str, Any] | None = None,
    owner_trigger: bool = False,
) -> dict[str, Any]:
    if tier not in TIERS:
        raise ValueError(f"unknown validation tier {tier!r}")
    if tier == "focused":
        return {"tier": tier, "checks": _dedupe_checks(
            list(focused_plan.get("checks", []))
        )}
    if tier == "impacted":
        if impacted_plan is None:
            raise ValueError("impacted tier requires an impacted plan")
        return {
            "tier": tier,
            "checks": _dedupe_checks(
                list(focused_plan.get("checks", []))
                + list(impacted_plan.get("checks", []))
            ),
        }
    if not owner_trigger:
        raise ValueError(
            "full tier requires an explicit Owner trigger; "
            "focused/impacted remain the default execution tiers"
        )
    if full_plan is None:
        raise ValueError(
            "full tier requires an explicit Owner-defined integrated plan"
        )
    return {
        "tier": tier,
        "checks": _dedupe_checks(list(full_plan.get("checks", []))),
    }


def focused_suite_plan(test_files: list[str]) -> dict[str, Any]:
    """Build a focused plan whose commands run the supplied test files via pytest."""
    return {
        "checks": [
            {
                "id": f"focused:{Path(test_file).name}",
                "cmd": [sys.executable, "-m", "pytest", "-q", str(Path(test_file))],
            }
            for test_file in test_files
        ]
    }


def main(argv: list[str] | None = None) -> int:
    import argparse

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tier", choices=TIERS, default="focused")
    parser.add_argument(
        "--tests", nargs="+", required=True,
        help="focused test files relative to repo root",
    )
    parser.add_argument(
        "--owner-trigger", action="store_true",
        help="record that Owner explicitly requested full-tier planning",
    )
    parser.add_argument(
        "--impacted-tests", nargs="*",
        help="directly impacted test files for the impacted tier",
    )
    parser.add_argument(
        "--full-tests", nargs="*",
        help="explicit full-tier test files; requires --owner-trigger",
    )
    args = parser.parse_args(argv)

    try:
        plan = plan_for_tier(
            args.tier,
            focused_plan=focused_suite_plan(args.tests),
            impacted_plan=(
                focused_suite_plan(args.impacted_tests)
                if args.impacted_tests else None
            ),
            full_plan=(
                focused_suite_plan(args.full_tests)
                if args.full_tests else None
            ),
            owner_trigger=args.owner_trigger,
        )
    except ValueError as exc:
        print(json.dumps({
            "ok": False,
            "code": "VALIDATION-TIER-BLOCK",
            "tier": args.tier,
            "reason": str(exc),
        }, ensure_ascii=False))
        return 2

    print(json.dumps({
        "ok": True,
        "code": "VALIDATION-TIER0",
        "plan": plan,
    }, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
