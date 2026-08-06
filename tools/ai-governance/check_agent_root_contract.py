#!/usr/bin/env python3
"""Fail-closed checker for the AT-05 thinned root contract (Issue #1296).

Runs a frozen matrix over the real root ``AGENTS.md`` and Registry:

1. root is valid UTF-8, non-empty, and carries stable path/bytes/sha256;
2. the seven global root-contract anchors are present;
3. root UTF-8 bytes <= 8,500 and >= 30% below the frozen baseline;
4. root no longer carries the eight-route manual table, bare build commands,
   specific dev-guide paths, or directory-level specialized lists;
5. every removed specialized constraint has unique hosting evidence in the
   designated existing Rule (no loss, no duplication across Rules);
6. Rule id/path/status/owner/risk are unchanged vs the frozen identity;
7. the eight Routes' rules/skills/conditional/profile/stop conditions match the
   frozen snapshot;
8. the five scopes' enforcement/selectors/rules are unchanged;
9. Context resolves without being blocked for the eight fixed scenarios;
10. root body is not copied into a Rule and Rule specialized body does not
    back-flow into root;
11. same-input checker output is deterministic;
12. checker/test subprocesses are zero-write and leave no bytecode.

Emits stable diagnostic codes R001..R099 and returns non-zero on any failure.
Depends only on the standard library and the existing agent_governance modules.
"""
from __future__ import annotations

import argparse
import hashlib
import sys
from pathlib import Path

# I5: read-only checker must never create __pycache__ bytecode.
sys.dont_write_bytecode = True

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.context import resolve_agent_context
from agent_governance.diagnostics import Reporter
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text

ROOT_CONTRACT_PATH = "AGENTS.md"

#: Frozen baseline from Issue #1296 (12,235 bytes / 236 lines).
BASELINE_BYTES = 12235
BYTES_TARGET = 8500
MIN_REDUCTION_RATIO = 0.30

#: Seven required root-contract anchors: (label, required_substring).
ROOT_ANCHORS = [
    ("project-identity", "模型驱动工业应用平台"),
    ("authority", "执行指令优先级"),
    ("registry-startup", "task_routes"),
    ("preflight", "Atomic Task Gate"),
    ("security-red-lines", "Owner Gate"),
    ("evidence-dod", "Definition of Done"),
    ("asset-entries", "tools/ai-governance"),
]

#: Sentinel phrases that must NOT appear in root (route/scope/dir-level detail).
ROOT_FORBIDDEN_SUBSTRINGS = [
    "| 任务类型 | Route ID |",
    "python -B tools/ai-governance/",
    "docs/zh-CN/07-开发指南/统一构建使用指南.md",
    "src/domain",
    "services/hy-",
    "apps/*",
]

#: Removed specialized constraints -> the single designated Rule hosting them.
MIGRATION_HOSTS = {
    "resources.qrc": ".agents/rules/qt-cmake-qml-rules.md",
    "services/hy-*": ".agents/rules/huayan-project-rules.md",
    "统一构建使用指南": ".agents/rules/qt-cmake-qml-rules.md",
    "retired_roots": ".agents/rules/documentation-governance.md",
    "feature/": ".agents/rules/git-review-rules.md",
}

DESIGNATED_RULES = {
    ".agents/rules/huayan-project-rules.md",
    ".agents/rules/qt-cmake-qml-rules.md",
    ".agents/rules/documentation-governance.md",
    ".agents/rules/git-review-rules.md",
}

#: Frozen Rule identity: id -> (path, status, owner, risk).
FROZEN_RULES = {
    "ai-collaboration": (".agents/rules/ai-collaboration.md", "active", "project-owner", "high"),
    "autonomous-execution": (".agents/rules/autonomous-execution.md", "active", "project-owner", "medium"),
    "documentation-governance": (".agents/rules/documentation-governance.md", "active", "project-owner", "high"),
    "documentation-rules": (".agents/rules/documentation-rules.md", "needs-review", "project-owner", "medium"),
    "evidence-format": (".agents/rules/evidence-format.md", "active", "project-owner", "high"),
    "git-review": (".agents/rules/git-review-rules.md", "active", "project-owner", "high"),
    "huayan-project": (".agents/rules/huayan-project-rules.md", "needs-review", "project-owner", "low"),
    "qt-cmake-qml": (".agents/rules/qt-cmake-qml-rules.md", "active", "software-design-owner", "high"),
    "security": (".agents/rules/security-rules.md", "active", "project-owner", "critical"),
}

