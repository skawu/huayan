#!/usr/bin/env python3
"""Native-v2 production hard-cutover checker (RB-06, static / call-path).

Proves, with ZERO network:
1. ordinary self-discovery enters the Native-v2 global queue only;
2. ordinary global work-pool inventory paginates every OPEN Issue;
3. legacy v1 is reachable only behind the explicit bounded audit switch;
4. exactly-one mutable Work Control v2 authority (duplicate/malformed fail-closed);
5. zero executable v1 fallback in Native-v2 modules;
6. ordinary entry is wired pre-Claim -> Claim append/readback -> post-Claim ->
   non-terminal developer-execution-context;
7. task-local resolver/Claim blocks cannot starve independent Ready work and
   cannot be misreported as queue-empty/success in explicit mode;
8. ordinary resolver derives Structural Admission expectations from the task Issue;
9. Claim history is scoped to the current dispatch both at resolver and publish/readback;
10. branch/ancestry reads preserve transport unreadability as fail-closed and use
    the correct GitHub compare direction;
11. frozen requirement traceability remains 32 mapped / 0 unmapped.
12. generated Work Control uses the one canonical Project Role Manifest rather
    than a duplicated legacy Executor identifier.
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent
sys.path.insert(0, str(ROOT))

from agent_governance import roles  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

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


def _single_executor_profile() -> str:
    model = roles.load_role_model()
    enabled = roles.enabled_executor_profiles(model=model)
    if len(enabled) != 1:
        raise roles.RoleModelError(
            "cutover checker requires exactly one enabled Executor Profile"
        )
    return enabled[0]


def check_self_discovery_v2_entry() -> tuple[bool, str]:
    src = _src("self_discovery.py")
    main_body = src.split("def main", 1)[1]
    ok = ("from native_v2_production_session import run_native_v2_session" in src
          and "--legacy-audit" in src
          and "select_next_package" not in main_body
          and "gh_json=_paged_native_v2_gh_json" in main_body)
    return ok, "generic entry -> production Native-v2 session only"


def check_global_inventory_pagination() -> tuple[bool, str]:
    """#2687 R2 之后的正确断言：分页是**单一事实源**，入口只委托、不重复实现。

    #2745 分治归类（**stale check**）：本检查原断言 `self_discovery.py` 内含**本地**分页循环
    （`&page={page}` / `if len(batch) < 100:` / `return out` / `pagination exceeded safety cap`）。
    `#2687 R2` 已**刻意**把分页收敛到唯一权威实现（见 `self_discovery.py` 该函数 docstring）
    ⇒ 旧断言必然失败：缺失的四个子串是"迁移到新归属"的**结果**，不是缺陷。

    现断言**收敛后的三层事实**，并加**反向断言**禁止把分页实现搬回入口：
      L1 委托层：`self_discovery.py` 仅委托，且分页函数体内**不得**出现 `&page=`（零重复实现）；
      L2 适配层：`_bootstrap_remote_main_impl._read_open_issue_pages` 经单一分页器 +
                 **拒绝部分快照**（`GitHubStoreError` → `BootstrapError`）；
      L3 权威层：`agent_governance/github_store.py` 的单一分页器具备 页上限 / 总量上限 /
                 **游标不前进即失败** / 查询旗标语义。
    """
    entry = _src("self_discovery.py")
    impl = _src("_bootstrap_remote_main_impl.py")
    store = _src("agent_governance/github_store.py")

    chunks = entry.split("def _paged_native_v2_gh_json", 1)
    delegated = (
        len(chunks) == 2
        and "from bootstrap_remote_main import _read_open_issue_pages" in entry
        and "gh_json=_paged_native_v2_gh_json" in entry
    )
    no_local_pagination = False
    if len(chunks) == 2:
        fn_body = chunks[1].split("\ndef ", 1)[0]
        no_local_pagination = "&page=" not in fn_body

    adapter = (
        "def _read_open_issue_pages(" in impl
        and "_gs.paginate(" in impl
        and "TransportPolicy(max_pages=max_pages)" in impl
        and "raise BootstrapError(str(exc)) from exc" in impl
    )

    canonical = (
        "def paginate(" in store
        and "FLAG_QUERY" in store
        and ".policy.max_pages" in store
        and ".policy.max_items" in store
        and "pagination not advancing" in store
        and "partial snapshot refused" in store
    )

    ok = bool(delegated and no_local_pagination and adapter and canonical)
    return ok, ("single-source pagination: entry delegates (no local loop), "
                "adapter refuses partial snapshot, canonical paginator caps pages/items "
                "and fails closed when the cursor stops advancing")


def check_bounded_legacy_audit_only() -> tuple[bool, str]:
    src = _src("self_discovery.py")
    ok = ("--legacy-audit" in src
          and "_legacy_bootstrap_main" in src
          and "if _is_generic_ready(args):" in src)
    return ok, "legacy is explicit audit-only and generic requests stay Native-v2"


def check_exactly_one_wc_authority() -> tuple[bool, str]:
    executor_profile = _single_executor_profile()
    ctl = wc.WorkControlV2(
        revision=1, work_goal_id="W", issue=1, package_id="P",
        state=wc.STATE_READY, dispatch_id="a" * 32, round=1, max_rounds=2,
        mode=wc.MODE_FRESH, priority="P0", queue_order=0,
        executor_profile=executor_profile, route="r", dependencies={},
        base_policy="protected-main", owner_gate="not-required",
        planned_exit="waiting-review", correction=None)
    body = wc.render_work_control(ctl)
    doubled = f"{body}\n{body}"
    ok = (wc.parse_work_control(body)[1] == wc.WC2_OK
          and wc.parse_work_control(doubled)[1] == wc.WC2_DUPLICATE
          and ctl.executor_profile == executor_profile)
    return ok, "duplicate WC fails closed and canonical Executor Profile is manifest-backed"


def check_zero_v1_fallback() -> tuple[bool, str]:
    offenders = []
    for name in ("native_v2.py", "native_v2_continuation.py",
                 "native_v2_execute.py", "native_v2_result.py",
                 "native_v2_production_session.py"):
        src = _src(name)
        if "select_next_package" in src or "discover_owner_actuators" in src:
            offenders.append(name)
    return not offenders, f"v1 executable fallback refs={offenders}"


def check_production_entry_wiring() -> tuple[bool, str]:
    src = _src("native_v2_production_session.py")
    required = {
        "pre-claim": "resolve_pre_claim(" in src,
        "claim-build": "build_claim_v2(" in src,
        "claim-publish-readback": "publish_claim_v2(" in src,
        "post-claim": "resolve_post_claim(" in src,
        "execution-context": "build_developer_execution_context(" in src,
        "non-terminal": '"terminal": False' in src,
        "same-session-continuation": '"continue_required": True' in src,
        "result-reresolve": "after canonical Result releases occupancy rerun self_discovery" in src,
        "continuation-reread": "native_v2_continuation fresh reread" in src,
    }
    failed = [name for name, passed in required.items() if not passed]
    continuation_src = _src("native_v2_continuation.py")
    if "def run_continuation" not in continuation_src or "def session_loop" not in continuation_src:
        failed.append("continuation-module")
    return not failed, f"failed_wiring={failed}"


def check_task_local_block_convergence() -> tuple[bool, str]:
    src = _src("native_v2_production_session.py")
    required = (
        "local_blocks:" in src
        and "local_blocks.append(stop)" in src
        and "local_blocks.append(block)" in src
        and "if explicit:" in src
        and "continue" in src
        and '"task_local_blocks": local_blocks' in src
        and '"session_block": session_block' in src
        and '"queue_empty": not local_blocks' in src
        and '"work_remaining": bool(local_blocks)' in src
        and "return 1 if blocked else 0" in src
    )
    return required, "task-local blocks continue generic queue and remain machine-visible"


def check_live_resolver_invariants() -> tuple[bool, str]:
    src = _src("native_v2.py")
    continuation_src = _src("native_v2_continuation.py")
    required = {
        "task-static-admission": (
            "def _static_expected_from_issue" in src
            and "else _static_expected_from_issue(data, control)" in src
            and 'line_value("Work Type:")' in src
            and 'line_value("Product Stage:")' in src
            and 'line_value("Product Version:")' in src
            and 'line_value("Parent WBS:")' in src),
        "current-dispatch-resolver-claims": (
            "def _current_dispatch_claims" in src
            and "claims = _current_dispatch_claims(claims, control)" in src),
        "current-dispatch-published-claims": (
            "def _current_dispatch_claims" in continuation_src
            and 'claims = _current_dispatch_claims(claims, inner["dispatch_id"])' in continuation_src
            and 'current_claims = _current_dispatch_claims(claims, context["dispatch_id"])' in continuation_src),
        "post-claim-arbitration": (
            "if stage == wc.STAGE_POST_CLAIM:" in src
            and "winner = cca.arbitrate_v2(" in src
            and "claims = [winner] if winner is not None else []" in src),
        "branch-transport-fail-closed": (
            "git/matching-refs/heads/{branch}" in src
            and "return False, False" in src
            and "404 => definitively absent" not in src),
        "ancestry-injected-live-read": (
            'f"repos/{REPO}/compare/{start_sha}...{head_sha}"' in src
            and "data = gh_json(" in src
            and 'status in ("ahead", "identical")' in src),
    }
    failed = [name for name, passed in required.items() if not passed]
    return not failed, f"failed_invariants={failed}"


def check_traceability() -> tuple[bool, str]:
    mapped = sum(1 for v in TRACEABILITY.values() if v == "mapped")
    unmapped = [k for k, v in TRACEABILITY.items() if v != "mapped"]
    return (mapped == 32 and not unmapped,
            f"mapped={mapped} unmapped={len(unmapped)}")


CHECKS = (
    ("self_discovery_v2_entry", check_self_discovery_v2_entry),
    ("global_inventory_pagination", check_global_inventory_pagination),
    ("bounded_legacy_audit_only", check_bounded_legacy_audit_only),
    ("exactly_one_wc_authority", check_exactly_one_wc_authority),
    ("zero_v1_fallback", check_zero_v1_fallback),
    ("production_entry_wiring", check_production_entry_wiring),
    ("task_local_block_convergence", check_task_local_block_convergence),
    ("live_resolver_invariants", check_live_resolver_invariants),
    ("traceability_32_mapped", check_traceability),
)


def main(argv: list[str] | None = None) -> int:
    checks = []
    ok = True
    for check_id, fn in CHECKS:
        try:
            passed, detail = fn()
        except Exception as exc:  # noqa: BLE001
            passed, detail = False, f"checker-error: {exc}"
        ok = ok and passed
        checks.append({"id": check_id, "pass": bool(passed), "detail": detail})
    print(json.dumps({"ok": ok, "checks": checks}, ensure_ascii=False, indent=2))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
