#!/usr/bin/env python3
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.markdown import section_text
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text, resolve_repo_path

STOP_LABELS = {"epic", "parent", "parent-task", "needs-splitting", "blocked"}
PASS_OWNER_GATE = {"not-required", "approved", "approved-by-owner"}
STOP_OWNER_GATE = {"required", "pending", "blocked"}
CLASSIFICATIONS = {"atomic-task", "needs-splitting", "parent", "epic", "blocked"}
CLAIMABILITY = {"claimable", "not-claimable"}
NEXT_ACTIONS = {"claim", "plan-split", "await-owner", "resolve-conflict", "complete-input"}
PRECHECK_RESULTS = {"pass", "fail"}
UNRESOLVED = "unresolved"
SECTION_ALIASES = {
    "goal": ("目标", "Goal", "Target", "Problem / bug / engineering need"),
    "scope": ("允许修改范围", "Scope", "变更范围"),
    "non_scope": ("禁止修改范围", "Non-scope", "不做范围"),
    "acceptance": ("验收标准", "Acceptance criteria"),
    "dependencies": ("依赖", "Dependencies", "Depends on"),
    "stop_conditions": ("停止条件", "Stop conditions"),
}


def _value(text: str, keys: tuple[str, ...]) -> str | None:
    for line in text.splitlines():
        stripped = line.strip().lstrip("-").strip()
        for key in keys:
            for separator in (":", "："):
                prefix = f"{key}{separator}"
                if stripped.casefold().startswith(prefix.casefold()):
                    return stripped.split(separator, 1)[1].strip()
    return None


def _csv(value: str) -> set[str]:
    return {item.strip().casefold() for item in value.split(",") if item.strip()}


def _identifier(value: str | None) -> str | None:
    if value is None:
        return None
    normalized = value.strip().strip("`").strip()
    return normalized or None


def _check_registry_route_profile(
    reporter: Reporter,
    *,
    registry: Registry | None,
    route_id: str | None,
    profile_id: str | None,
    classification: str | None,
    claimability: str | None,
    next_action: str | None,
    source: str,
) -> None:
    if route_id is None or profile_id is None:
        return

    route_unresolved = route_id.casefold() == UNRESOLVED
    profile_unresolved = profile_id.casefold() == UNRESOLVED

    if route_unresolved != profile_unresolved:
        reporter.error(
            "G023",
            "Route ID and Validation profile must both be concrete Registry values or both be unresolved",
            source,
        )
        return

    if route_unresolved:
        if classification == "atomic-task" or claimability == "claimable" or next_action == "claim":
            reporter.error(
                "G022",
                "claimable or atomic implementation tasks cannot use unresolved Route/Profile",
                source,
            )
        return

    if registry is None:
        return

    routes = registry.by_id("task_routes")
    profiles = registry.by_id("validation_profiles")
    route = routes.get(route_id)
    profile = profiles.get(profile_id)

    if route is None:
        reporter.error("G019", f"unknown Registry Route ID: {route_id}", source)
    if profile is None:
        reporter.error("G020", f"unknown Registry Validation profile: {profile_id}", source)
    if route is not None and profile is not None:
        expected = route.get("validation_profile")
        if expected != profile_id:
            reporter.error(
                "G021",
                f"Route/Profile mismatch: route '{route_id}' requires profile '{expected}', got '{profile_id}'",
                source,
            )