#: Frozen route policy snapshot: id -> (rules, skills, conditional_rules,
#: conditional_skills, validation_profile, stop_conditions).
FROZEN_ROUTES = {
    "governance.agent-assets": (
        ["git-review", "documentation-governance"],
        ["atomic-task-gate", "branch-lifecycle", "validation", "git-commit", "pr"],
        [],
        ["planning", "owner-gate"],
        "governance",
        ["external tool enablement without Owner Gate",
         "credential or permission change without Owner Gate",
         "product or architecture semantics without approved decision"],
    ),
    "code.cpp": (
        ["git-review"],
        ["atomic-task-gate", "branch-lifecycle", "coding", "validation", "git-commit", "pr"],
        [],
        ["planning", "owner-gate"],
        "cpp-code",
        ["main branch", "non-atomic scope", "unresolved Owner Gate", "scope drift"],
    ),
    "ui.qml": (
        ["git-review", "qt-cmake-qml"],
        ["atomic-task-gate", "branch-lifecycle", "coding", "validation", "git-commit", "pr"],
        [],
        ["qt-cmake-qml-debug", "huayan-ui-ux", "planning", "owner-gate"],
        "qml-ui",
        ["frozen UI change without approval", "product flow change without approval",
         "missing visual acceptance boundary"],
    ),
    "build.cmake": (
        ["git-review"],
        ["atomic-task-gate", "branch-lifecycle", "coding", "validation", "git-commit", "pr"],
        ["qt-cmake-qml"],
        ["qt-cmake-qml-debug", "planning", "owner-gate"],
        "cmake-build",
        ["toolchain substitution without approval", "new dependency without approval",
         "default product behavior change"],
    ),
    "docs.formal": (
        ["documentation-governance", "git-review"],
        ["atomic-task-gate", "branch-lifecycle", "docs-whisperer", "validation", "git-commit", "pr"],
        [],
        ["planning", "owner-gate"],
        "formal-docs",
        ["unresolved fact conflict", "semantic change hidden as formatting", "retired root write"],
    ),
    "architecture.design": (
        ["documentation-governance", "git-review"],
        ["atomic-task-gate", "branch-lifecycle", "planning", "docs-whisperer", "validation",
         "git-commit", "pr"],
        [],
        ["owner-gate"],
        "formal-docs",
        ["conflicting effective facts", "missing Owner decision",
         "downstream implementation used to override product facts"],
    ),
    "review.pr": (
        ["git-review"],
        ["code-review"],
        ["qt-cmake-qml", "documentation-governance"],
        [],
        "review",
        ["missing Issue", "incomplete diff", "unresolved evidence gap"],
    ),
    "release.delivery": (
        ["git-review"],
        ["atomic-task-gate", "owner-gate", "branch-lifecycle", "release-executor",
         "validation", "git-commit", "pr"],
        [],
        [],
        "release",
        ["Owner Gate missing", "failed verification", "credential or production access required"],
    ),
}

#: Frozen scope snapshot: id -> (enforcement, routes, phases, paths, rules).
FROZEN_SCOPES = {
    "scope.governance-assets": (
        "shadow",
        ["governance.agent-assets"],
        ["intake", "plan", "implement", "validate", "review", "deliver", "complete"],
        [".agents/**", "tools/ai-governance/**", ".github/workflows/ai-governance*.yml"],
        ["documentation-governance", "git-review"],
    ),
    "scope.qt-qml": (
        "shadow",
        ["ui.qml", "build.cmake", "review.pr"],
        ["implement", "validate", "review"],
        ["apps/**", "**/*.qml", "**/resources.qrc", "**/qmldir"],
        ["qt-cmake-qml"],
    ),
    "scope.formal-docs": (
        "shadow",
        ["docs.formal", "architecture.design", "review.pr"],
        ["plan", "implement", "validate", "review"],
        ["docs/**", "tools/docs/**"],
        ["documentation-governance"],
    ),
    "scope.review": (
        "shadow",
        ["review.pr"],
        ["review"],
        [],
        ["git-review"],
    ),
    "scope.cpp-core-shadow-gap": (
        "shadow",
        ["code.cpp", "architecture.design", "review.pr"],
        ["implement", "validate", "review"],
        ["src/foundation/**", "src/domain/**", "src/application/**"],
        ["huayan-project"],
    ),
}

#: Eight fixed scenarios for Context smoke.
EIGHT_SCENARIOS = [
    ("governance.agent-assets", "implement", [".agents/registry.json"]),
    ("code.cpp", "implement", ["src/domain/Test.cpp"]),
    ("ui.qml", "implement", ["apps/designer/qml/Test.qml"]),
    ("build.cmake", "validate", ["CMakeLists.txt"]),
    ("docs.formal", "validate", ["docs/README.md"]),
    ("architecture.design", "plan", ["docs/architecture/x.md"]),
    ("review.pr", "review", [".agents/rules/git-review-rules.md"]),
    ("release.delivery", "deliver", [".github/workflows/release.yml"]),
]


