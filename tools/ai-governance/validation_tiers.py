#!/usr/bin/env python3
"""Validation tiers — risk-proportional plan selection (RB-03, Q17).

Frozen tier semantics:
- ``focused``: exactly the packet-specified focused checks (default);
- ``impacted``: focused + directly-impacted modules' suites;
- ``full``: forbidden without an explicit Owner trigger (RB-07 uses its own
  integrated set; broad full suites are never run per-RB).
"""
from __future__ import annotations

import sys
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parent

TIERS = ("focused", "impacted", "full")


def plan_for_tier(tier: str, *, focused_plan: dict[str, Any],
                  impacted_plan: dict[str, Any] | None = None) -> dict[str, Any]:
    if tier not in TIERS:
        raise ValueError(f"unknown validation tier {tier!r}")
    if tier == "focused":
        return focused_plan
    if tier == "impacted":
        if impacted_plan is None:
            raise ValueError("impacted tier requires an impacted plan")
        merged = {"checks": list(focused_plan.get("checks", []))
                  + list(impacted_plan.get("checks", []))}
        return merged
    raise ValueError(
        "full tier requires an explicit Owner trigger; per-RB runs are "
        "focused/impacted only")


def focused_suite_plan(test_files: list[str]) -> dict[str, Any]:
    """Build a focused plan running the given test files via unittest."""
    return {"checks": [{"id": f"focused:{Path(f).name}", "cmd": [
        sys.executable, "-m", "pytest", "-q", str(Path(f))]}
        for f in test_files]}


def main(argv: list[str] | None = None) -> int:
    import argparse
    import json
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--tier", choices=TIERS, default="focused")
    p.add_argument("--tests", nargs="+", required=True,
                   help="focused test files relative to repo root")
    args = p.parse_args(argv)
    plan = plan_for_tier(args.tier, focused_plan=focused_suite_plan(args.tests))
    print(json.dumps(plan, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