def check_precheck_evidence(text: str, *, source: str = "<issue>") -> Reporter:
    """Validate the auditable evidence fields copied from the real semantic precheck run."""
    reporter = Reporter()

    command = _identifier(
        _value(
            text,
            (
                "machine precheck command",
                "precheck command",
                "machine precheck method",
            ),
        )
    )
    if command is None:
        reporter.error(
            "G024",
            "missing Machine precheck command/method; script name or existence alone is not execution evidence",
            source,
        )

    result_value = _identifier(
        _value(text, ("machine precheck result", "precheck result"))
    )
    result = result_value.casefold() if result_value else None
    if result not in PRECHECK_RESULTS:
        reporter.error(
            "G025",
            f"invalid or missing Machine precheck result: {result_value}",
            source,
        )

    exit_value = _identifier(
        _value(
            text,
            (
                "machine precheck exit code",
                "precheck exit code",
                "machine precheck rc",
                "precheck rc",
            ),
        )
    )
    exit_code: int | None = None
    if exit_value is None:
        reporter.error("G026", "missing Machine precheck exit code", source)
    else:
        try:
            exit_code = int(exit_value)
        except ValueError:
            reporter.error(
                "G026",
                f"Machine precheck exit code must be an integer, got: {exit_value}",
                source,
            )

    if result in PRECHECK_RESULTS and exit_code is not None:
        inconsistent = (result == "pass" and exit_code != 0) or (
            result == "fail" and exit_code == 0
        )
        if inconsistent:
            reporter.error(
                "G027",
                f"Machine precheck result/exit-code mismatch: result={result.upper()} exit_code={exit_code}",
                source,
            )

    diagnostics = _identifier(
        _value(
            text,
            (
                "machine precheck diagnostics",
                "precheck diagnostics",
                "machine precheck diagnostic",
            ),
        )
    )
    if result == "fail" and (
        diagnostics is None
        or diagnostics.casefold() in {"none", "n/a", "na", "not-applicable"}
    ):
        reporter.error(
            "G028",
            "failed Machine precheck must record stable diagnostic code(s) or a concise diagnostic summary",
            source,
        )

    return reporter


def check_text(
    text: str,
    *,
    registry: Registry | None = None,
    labels: set[str] | None = None,
    owner_gate_override: str | None = None,
    open_pr_check: str | None = None,
    source: str = "<issue>",
) -> Reporter:
    reporter = Reporter()
    labels = {item.casefold() for item in (labels or set())}
    inline_labels = _value(text, ("labels", "标签"))
    if inline_labels:
        labels |= _csv(inline_labels)
    stop = sorted(labels & STOP_LABELS)
    if stop:
        reporter.error("G001", f"stop labels found: {', '.join(stop)}", source)
    for field, aliases in SECTION_ALIASES.items():
        if not section_text(text, aliases):
            reporter.error("G002", f"missing or empty Issue section: {field}", source)
    classification = _value(text, ("classification", "判定", "atomic task gate"))
    classification = classification.split("/", 1)[0].strip().casefold() if classification else None
    if classification not in CLASSIFICATIONS:
        reporter.error("G003", f"invalid or missing Gate classification: {classification}", source)
    claimability = _value(text, ("claimability", "可领取性"))
    claimability = claimability.split("/", 1)[0].strip().casefold() if claimability else None
    if claimability not in CLAIMABILITY:
        reporter.error("G004", f"invalid or missing claimability: {claimability}", source)

    route_id = _identifier(_value(text, ("route id", "route")))
    profile_id = _identifier(_value(text, ("validation profile", "profile")))
    if route_id is None:
        reporter.error("G005", "missing Route ID", source)
    if profile_id is None:
        reporter.error("G006", "missing Validation profile", source)

    owner_gate_value = owner_gate_override or _value(text, ("owner gate",))
    owner_gate = owner_gate_value.strip().casefold() if owner_gate_value else ""
    if not owner_gate:
        reporter.error("G007", "missing Owner Gate status", source)
    elif owner_gate in STOP_OWNER_GATE:
        reporter.error("G008", f"Owner Gate requires manual action: {owner_gate}", source)
    elif owner_gate not in PASS_OWNER_GATE:
        reporter.error("G009", f"unrecognized Owner Gate status: {owner_gate}", source)
    next_action = _value(text, ("next action", "下一步"))
    next_action = next_action.split("/", 1)[0].strip().casefold() if next_action else None
    if next_action not in NEXT_ACTIONS:
        reporter.error("G010", f"invalid or missing next action: {next_action}", source)
    if classification == "atomic-task" and claimability != "claimable":
        reporter.error("G011", "atomic-task must be claimable when it enters implementation", source)
    if classification != "atomic-task" and claimability == "claimable":
        reporter.error("G012", "only atomic-task may be claimable", source)
    if claimability == "claimable" and next_action != "claim":
        reporter.error("G013", "claimable Issue must use next action 'claim'", source)
    if claimability == "not-claimable" and next_action == "claim":
        reporter.error("G014", "not-claimable Issue must not use next action 'claim'", source)

    _check_registry_route_profile(
        reporter,
        registry=registry,
        route_id=route_id,
        profile_id=profile_id,
        classification=classification,
        claimability=claimability,
        next_action=next_action,
        source=source,
    )

    if open_pr_check is None:
        reporter.info(
            "G017",
            "offline structure precheck cannot prove there is no overlapping open PR; runtime GitHub check is still required",
            source,
        )
    elif open_pr_check.casefold() not in {"clear", "none", "no-overlap"}:
        reporter.error("G018", f"open PR runtime check is not clear: {open_pr_check}", source)

    # Issue #2212: Work Closure convergence limits.
    max_rounds = _value(text, ("max rounds", "max-rounds", "max round"))
    if max_rounds is None:
        reporter.error(
            "G030",
            "missing Max Rounds; Work Closure contract requires Max Rounds 1..5",
            source,
        )
    else:
        max_rounds_norm = max_rounds.strip().strip("`").strip()
        try:
            rounds = int(max_rounds_norm)
        except ValueError:
            reporter.error(
                "G030",
                f"Max Rounds must be an integer 1..5, got: {max_rounds!r}",
                source,
            )
        else:
            if not (1 <= rounds <= 5):
                reporter.error(
                    "G030",
                    f"Max Rounds must be in integer range 1..5, got: {rounds}",
                    source,
                )
    dod_value = _value(text, ("definition of done", "dod", "完成定义"))
    if dod_value is None or not dod_value.strip():
        reporter.error(
            "G031",
            "missing or empty Definition of Done / DoD",
            source,
        )
    return reporter