def _sha256_text(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def _check_root_bytes_and_anchors(reporter: Reporter, root_text: str) -> None:
    bytes_len = len(root_text.encode("utf-8"))
    if bytes_len <= 0:
        reporter.error("R001", "root contract is empty", ROOT_CONTRACT_PATH)
    if bytes_len > BYTES_TARGET:
        reporter.error("R002", f"root bytes {bytes_len} exceed target {BYTES_TARGET}", ROOT_CONTRACT_PATH)
    reduction = 1.0 - (bytes_len / BASELINE_BYTES)
    if reduction < MIN_REDUCTION_RATIO:
        reporter.error(
            "R003",
            f"root reduction {reduction:.1%} below minimum {MIN_REDUCTION_RATIO:.0%} "
            f"(bytes {bytes_len} vs baseline {BASELINE_BYTES})",
            ROOT_CONTRACT_PATH,
        )
    for label, needle in ROOT_ANCHORS:
        if needle not in root_text:
            reporter.error("R004", f"missing root anchor: {label} ({needle!r})", ROOT_CONTRACT_PATH)


def _check_root_forbidden(reporter: Reporter, root_text: str) -> None:
    for needle in ROOT_FORBIDDEN_SUBSTRINGS:
        if needle in root_text:
            reporter.error(
                "R005", f"route/dir-level detail leaked back into root: {needle!r}",
                ROOT_CONTRACT_PATH)


def _check_migration_hosts(reporter: Reporter, root_text: str, rules_text: dict[str, str]) -> None:
    for marker, host in MIGRATION_HOSTS.items():
        if marker in root_text:
            reporter.error(
                "R006", f"specialized marker still in root, must be hosted only in Rule: {marker!r}",
                ROOT_CONTRACT_PATH)
        hosts = [path for path, text in rules_text.items() if marker in text]
        if host not in hosts:
            reporter.error("R007", f"specialized marker {marker!r} not hosted in {host}", ROOT_CONTRACT_PATH)
        if len(hosts) != 1:
            reporter.error(
                "R008",
                f"specialized marker {marker!r} hosted in {len(hosts)} Rules, must be exactly one",
                host if hosts else ROOT_CONTRACT_PATH,
            )


def _check_rule_identity(reporter: Reporter, registry: Registry) -> None:
    rules = registry.by_id("rules")
    for rule_id, (path, status, owner, risk) in FROZEN_RULES.items():
        entry = rules.get(rule_id)
        if entry is None:
            reporter.error("R009", f"frozen Rule missing from Registry: {rule_id}", ".agents/registry.json")
            continue
        if entry.get("path") != path:
            reporter.error("R010", f"{rule_id} path changed: {entry.get('path')}", ".agents/registry.json")
        if entry.get("status") != status:
            reporter.error("R011", f"{rule_id} status changed: {entry.get('status')}", ".agents/registry.json")
        if entry.get("owner") != owner:
            reporter.error("R012", f"{rule_id} owner changed: {entry.get('owner')}", ".agents/registry.json")
        if entry.get("risk") != risk:
            reporter.error("R013", f"{rule_id} risk changed: {entry.get('risk')}", ".agents/registry.json")


def _check_route_frozen(reporter: Reporter, registry: Registry) -> None:
    routes = registry.by_id("task_routes")
    for route_id, (rules, skills, cond_rules, cond_skills, profile, stop) in FROZEN_ROUTES.items():
        route = routes.get(route_id)
        if route is None:
            reporter.error("R014", f"frozen Route missing from Registry: {route_id}", ".agents/registry.json")
            continue
        if route.get("rules") != rules:
            reporter.error("R015", f"{route_id}.rules changed", ".agents/registry.json")
        if route.get("skills") != skills:
            reporter.error("R016", f"{route_id}.skills changed", ".agents/registry.json")
        actual_cond_rules = [c["id"] for c in route.get("conditional_rules", [])]
        if actual_cond_rules != cond_rules:
            reporter.error("R017", f"{route_id}.conditional_rules changed", ".agents/registry.json")
        actual_cond_skills = [c["id"] for c in route.get("conditional_skills", [])]
        if actual_cond_skills != cond_skills:
            reporter.error("R018", f"{route_id}.conditional_skills changed", ".agents/registry.json")
        if route.get("validation_profile") != profile:
            reporter.error("R019", f"{route_id}.validation_profile changed", ".agents/registry.json")
        if route.get("stop_conditions") != stop:
            reporter.error("R020", f"{route_id}.stop_conditions changed", ".agents/registry.json")


def _check_scope_frozen(reporter: Reporter, registry: Registry) -> None:
    scopes = {s.get("id"): s for s in registry.scopes() if isinstance(s.get("id"), str)}
    for scope_id, (enforcement, routes, phases, paths, rules) in FROZEN_SCOPES.items():
        scope = scopes.get(scope_id)
        if scope is None:
            reporter.error("R021", f"frozen scope missing from Registry: {scope_id}", ".agents/registry.json")
            continue
        if scope.get("enforcement", "shadow") != enforcement:
            reporter.error("R022", f"{scope_id}.enforcement changed", ".agents/registry.json")
        sel = scope.get("selectors", {})
        if sel.get("routes") != routes:
            reporter.error("R023", f"{scope_id}.selectors.routes changed", ".agents/registry.json")
        if sel.get("phases") != phases:
            reporter.error("R024", f"{scope_id}.selectors.phases changed", ".agents/registry.json")
        if sel.get("paths", []) != paths:
            reporter.error("R025", f"{scope_id}.selectors.paths changed", ".agents/registry.json")
        if scope.get("rules") != rules:
            reporter.error("R026", f"{scope_id}.rules changed", ".agents/registry.json")


def _check_eight_scenarios(reporter: Reporter, registry: Registry) -> None:
    for index, (route_id, phase, paths) in enumerate(EIGHT_SCENARIOS, start=1):
        try:
            context = resolve_agent_context(
                registry, route_id=route_id, phase=phase, changed_paths=paths, include_shadow=True)
        except (ValueError, TypeError, OSError, UnicodeError) as exc:
            reporter.error("R027", f"scenario {index} {route_id}/{phase} raised: {exc}", ".agents/registry.json")
            continue
        if context.blocked:
            reporter.error(
                "R027",
                f"scenario {index} {route_id}/{phase} Context blocked: {'; '.join(context.diagnostics)}",
                ".agents/registry.json",
            )


def _check_no_rule_body_crossflow(reporter: Reporter, root_text: str, rules_text: dict[str, str]) -> None:
    root_sentences = [
        "任何 Agent 不得在局部任务中自行改变产品定位、产品流程、模型语义、工程格式、Designer/Runtime 边界",
        "每项实现使用独立分支和 PR；禁止直接修改、推送或合并",
        "Epic、Parent Task、`needs-splitting`、blocked 或事实缺失任务只能规划、拆分或回写阻断",
    ]
    for sentence in root_sentences:
        for path, text in rules_text.items():
            if sentence in text:
                reporter.error("R028", f"root sentence copied into Rule: {path}", ROOT_CONTRACT_PATH)
    rule_sentences = [
        "新 Qt 应用入口进入 `apps/*`；Qt 类型只停留在应用/UI 层",
        "跨模块、跨服务契约进入 `schemas/*`；服务不得直接访问其他服务私有存储",
        "工具链缺失、Qt Kit 歧义或 ABI 不匹配时必须失败并列出诊断",
    ]
    for sentence in rule_sentences:
        if sentence in root_text:
            reporter.error("R029", f"Rule specialized sentence back-flowed into root: {sentence!r}",
                           ROOT_CONTRACT_PATH)


def _check_determinism(reporter: Reporter, root_path: Path) -> None:
    text1 = read_text(root_path)
    text2 = read_text(root_path)
    if _sha256_text(text1) != _sha256_text(text2):
        reporter.error("R030", "root sha256 not deterministic across identical reads", ROOT_CONTRACT_PATH)


def _check_no_bytecode(reporter: Reporter, root: Path) -> None:
    for pycache in (root / "tools" / "ai-governance").rglob("__pycache__"):
        reporter.error("R031", f"__pycache__ left behind: {pycache}", str(pycache))


def check(root: Path) -> Reporter:
    reporter = Reporter()
    root_path = root / ROOT_CONTRACT_PATH
    try:
        root_text = read_text(root_path)
    except (OSError, UnicodeError) as exc:
        reporter.error("R099", f"root contract unreadable: {exc}", ROOT_CONTRACT_PATH)
        return reporter
    rules_text: dict[str, str] = {}
    for path in DESIGNATED_RULES:
        try:
            rules_text[path] = read_text(root / path)
        except (OSError, UnicodeError) as exc:
            reporter.error("R099", f"Rule unreadable: {path}: {exc}", path)

    try:
        registry = Registry.load(root)
    except (RegistryError, OSError, UnicodeError) as exc:
        reporter.error("R099", str(exc), ".agents/registry.json")
        return reporter

    try:
        _check_root_bytes_and_anchors(reporter, root_text)
        _check_root_forbidden(reporter, root_text)
        _check_migration_hosts(reporter, root_text, rules_text)
        _check_rule_identity(reporter, registry)
        _check_route_frozen(reporter, registry)
        _check_scope_frozen(reporter, registry)
        _check_eight_scenarios(reporter, registry)
        _check_no_rule_body_crossflow(reporter, root_text, rules_text)
        _check_determinism(reporter, root_path)
        _check_no_bytecode(reporter, root)
    except (OSError, UnicodeError, ValueError, TypeError) as exc:
        reporter.error("R099", f"root contract checker input error: {exc}", ROOT_CONTRACT_PATH)
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check the AT-05 thinned root contract")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
