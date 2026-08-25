#!/usr/bin/env python3
"""Fail-closed checker for the AT-05 thinned root contract (Issue #1296).

Runs a frozen matrix over the real root ``AGENTS.md`` and Registry:

1. root is valid UTF-8, non-empty, and carries stable path/bytes/sha256;
2. the seven global root-contract anchors are present, and the GitHub bootstrap
   fallback (connector/MCP -> authenticated ``gh api``, no PAT request, no chat
   substitute, no gate relaxation) is fixed inside the startup protocol so it is
   visible before the formal Issue/PR is read (Issue #2174);
3. root UTF-8 bytes <= 8,500 and >= 30% below the frozen baseline;
4. root no longer carries the eight-route manual table, bare build commands,
   specific dev-guide paths, or directory-level specialized lists;
5. every removed specialized constraint has unique hosting evidence in the
   designated existing Rule (no loss, no duplication across Rules);
6. Rule id/path/status/owner/risk are unchanged vs the frozen identity;
7. the eight Routes' rules/skills/conditional/profile/stop conditions match the
   frozen snapshot;
8. the five scopes' enforcement/selectors/rules are unchanged;
9. Context / Projection / Adapter resolve without being blocked for the eight
   fixed scenarios, and Adapter receipt matches Projection metadata;
10. root body is not copied into a Rule and Rule specialized body does not
    back-flow into root;
11. phase_enum and every Skill's identity/lifecycle fields match the frozen
    snapshot;
12. same-input checker output is deterministic;
13. checker/test subprocesses are zero-write and leave no bytecode.

Emits stable diagnostic codes R001..R099 and returns non-zero on any failure.
Depends only on the standard library and the existing agent_governance modules.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
from pathlib import Path

# I5: read-only checker must never create __pycache__ bytecode.
sys.dont_write_bytecode = True

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.adapter_render import render_agent_adapter
from agent_governance.context import resolve_agent_context
from agent_governance.diagnostics import Reporter
from agent_governance.projection import resolve_agent_projection
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text

ROOT_CONTRACT_PATH = "AGENTS.md"
ADAPTER_ID = "opencode-huayan-projection"

#: --- Issue #2230 root directory Owner Gate (R1..R6) -----------------------
#: The repository top-level directory manifest is the single machine classification
#: fact source. These guards are fail-closed: any manifest-foreign top-level
#: directory, any non-gated addition, any legacy-exception write, any root-level
#: temp/generated directory, or a non-deterministic scan must fail.
MANIFEST_PATH = "tools/ai-governance/root-directory-manifest.json"

#: Diagnostici codes RD01..RD06 map 1:1 to the Issue #2230 contract R1..R6.
#: They use a distinct RD-prefix so they never collide with the AT-05 R001..R099
#: matrix codes that this same file also enforces.
RD_MANIFEST_MISSING = "RD01"   # R1: manifest is the unique classification source
RD_DIR_FOREIGN = "RD02"         # R2: manifest-foreign top-level dir -> hard fail
RD_ADD_NO_GATE = "RD03"         # R3: new top-level dir without explicit Owner Gate
RD_LEGACY_WRITE = "RD04"        # R4: legacy-exception gains active content
RD_ROOT_TEMP = "RD05"           # R5: temp/generated dir created at repo root
RD_NON_DETERMINISTIC = "RD06"   # R6: non-deterministic root-directory scan

#: Top-level entries that are never directories (files or VCS internals).
ROOT_NON_DIRECTORY_ENTRIES = {".git", ".gitignore", "AGENTS.md", "README.md",
                              "README_EN.md", "LICENSE", "CHANGELOG.md",
                              "SECURITY.md", "THIRD-PARTY-NOTICES.md", "CMakeLists.txt",
                              "CMakePresets.json", "build.cmd"}

#: Substrings that mark a generated/temp/cache/build directory forbidden at root.
FORBIDDEN_ROOT_DIR_SUBSTRINGS = ("tmp", "temp", "cache", "build", "generated",
                                 "scratch", ".cache", ".tmp", "tmp-dir")

#: Allowed legacy-exception statuses and the policy field that constrains writes.
LEGACY_STATUS = "legacy-exception"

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

#: Work Closure pointer that MUST exist in the thinned root contract (Issue #2212).
#: The root stays a pointer only; the detailed A~D mechanism lives in the Rule.
WORK_CLOSURE_ROOT_ANCHORS = [
    ("work-closure-term", "工作收口"),
    ("work-closure-rule-ref", ".agents/rules/autonomous-execution.md"),
    ("work-closure-rounds", "Max Rounds"),
    ("work-closure-hardstop", "DoD hard-stop"),
    ("work-closure-nomask", "回写并停止"),
]

#: Work Closure A~D mechanism markers that MUST exist in the designated Rule.
#: Issue #2212 frozen contract: Work Contract fields, the five-decision enum,
#: the two early Convergence triggers, DoD hard-stop (CLOSING -> CLOSED), the
#: Scope Drift minimal-blocker rule and the full Closure Record. Each marker is
#: required independently so that deleting or weakening any single one fails
#: closed (R051).
WORK_CLOSURE_RULE_PATH = ".agents/rules/autonomous-execution.md"
WORK_CLOSURE_RULE_ANCHORS = [
    ("closure-gate", "Work Closure Gate"),
    ("work-goal", "Work Goal"),
    ("in-scope", "In Scope"),
    ("out-of-scope", "Out of Scope"),
    ("dod-contract", "Definition of Done"),
    ("max-rounds", "Max Rounds"),
    ("rounds-cap", "不得大于 5"),
    ("exit-state", "needs-decision"),
    ("dod-hardstop", "CLOSING -> CLOSED"),
    ("no-post-dod-child", "child/correction"),
    ("scope-drift", "Scope Drift"),
    ("minimal-blocker", "最小阻断修复"),
    ("non-blocking-followup", "Follow-up"),
    ("drift-causality", "因果关系"),
    ("convergence", "Long-task Convergence Gate"),
    ("rounds-5-trigger", "5 个 material rounds"),
    ("cluster-3-trigger", "连续 3 轮"),
    ("regression-trigger", "已声明修复的问题再次出现"),
    ("material-round", "material round"),
    ("decision-enum", "continue | replan | consolidate | stop-scope-expansion | needs-decision"),
    ("self-adjust", "自行完成调整"),
    ("closure-record", "Closure Record"),
    ("record-goal", "Work Goal"),
    ("record-dod-evidence", "DoD evidence"),
    ("record-final-scope", "Final Scope"),
    ("record-rounds-used", "rounds used"),
    ("record-followups", "unresolved non-blocking follow-ups"),
    ("record-exit-state", "Exit State"),
]

#: GitHub bootstrap fallback (Issue #2174). The root startup protocol must make
#: the fallback visible *before* the formal Issue/PR is read, otherwise an Agent
#: whose connector/MCP fails on authentication cannot discover any recovery path
#: (bootstrap chicken-and-egg). Each element is required independently so that
#: deleting or weakening any single one fails closed.
#: (label, tuple-of-accepted-substrings) -- any one accepted spelling satisfies
#: the element; an empty match set is a hard failure.
GITHUB_BOOTSTRAP_FALLBACK_ELEMENTS = [
    # preferred channel is the project connector/MCP.
    ("preferred-connector", ("connector/MCP", "connector / MCP", "MCP")),
    # authenticated gh api is the mandatory second channel.
    ("gh-api-fallback", ("`gh api`", "gh api")),
    # the fallback is gated on authentication/transport/connection failure.
    ("failure-trigger", ("认证", "传输", "连接")),
    # only when *both* channels fail may an environment block be declared.
    ("both-channels-exhausted", ("两条通道都失败", "两条通道均失败", "都失败才")),
    # never ask the Owner for a PAT/Token.
    ("no-token-request", ("PAT/Token", "PAT、Token", "PAT")),
    # chat-pasted body must not replace the formal GitHub fact source.
    ("no-chat-substitute", ("聊天粘贴", "粘贴")),
    # the fallback swaps the transport only; it relaxes no gate.
    ("no-gate-relaxation", ("不放宽", "只换读写通道", "仅换读写通道")),
]

#: The fallback must live in the startup-protocol section (before the Issue is
#: read), not merely somewhere in the document.
STARTUP_SECTION_HEADING = "## 3. Registry 驱动的启动协议"
STARTUP_SECTION_NEXT = "## 4."

#: Sentinel phrases that must NOT appear in root (route/scope/dir-level detail).
ROOT_FORBIDDEN_SUBSTRINGS = [
    "| 任务类型 | Route ID |",
    "python -B tools/ai-governance/",
    "docs/zh-CN/07-开发指南/统一构建使用指南.md",
    "src/domain",
    "services/hy-",
    "apps/*",
]

#: Frozen migration-clause-group matrix. Each group covers one category of
#: specialized content that Issue #1296 requires to be uniquely hosted in a
#: designated existing Rule. key = group label, value = (designated host Rule,
#: ordered marker phrases). Every marker must be absent from root and present in
#: exactly one designated Rule (its host); other designated Rules must not carry
#: it (no duplication). Known-to-be-fixed legacy names (e.g. ``feature/``) are
#: intentionally NOT frozen here so a later legal revision is not blocked.
MIGRATION_GROUPS = {
    "project-layering-and-fact-reading": (
        ".agents/rules/huayan-project-rules.md",
        ["schemas/*", "services/hy-*"],
    ),
    "qt-qml-cmake": (
        ".agents/rules/qt-cmake-qml-rules.md",
        ["qmldir", "resources.qrc", "统一构建使用指南"],
    ),
    "documentation-governance": (
        ".agents/rules/documentation-governance.md",
        ["docs/manifest.yaml", "文档控制表", "retired_roots"],
    ),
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
        ["atomic-task-gate", "branch-lifecycle", "docs-whisperer", "validation",
         "git-commit", "pr"],
        [],
        ["owner-gate", "wbs-planner", "planning", "wbs-reviewer"],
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

#: Frozen phase_enum (Issue #1296 R4).
FROZEN_PHASE_ENUM = ["intake", "plan", "implement", "validate", "review", "deliver", "complete"]

#: Frozen Skill identity/lifecycle snapshot: id -> (path, status, category,
#: risk, owner_gate, replaced_by).
FROZEN_SKILLS = {
    "atomic-task-gate": (".agents/skills/atomic-task-gate/SKILL.md", "active", "core", "high", False, None),
    "audit": (".agents/skills/audit/SKILL.md", "manual-only", "governance", "high", False, None),
    "branch-cleanup": (".agents/skills/branch-cleanup/SKILL.md", "restricted", "governance", "high", False, None),
    "branch-lifecycle": (".agents/skills/branch-lifecycle/SKILL.md", "active", "core", "high", False, None),
    "ci-workflow-review": (".agents/skills/ci-workflow-review/SKILL.md", "redirected", "compatibility", "low", False, "code-review"),
    "code-review": (".agents/skills/code-review/SKILL.md", "active", "core", "high", False, None),
    "coding": (".agents/skills/coding/SKILL.md", "active", "core", "high", False, None),
    "context-pruning": (".agents/skills/context-pruning/SKILL.md", "manual-only", "utility", "medium", False, None),
    "debug-radar": (".agents/skills/debug-radar/SKILL.md", "manual-only", "engineering", "medium", False, None),
    "docs-migration": (".agents/skills/docs-migration/SKILL.md", "restricted", "governance", "high", False, None),
    "docs-whisperer": (".agents/skills/docs-whisperer/SKILL.md", "active", "engineering", "medium", False, None),
    "git-commit": (".agents/skills/git-commit/SKILL.md", "active", "engineering", "high", False, None),
    "huayan-ui-ux": (".agents/skills/huayan-ui-ux/SKILL.md", "active", "engineering", "medium", False, None),
    "industry-suite": (".agents/skills/industry-suite/SKILL.md", "manual-only", "engineering", "medium", False, None),
    "issue-gardener": (".agents/skills/issue-gardener/SKILL.md", "manual-only", "governance", "medium", False, None),
    "issue-splitter": (".agents/skills/issue-splitter/SKILL.md", "redirected", "compatibility", "low", False, "planning"),
    "issue-triage": (".agents/skills/issue-triage/SKILL.md", "redirected", "compatibility", "low", False, "atomic-task-gate"),
    "local-validation": (".agents/skills/local-validation/SKILL.md", "redirected", "compatibility", "low", False, "validation"),
    "owner-gate": (".agents/skills/owner-gate/SKILL.md", "active", "core", "high", False, None),
    "planning": (".agents/skills/planning/SKILL.md", "active", "core", "medium", False, None),
    "pr": (".agents/skills/pr/SKILL.md", "active", "core", "high", False, None),
    "pr-narrator": (".agents/skills/pr-narrator/SKILL.md", "manual-only", "utility", "low", False, None),
    "pr-review": (".agents/skills/pr-review/SKILL.md", "redirected", "compatibility", "low", False, "code-review"),
    "qt-cmake-qml-debug": (".agents/skills/qt-cmake-qml-debug/SKILL.md", "active", "engineering", "high", False, None),
    "release-executor": (".agents/skills/release-executor/SKILL.md", "restricted", "release", "critical", True, None),
    "repo-cartographer": (".agents/skills/repo-cartographer/SKILL.md", "manual-only", "utility", "low", False, None),
    "retrospective-bot": (".agents/skills/retrospective-bot/SKILL.md", "manual-only", "utility", "low", False, None),
    "screen-recording": (".agents/skills/screen-recording/SKILL.md", "manual-only", "evidence", "medium", False, None),
    "screenshot-capture": (".agents/skills/screenshot-capture/SKILL.md", "manual-only", "evidence", "medium", False, None),
    "security-buddy": (".agents/skills/security-buddy/SKILL.md", "redirected", "compatibility", "low", False, "code-review"),
    "spec-aligner": (".agents/skills/spec-aligner/SKILL.md", "manual-only", "governance", "high", False, None),
    "ui-ux-pro-max": (".agents/skills/ui-ux-pro-max/SKILL.md", "redirected", "compatibility", "low", False, "huayan-ui-ux"),
    "validation": (".agents/skills/validation/SKILL.md", "active", "core", "high", False, None),
}

#: Eight fixed scenarios for Context / Projection / Adapter smoke.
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


def _startup_section(root_text: str) -> str:
    """Return the startup-protocol section body, or '' when it is absent."""
    start = root_text.find(STARTUP_SECTION_HEADING)
    if start < 0:
        return ""
    end = root_text.find(STARTUP_SECTION_NEXT, start + len(STARTUP_SECTION_HEADING))
    return root_text[start:] if end < 0 else root_text[start:end]


def _check_github_bootstrap_fallback(reporter: Reporter, root_text: str) -> None:
    """Fail closed unless the GitHub bootstrap fallback is fixed in root (#2174).

    The fallback must be reachable at startup, i.e. inside the startup-protocol
    section, because an Agent that cannot read the Issue cannot rely on any
    constraint stated only inside that Issue.
    """
    section = _startup_section(root_text)
    if not section:
        reporter.error(
            "R032",
            f"startup-protocol section missing: {STARTUP_SECTION_HEADING!r}; "
            "GitHub bootstrap fallback cannot be anchored",
            ROOT_CONTRACT_PATH,
        )
        return
    for label, accepted in GITHUB_BOOTSTRAP_FALLBACK_ELEMENTS:
        if not any(needle in section for needle in accepted):
            reporter.error(
                "R033",
                f"GitHub bootstrap fallback element missing from startup protocol: "
                f"{label} (expected one of {list(accepted)!r})",
                ROOT_CONTRACT_PATH,
            )


def _check_root_forbidden(reporter: Reporter, root_text: str) -> None:
    for needle in ROOT_FORBIDDEN_SUBSTRINGS:
        if needle in root_text:
            reporter.error(
                "R005", f"route/dir-level detail leaked back into root: {needle!r}",
                ROOT_CONTRACT_PATH)


def _check_migration_groups(reporter: Reporter, root_text: str, rules_text: dict[str, str]) -> None:
    for group, (host, markers) in MIGRATION_GROUPS.items():
        for marker in markers:
            if marker in root_text:
                reporter.error(
                    "R006",
                    f"[{group}] specialized marker still in root, must be hosted only in Rule: {marker!r}",
                    ROOT_CONTRACT_PATH)
            hosts = [path for path, text in rules_text.items() if marker in text]
            if host not in hosts:
                reporter.error(
                    "R007", f"[{group}] specialized marker {marker!r} not hosted in {host}",
                    ROOT_CONTRACT_PATH)
            if len(hosts) != 1:
                reporter.error(
                    "R008",
                    f"[{group}] specialized marker {marker!r} hosted in {len(hosts)} Rules, "
                    f"must be exactly one",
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


def _check_phase_and_skills_frozen(reporter: Reporter, registry: Registry) -> None:
    if registry.data.get("phase_enum") != FROZEN_PHASE_ENUM:
        reporter.error("R032", "phase_enum changed", ".agents/registry.json")
    skills = {s.get("id"): s for s in registry.data.get("skills", []) if isinstance(s.get("id"), str)}
    for skill_id, (path, status, category, risk, owner_gate, replaced_by) in FROZEN_SKILLS.items():
        entry = skills.get(skill_id)
        if entry is None:
            reporter.error("R033", f"frozen Skill missing from Registry: {skill_id}", ".agents/registry.json")
            continue
        if entry.get("path") != path:
            reporter.error("R034", f"{skill_id}.path changed", ".agents/registry.json")
        if entry.get("status") != status:
            reporter.error("R035", f"{skill_id}.status changed", ".agents/registry.json")
        if entry.get("category") != category:
            reporter.error("R036", f"{skill_id}.category changed", ".agents/registry.json")
        if entry.get("risk") != risk:
            reporter.error("R037", f"{skill_id}.risk changed", ".agents/registry.json")
        if entry.get("owner_gate") != owner_gate:
            reporter.error("R038", f"{skill_id}.owner_gate changed", ".agents/registry.json")
        if entry.get("replaced_by") != replaced_by:
            reporter.error("R039", f"{skill_id}.replaced_by changed", ".agents/registry.json")


def _check_eight_scenarios(reporter: Reporter, registry: Registry) -> None:
    for index, (route_id, phase, paths) in enumerate(EIGHT_SCENARIOS, start=1):
        try:
            context = resolve_agent_context(
                registry, route_id=route_id, phase=phase, changed_paths=paths, include_shadow=True)
            projection = resolve_agent_projection(
                registry, route_id=route_id, phase=phase, changed_paths=paths, include_shadow=True)
            adapter = render_agent_adapter(
                registry, adapter_id=ADAPTER_ID, route_id=route_id, phase=phase,
                changed_paths=paths, include_shadow=True)
        except (ValueError, TypeError, OSError, UnicodeError) as exc:
            reporter.error("R027", f"scenario {index} {route_id}/{phase} raised: {exc}", ".agents/registry.json")
            continue
        if context.blocked:
            reporter.error(
                "R027",
                f"scenario {index} {route_id}/{phase} Context blocked: {'; '.join(context.diagnostics)}",
                ".agents/registry.json",
            )
        if projection.blocked:
            reporter.error(
                "R027",
                f"scenario {index} {route_id}/{phase} Projection blocked: "
                f"{'; '.join(projection.diagnostics)}",
                ".agents/registry.json",
            )
        if adapter.blocked:
            reporter.error(
                "R027",
                f"scenario {index} {route_id}/{phase} Adapter blocked: {'; '.join(adapter.diagnostics)}",
                ".agents/registry.json",
            )
        # Adapter receipt route/phase + payload hash/bytes must match Projection.
        receipt = adapter.receipt or {}
        if receipt.get("route") != projection.route:
            reporter.error(
                "R040", f"scenario {index} {route_id}/{phase} adapter receipt route mismatch",
                ".agents/registry.json")
        if receipt.get("phase") != projection.phase:
            reporter.error(
                "R041", f"scenario {index} {route_id}/{phase} adapter receipt phase mismatch",
                ".agents/registry.json")
        if adapter.projection_payload_hash != projection.required_payload_text_hash:
            reporter.error(
                "R042",
                f"scenario {index} {route_id}/{phase} adapter payload hash != projection metadata",
                ".agents/registry.json")
        if adapter.projection_payload_unique_bytes != projection.required_payload_unique_bytes:
            reporter.error(
                "R043",
                f"scenario {index} {route_id}/{phase} adapter payload bytes != projection metadata",
                ".agents/registry.json")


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


def _check_work_closure(reporter: Reporter, root_text: str, repo_root: Path) -> None:
    """Issue #2212: the thinned root must keep a Work Closure pointer, and the
    designated Rule must carry the A~D mechanism. Fail-closed on any missing marker."""
    for label, sub in WORK_CLOSURE_ROOT_ANCHORS:
        if sub not in root_text:
            reporter.error("R050", f"root missing Work Closure marker: {label} ({sub!r})", ROOT_CONTRACT_PATH)
    try:
        rule_text = read_text(repo_root / WORK_CLOSURE_RULE_PATH)
    except (OSError, UnicodeError) as exc:
        reporter.error("R050", f"Work Closure Rule unreadable: {WORK_CLOSURE_RULE_PATH}: {exc}",
                       WORK_CLOSURE_RULE_PATH)
        return
    for label, sub in WORK_CLOSURE_RULE_ANCHORS:
        if sub not in rule_text:
            reporter.error("R051", f"Rule missing Work Closure mechanism: {label} ({sub!r})",
                           WORK_CLOSURE_RULE_PATH)


# ---------------------------------------------------------------------------
# Issue #2230 — root directory Owner Gate (R1..R6, diagnostic codes RD01..RD06).
# The top-level directory manifest is the unique machine classification fact source.
# These guards are fail-closed: a manifest-foreign top-level directory, a non-gated
# addition, a legacy-exception write, a root-level temp/generated directory, or a
# non-deterministic scan must be reported as an ERROR. The checker only classifies
# and reports; it never auto-classifies or auto-approves a new top-level directory.
# ---------------------------------------------------------------------------

def _load_root_manifest(reporter: Reporter, root: Path) -> dict | None:
    """R1: the manifest is the unique classification fact source.

    Fails-closed if the manifest is missing, unreadable, or structurally invalid
    (missing schema_version / baseline_commit / addition_policy, or non-list
    ``directories`` / ``legacy-exceptions``).
    """
    manifest_path = root / MANIFEST_PATH
    if not manifest_path.exists():
        reporter.error(RD_MANIFEST_MISSING, "root directory manifest 缺失（根目录分类唯一事实源）", MANIFEST_PATH)
        return None
    try:
        data = json.loads(manifest_path.read_text(encoding="utf-8"))
    except (ValueError, OSError, UnicodeError) as exc:
        reporter.error(RD_MANIFEST_MISSING, f"root directory manifest 非法 JSON：{exc}", MANIFEST_PATH)
        return None
    for field in ("schema_version", "baseline_commit", "addition_policy"):
        if field not in data:
            reporter.error(RD_MANIFEST_MISSING, f"manifest 缺必需字段：{field}", MANIFEST_PATH)
    if "directories" not in data or not isinstance(data.get("directories"), list):
        reporter.error(RD_MANIFEST_MISSING, "manifest 缺必需数组字段：directories", MANIFEST_PATH)
    if reporter.error_count:
        return None
    # Every directory entry must carry name + status for the classifier.
    for entry in data.get("directories", []):
        if not isinstance(entry, dict) or "name" not in entry or "status" not in entry:
            reporter.error(RD_MANIFEST_MISSING, "manifest directories 条目缺 name/status", MANIFEST_PATH)
    if reporter.error_count:
        return None
    return data


def _classify_top_level(root: Path) -> list[str]:
    """Return the sorted list of top-level directory names present in ``root``.

    Non-directory entries (files, ``.git`` internals) are excluded. Deterministic:
    sorted, no timestamp / traversal-order dependency.
    """
    names: list[str] = []
    for entry in root.iterdir():
        if entry.name.startswith(".git") and not entry.is_dir():
            continue
        if entry.is_dir() and entry.name not in ROOT_NON_DIRECTORY_ENTRIES:
            names.append(entry.name)
    return sorted(names)


def _check_root_directory_gate(reporter: Reporter, root: Path) -> None:
    """R2..R6 root directory Owner Gate.

    R2: manifest-foreign top-level dir -> hard fail.
    R3: any addition requires explicit Owner Gate evidence (name+purpose in an
        Issue/PR + manifest entry); the checker cannot legitimize an absent entry.
    R4: legacy-exceptions must not gain active content beyond their stated policy.
    R5: no temp/generated/build directory at repo root.
    R6: determinism — a second scan yields identical classification (checked by
        stable, sorted traversal; we surface a guard if any non-deterministic
        ordering source is used, and we verify the scan is order-independent).
    """
    data = _load_root_manifest(reporter, root)
    if data is None:
        return

    entries = [d for d in data.get("directories", []) if isinstance(d, dict)]
    allowed = {d.get("name") for d in entries if d.get("status") == "allowed"}
    legacy = {d.get("name") for d in entries if d.get("status") == "legacy-exception"}

    present = _classify_top_level(root)

    for name in present:
        if name in allowed:
            continue
        if name in legacy:
            # R4: a legacy-exception directory must not newly carry active code or
            # generated content via Issue #2230. Pre-existing historical files are
            # permitted; the fail-closed guard triggers only on new-generation
            # signals (cache / temp / build artifacts) that indicate fresh writes.
            subtree = list((root / name).rglob("*"))
            for p in subtree:
                low = p.name.lower()
                if p.is_dir() and any(sub in low for sub in ("__pycache__", ".tmp", "tmp", "cache", "generated")):
                    reporter.error(RD_LEGACY_WRITE,
                                   f"legacy-exception 目录 {name} 含新生成信号 {p.name}（不得借 #2230 新承载内容）", name)
                    break
                if p.is_file() and any(low.endswith(s) for s in (".tmp", ".pyc", ".log")):
                    reporter.error(RD_LEGACY_WRITE,
                                   f"legacy-exception 目录 {name} 含新生成文件 {p.name}", name)
                    break
            continue
        # R2/R3: manifest-foreign top-level directory -> hard fail, regardless of
        # whether it has an Issue/PR. The checker never self-approves.
        reporter.error(RD_DIR_FOREIGN,
                       f"根目录出现 manifest 外的一级目录 {name}（须 Owner Gate 明确证据且同步 manifest）", name)
        reporter.error(RD_ADD_NO_GATE,
                       f"一级目录 {name} 无 Owner Gate 明确证据（name+purpose 于 Issue/PR 且 manifest 同步）", name)

    # R5: forbidden temp/generated/build directories at repo root.
    for name in present:
        low = name.lower()
        if any(sub in low for sub in FORBIDDEN_ROOT_DIR_SUBSTRINGS):
            reporter.error(RD_ROOT_TEMP, f"仓库根出现临时/生成目录 {name}", name)

    # R6: determinism — re-scan must be order-independent (stable sorted traversal).
    second = _classify_top_level(root)
    if second != present:
        reporter.error(RD_NON_DETERMINISTIC, "根目录扫描结果不确定（两次遍历不一致）", MANIFEST_PATH)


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
        _check_github_bootstrap_fallback(reporter, root_text)
        _check_root_forbidden(reporter, root_text)
        _check_migration_groups(reporter, root_text, rules_text)
        _check_rule_identity(reporter, registry)
        _check_route_frozen(reporter, registry)
        _check_scope_frozen(reporter, registry)
        _check_phase_and_skills_frozen(reporter, registry)
        _check_eight_scenarios(reporter, registry)
        _check_no_rule_body_crossflow(reporter, root_text, rules_text)
        _check_work_closure(reporter, root_text, root)
        _check_determinism(reporter, root_path)
        _check_no_bytecode(reporter, root)
        _check_root_directory_gate(reporter, root)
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
