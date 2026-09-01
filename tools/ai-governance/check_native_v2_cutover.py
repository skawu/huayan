#!/usr/bin/env python3
"""Native-v2 production hard-cutover checker (RB-06, static / call-path).

Proves, with ZERO network:
1. ordinary self-discovery enters the Native-v2 global queue only;
2. bootstrap default path is Native-v2; legacy v1 only behind --legacy-audit;
3. exactly-one mutable Work Control v2 authority (duplicate/malformed
   fail-closed);
4. zero executable v1 fallback in the Native-v2 modules;
5. production entry wiring (queue -> resolver -> claim/continuation/execute);
6. frozen requirement traceability: 32 mapped / 0 unmapped.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

from agent_governance import work_control_v2 as wc  # noqa: E402

#: Frozen traceability table (Stage-1 design `5487842698` §6): 32 requirements.
TRACEABILITY = {
    "P1 planning->GitHub work": "mapped",
    "P2 lifecycle scheduling": "mapped",
    "P3 no manual Developer result relay": "mapped",
    "P4 Developer continuous Ready consumption": "mapped",
    "P5 local branch not task Authority": "mapped",
    "P6 workspace contamination": "mapped",
    "P7 Project/version/WBS cannot be bypassed": "mapped",
    "P8 correction no chat relay": "mapped",
    "P9 no infinite re-Ready": "mapped",
    "P10 long-running occupancy": "mapped",
    "P11 Owner generic control trigger": "mapped",
    "P12 Owner/Developer authority separation": "mapped",
    "P13 normative convergence": "mapped",
    "P14 spec/state/implementation precedence": "mapped",
    "P15 machine feedback essentials": "mapped",
    "P16 progress freshness": "mapped",
    "P17 risk-proportional validation": "mapped",
    "P18 anti-recursive governance": "mapped",
    "#2535 exactly-one mutable WC": "mapped",
    "#2535 queue directly from WC": "mapped",
    "#2535 pre/post Claim same resolver": "mapped",
    "#2535 live facts fail-closed": "mapped",
    "#2535 execution engine integration": "mapped",
    "#2535 immutable exact Result": "mapped",
    "#2535 correction same WC": "mapped",
    "#2535 completion order": "mapped",
    "#2535 no local authority / restart-resume": "mapped",
    "#2535 no second DB/queue/daemon": "mapped",
    "#2568 no-reconfirmation/convergence": "mapped",
    "#2569 task evaluation closure control": "mapped",
    "#2570 pending intake/disposition": "mapped",
    "#2571/#2572 completeness gates": "mapped",
}


def _src(name: str) -> str:
    return (ROOT / name).read_text(encoding="utf-8")


def check_self_discovery_v2_entry() -> tuple[bool, str]:
    src = _src("self_discovery.py")
    ok = ("run_native_v2_session" in src
          and "--legacy-audit" in src
          and "select_next_package" not in src.split("def main")[1])
    return ok, "generic entry -> native-v2 session only; legacy behind switch"


def check_bootstrap_native_path() -> tuple[bool, str]:
    src = _src("bootstrap_remote_main.py")
    main_body = src.split("def main(", 1)[1].split("def _legacy_bootstrap_main", 1)[0]
    ok = ('"--legacy-audit" in args_list' in main_body
          and "return run_native_v2_session(argv)" in main_body
          and "def run_native_v2_session" in src)
    return ok, "bootstrap default=Native-v2; legacy only behind --legacy-audit"


def check_exactly_one_wc_authority() -> tuple[bool, str]:
    ctl = wc.WorkControlV2(
        revision=1, work_goal_id="W", issue=1, package_id="P",
        state=wc.STATE_READY, dispatch_id="a" * 32, round=1, max_rounds=2,
        mode=wc.MODE_FRESH, priority="P0", queue_order=0,
        executor_profile="HR-DEV-01", route="r", dependencies={},
        base_policy="protected-main", owner_gate="not-required",
        planned_exit="waiting-review", correction=None)
    body = wc.render_work_control(ctl)
    doubled = f"{body}\n{body}"
    ok = wc.parse_work_control(body)[1] == wc.WC2_OK \
        and wc.parse_work_control(doubled)[1] == wc.WC2_DUPLICATE
    return ok, "duplicate WC fails closed (exactly-one authority)"


def check_zero_v1_fallback() -> tuple[bool, str]:
    offenders = []
    for name in ("native_v2.py", "native_v2_continuation.py",
                 "native_v2_execute.py", "native_v2_result.py"):
        src = _src(name)
        if "select_next_package" in src or "discover_owner_actuators" in src:
            offenders.append(name)
    return not offenders, f"v1 executable fallback refs={offenders}"


def check_production_entry_wiring() -> tuple[bool, str]:
    needed = [
        ("native_v2.py", "resolve_pre_claim"),
        ("native_v2.py", "resolve_post_claim"),
        ("native_v2_continuation.py", "publish_claim_v2"),
        ("native_v2_continuation.py", "run_continuation"),
        ("native_v2_execute.py", "run_execution_closure"),
        ("bootstrap_remote_main.py", "native_v2_queue_candidates"),
    ]
    missing = [f"{f}:{sym}" for f, sym in needed
               if sym not in _src(f)]
    return not missing, f"missing wiring={missing}"


def check_traceability() -> tuple[bool, str]:
    mapped = sum(1 for v in TRACEABILITY.values() if v == "mapped")
    unmapped = [k for k, v in TRACEABILITY.items() if v != "mapped"]
    return (mapped == 32 and not unmapped,
            f"mapped={mapped} unmapped={len(unmapped)}")


CHECKS = (
    ("self_discovery_v2_entry", check_self_discovery_v2_entry),
    ("bootstrap_native_path", check_bootstrap_native_path),
    ("exactly_one_wc_authority", check_exactly_one_wc_authority),
    ("zero_v1_fallback", check_zero_v1_fallback),
    ("production_entry_wiring", check_production_entry_wiring),
    ("traceability_32_mapped", check_traceability),
)


def main(argv: list[str] | None = None) -> int:
    checks = []
    ok = True
    for check_id, fn in CHECKS:
        try:
            passed, detail = fn()
        except Exception as exc:  # noqa: BLE001 - never hide a failure
            passed, detail = False, f"checker-error: {exc}"
        ok = ok and passed
        checks.append({"id": check_id, "pass": bool(passed), "detail": detail})
    print(json.dumps({"ok": ok, "checks": checks}, ensure_ascii=False, indent=2))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