def _resolve_input_file(root: Path, file_arg: str) -> tuple[Reporter | None, Path | None]:
    try:
        path = resolve_repo_path(root, file_arg)
    except ValueError as exc:
        reporter = Reporter()
        reporter.error("G015", str(exc), file_arg)
        return reporter, None
    if not path.is_file():
        reporter = Reporter()
        reporter.error("G016", "Issue body file is missing", file_arg)
        return reporter, None
    return None, path


def main() -> int:
    parser = argparse.ArgumentParser(description="Check a Huayan Issue/Preflight body")
    parser.add_argument("--file", required=True)
    parser.add_argument("--labels", default="")
    parser.add_argument("--owner-gate", default="")
    parser.add_argument("--open-pr-check")
    parser.add_argument(
        "--check-precheck-evidence",
        action="store_true",
        help="Validate only final gate-record Machine precheck evidence fields",
    )
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    root = args.repo_root.resolve()

    input_error, path = _resolve_input_file(root, args.file)
    if input_error is not None:
        input_error.emit()
        return input_error.exit_code()
    assert path is not None

    text = read_text(path)
    if args.check_precheck_evidence:
        reporter = check_precheck_evidence(text, source=args.file)
        reporter.emit()
        return reporter.exit_code()

    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter = Reporter()
        reporter.error("R001", str(exc), ".agents/registry.json")
        reporter.emit()
        return reporter.exit_code()

    reporter = check_text(
        text,
        registry=registry,
        labels=_csv(args.labels),
        owner_gate_override=args.owner_gate or None,
        open_pr_check=args.open_pr_check,
        source=args.file,
    )
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
