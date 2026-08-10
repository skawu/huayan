from __future__ import annotations

from dataclasses import dataclass
import json
from pathlib import Path
from typing import Any

from .diagnostics import Diagnostic, Reporter
from .repository import normalize_path, resolve_repo_path, read_text


REGISTRY_PATH = ".agents/registry.json"
# V2.1 scoped instruction (AT-06): schema v4 adds per-route ``phase_skills`` and
# per-conditional-Skill ``phases``. The phase enum, route ids, skills/conditional
# ids and lifecycle remain frozen; only additive skill loading becomes phase-aware.
SCHEMA_VERSION = 4
REQUIRED_TOP_LEVEL = {
    "schema_version", "name", "authority", "status_values", "rules",
    "cross_cutting_rules", "skills", "memory_layers", "validation_profiles",
    "task_routes", "adapters", "external_assets", "governance_policies",
}
ENTRY_GROUPS = (
    "rules", "skills", "memory_layers", "validation_profiles", "task_routes",
    "adapters", "external_assets",
)
EXECUTABLE_SKILL_STATUSES = {"active", "restricted"}
EXECUTABLE_RULE_STATUSES = {"active"}

# V2.1 Scoped Instruction: frozen phase enum (schema v3).
PHASE_ENUM = ("intake", "plan", "implement", "validate", "review", "deliver", "complete")
# V2.1 Scoped Instruction: scope enforcement states.
ENFORCEMENT_VALUES = {"shadow", "active", "retired"}
# V2.1 Scoped Instruction: a scope may only add Rules; embedded content is forbidden.
FORBIDDEN_SCOPE_FIELDS = (
    "content", "prompt", "markdown", "override", "replace",
    "precedence_content", "exclude_rules",
)
# V2.1 Scoped Instruction: rules usable by an active scope.
SCOPE_EXECUTABLE_RULE_STATUSES = {"active"}

# ---------------------------------------------------------------------------
# AT-06 phase-aware Skill loading (schema v4).
# FROZEN_PHASE_SKILLS is the machine-frozen matrix, phase-keyed with all seven
# phase keys in fixed order, exactly matching the AT-06 spec (Issue #1298 §2).
# A route Skill is *effective* only in the phases that list it; in all other
# phases it is *deferred* (metadata-only, never read into the payload). Each
# phase's default body count must be <= 2 (the "no +4 Rule/Skill in a single
# phase" contract). This matrix is consumed by resolve_phase_skill_plan() and
# enforced by check_agent_phase_loading.py / validate_registry v4.
# NOTE: these frozen governance matrices are the machine fact for skill loading.
# Ordinary product/development tasks MUST NOT modify them. Only an explicitly
# Owner-authorized AI governance evolution may change them under control, and
# any change MUST be synchronized across Registry, checker, fingerprint and
# regression tests.
# ---------------------------------------------------------------------------
FROZEN_PHASE_SKILLS: dict[str, dict[str, tuple[str, ...]]] = {
    "governance.agent-assets": {
        "intake": ("atomic-task-gate", "branch-lifecycle"),
        "plan": (),
        "implement": (),
        "validate": ("validation",),
        "review": (),
        "deliver": ("git-commit", "pr"),
        "complete": ("branch-lifecycle",),
    },
    "code.cpp": {
        "intake": ("atomic-task-gate", "branch-lifecycle"),
        "plan": (),
        "implement": ("coding",),
        "validate": ("validation",),
        "review": (),
        "deliver": ("git-commit", "pr"),
        "complete": ("branch-lifecycle",),
    },
    "ui.qml": {
        "intake": ("atomic-task-gate", "branch-lifecycle"),
        "plan": (),
        "implement": ("coding",),
        "validate": ("validation",),
        "review": (),
        "deliver": ("git-commit", "pr"),
        "complete": ("branch-lifecycle",),
    },
    "build.cmake": {
        "intake": ("atomic-task-gate", "branch-lifecycle"),
        "plan": (),
        "implement": ("coding",),
        "validate": ("validation",),
        "review": (),
        "deliver": ("git-commit", "pr"),
        "complete": ("branch-lifecycle",),
    },
    "docs.formal": {
        "intake": ("atomic-task-gate", "branch-lifecycle"),
        "plan": (),
        "implement": ("docs-whisperer",),
        "validate": ("validation",),
        "review": (),
        "deliver": ("git-commit", "pr"),
        "complete": ("branch-lifecycle",),
    },
    "architecture.design": {
        "intake": ("atomic-task-gate", "branch-lifecycle"),
        "plan": ("docs-whisperer",),
        "implement": ("docs-whisperer",),
        "validate": ("validation",),
        "review": (),
        "deliver": ("git-commit", "pr"),
        "complete": ("branch-lifecycle",),
    },
    "review.pr": {
        "intake": (),
        "plan": (),
        "implement": (),
        "validate": (),
        "review": ("code-review",),
        "deliver": (),
        "complete": (),
    },
    "release.delivery": {
        "intake": ("atomic-task-gate", "branch-lifecycle"),
        "plan": ("owner-gate",),
        "implement": (),
        "validate": ("validation",),
        "review": (),
        "deliver": ("owner-gate", "release-executor"),
        "complete": ("git-commit", "pr"),
    },
}
# Frozen per-conditional-Skill phase windows (schema v4). ``owner-gate`` below is
# only the *non-release* conditional case; for release.delivery owner-gate is a
# required Skill driven by FROZEN_PHASE_SKILLS instead.
FROZEN_CONDITIONAL_PHASES: dict[str, tuple[str, ...]] = {
    "planning": ("plan",),
    "qt-cmake-qml-debug": ("implement", "validate"),
    "huayan-ui-ux": ("plan", "implement", "review"),
    "owner-gate": ("intake", "plan", "implement", "validate", "review", "deliver"),
    "wbs-planner": ("plan",),
    "wbs-reviewer": ("plan",),
}
# Mutually-exclusive Skill ownership: two Skills in the same frozen pair must NOT
# both be explicitly selected in one plan context. The three decomposition/review
# owners share a single ``architecture.design / plan`` context and must work in
# serial handoff, never in parallel:
#   * ``wbs-planner`` owns Product Version / Technical Baseline -> first-layer WBS
#     decomposition (creates candidate plan);
#   * ``wbs-reviewer`` owns WBS/Gate semantic quality review (independently reviews);
#   * ``planning`` owns approved WBS / Parent Task -> Atomic Task DAG.
# Selecting any two of these three in one context is an ownership conflict and
# MUST fail closed (see resolve_phase_skill_plan).
MUTUALLY_EXCLUSIVE_OWNERSHIP: frozenset[frozenset[str]] = frozenset(
    {
        frozenset({"wbs-planner", "planning"}),
        frozenset({"wbs-reviewer", "wbs-planner"}),
        frozenset({"wbs-reviewer", "planning"}),
    }
)
# Skill lifecycle that may still be loaded when declared on a route / selected.
LOADABLE_SKILL_STATUSES = EXECUTABLE_SKILL_STATUSES


class RegistryError(ValueError):
    pass


@dataclass(frozen=True)
class Registry:
    root: Path
    data: dict[str, Any]

    @classmethod
    def load(cls, root: Path, path: str = REGISTRY_PATH) -> "Registry":
        registry_path = resolve_repo_path(root, path)
        try:
            data = json.loads(read_text(registry_path))
        except FileNotFoundError as exc:
            raise RegistryError(f"registry missing: {path}") from exc
        except json.JSONDecodeError as exc:
            raise RegistryError(f"registry JSON invalid: {path}:{exc.lineno}:{exc.colno}: {exc.msg}") from exc
        if not isinstance(data, dict):
            raise RegistryError("registry root must be a JSON object")
        return cls(root=root, data=data)

    def entries(self, group: str) -> list[dict[str, Any]]:
        value = self.data.get(group, [])
        return [entry for entry in value if isinstance(entry, dict)] if isinstance(value, list) else []

    def by_id(self, group: str) -> dict[str, dict[str, Any]]:
        return {
            entry["id"]: entry for entry in self.entries(group)
            if isinstance(entry.get("id"), str) and entry.get("id")
        }

    @property
    def policies(self) -> dict[str, Any]:
        value = self.data.get("governance_policies")
        return value if isinstance(value, dict) else {}

    def deprecated_references(self) -> list[dict[str, Any]]:
        value = self.policies.get("deprecated_references", [])
        return [item for item in value if isinstance(item, dict)] if isinstance(value, list) else []

    @property
    def phase_enum(self) -> tuple[str, ...]:
        value = self.data.get("phase_enum", PHASE_ENUM)
        if isinstance(value, list) and all(isinstance(item, str) and item for item in value):
            return tuple(value)
        return PHASE_ENUM

    def scopes(self) -> list[dict[str, Any]]:
        return self.entries("instruction_scopes")

    def conflict_map(self) -> dict[str, set[str]]:
        """Return symmetric rule conflict adjacency derived from rules' conflicts_with."""
        result: dict[str, set[str]] = {}
        for rule_id, entry in self.by_id("rules").items():
            result.setdefault(rule_id, set())
            raw = entry.get("conflicts_with")
            if isinstance(raw, list):
                for target in raw:
                    if isinstance(target, str) and target:
                        result[rule_id].add(target)
        # enforce symmetry defensively (validation also enforces it)
        for left, targets in list(result.items()):
            for right in list(targets):
                if right in result:
                    result[right].add(left)
        return result


def _string_list(value: Any) -> bool:
    return isinstance(value, list) and all(isinstance(item, str) and item.strip() for item in value)


# ---------------------------------------------------------------------------
# V2.1 Scoped Instruction path-pattern semantics (path-only selectors).
# Allowed forms (case-sensitive, repo-relative POSIX):
#   - exact path, e.g. "src/foo.cpp"
#   - directory prefix, e.g. "apps/**", "src/domain/**"
#   - suffix glob, e.g. "**/*.qml"
#   - file/name glob, e.g. "**/qmldir", "**/resources.qrc"
#   - basename glob under a fixed directory, e.g. ".github/workflows/ai-governance*.yml"
#     (glob only allowed in the final path segment; matches the basename)
# Forbidden: absolute, backslash, "..", "./", empty, negation "!", env "$"/"%".
# ---------------------------------------------------------------------------
def _validate_basename_segment(segment: str) -> bool:
    if not segment or ".." in segment or "/" in segment:
        return False
    return True


def validate_path_pattern(pattern: Any, reporter: Reporter | None = None, location: str = "") -> bool:
    if not isinstance(pattern, str) or not pattern:
        if reporter is not None:
            reporter.error("S101", "path pattern must be non-empty text", location)
        return False
    if pattern.startswith("/") or (len(pattern) > 1 and pattern[1] == ":"):
        if reporter is not None:
            reporter.error("S102", f"absolute path pattern forbidden: {pattern}", location)
        return False
    if "\\" in pattern or ".." in pattern or "./" in pattern or pattern in {".", "/"}:
        if reporter is not None:
            reporter.error("S103", f"unsafe path pattern (backslash/.././): {pattern}", location)
        return False
    if "!" in pattern or "$" in pattern or "%" in pattern:
        if reporter is not None:
            reporter.error("S104", f"negation or env-var path pattern forbidden: {pattern}", location)
        return False
    if pattern.startswith("**/"):
        rest = pattern[3:]
        if not rest or "*" in rest or "?" in rest or "[" in rest:
            # only suffix glob "**/*.ext" or exact name "**/name" is allowed
            if not (rest.startswith("*.") and "*" not in rest[2:] and "?" not in rest and "[" not in rest):
                if reporter is not None:
                    reporter.error("S105", f"unsupported glob under **/: {pattern}", location)
                return False
        return True
    if pattern.endswith("/**"):
        prefix = pattern[:-3]
        if not prefix or "*" in prefix or "?" in prefix or "[" in prefix:
            if reporter is not None:
                reporter.error("S105", f"unsupported directory glob: {pattern}", location)
            return False
        return True
    if "*" in pattern or "?" in pattern or "[" in pattern:
        # basename glob under a fixed directory, e.g. dir/name*.ext
        directory, _, basename = pattern.rpartition("/")
        if not directory or not _validate_basename_segment(basename):
            if reporter is not None:
                reporter.error("S105", f"unsupported glob in exact path: {pattern}", location)
            return False
        # directory must be a fixed path without globs
        if "*" in directory or "?" in directory or "[" in directory:
            if reporter is not None:
                reporter.error("S105", f"unsupported glob in directory prefix: {pattern}", location)
            return False
    return True


def is_valid_changed_path(path: Any) -> bool:
    """Strict repo-relative POSIX changed path. Case-sensitive; no absolute path,
    backslash, ``./`` prefix, ``..`` segment, or empty value. Returns False for
    anything the resolver must fail closed on."""
    if not isinstance(path, str) or not path:
        return False
    if path.startswith("/") or (len(path) > 1 and path[1] == ":"):
        return False
    if "\\" in path or ".." in path or path.startswith("./"):
        return False
    return True


def path_pattern_matches(pattern: str, changed_path: str) -> bool:
    """Match a repo-relative POSIX changed path against an allowed path pattern.

    ``changed_path`` must already be a valid repo-relative POSIX path (callers
    must validate with :func:`is_valid_changed_path`; no silent normalization).
    """
    value = changed_path
    if pattern.endswith("/**"):
        prefix = pattern[:-3]
        return value == prefix or value.startswith(prefix + "/")
    if pattern.startswith("**/"):
        rest = pattern[3:]
        if rest.startswith("*."):
            suffix = rest[1:]
            return value.endswith(suffix)
        return value.rsplit("/", 1)[-1] == rest
    if "*" in pattern or "?" in pattern or "[" in pattern:
        # basename glob under a fixed directory: only direct children match
        from fnmatch import fnmatchcase

        directory, _, basename = pattern.rpartition("/")
        changed_dir, _, changed_basename = value.rpartition("/")
        if changed_dir != directory:
            return False
        return fnmatchcase(changed_basename, basename)
    return value == pattern


# ---------------------------------------------------------------------------
# V2.1 Scoped Instruction resolution.
# ---------------------------------------------------------------------------
@dataclass(frozen=True)
class ScopeResolution:
    matched_scope_ids: tuple[str, ...] = ()
    assembled_rule_ids: tuple[str, ...] = ()
    rule_sources: tuple[tuple[str, str], ...] = ()  # (rule_id, scope_id)
    diagnostics: tuple[str, ...] = ()
    blocked: bool = False

    def as_dict(self) -> dict[str, Any]:
        return {
            "matched_scope_ids": list(self.matched_scope_ids),
            "assembled_rule_ids": list(self.assembled_rule_ids),
            "rule_sources": [{"rule": rule, "scope": scope} for rule, scope in self.rule_sources],
            "diagnostics": list(self.diagnostics),
            "blocked": self.blocked,
        }


def _selector_matches(scope: dict[str, Any], *, route_id: str, phase: str, changed_paths: list[str]) -> bool:
    selectors = scope.get("selectors")
    if not isinstance(selectors, dict):
        return False
    provided_any = False
    routes = selectors.get("routes")
    if isinstance(routes, list):
        provided_any = True
        if route_id not in routes:
            return False
    phases = selectors.get("phases")
    if isinstance(phases, list):
        provided_any = True
        if phase not in phases:
            return False
    paths = selectors.get("paths")
    if isinstance(paths, list) and paths:
        provided_any = True
        if not any(path_pattern_matches(pattern, changed) for pattern in paths for changed in changed_paths):
            return False
    return provided_any



def resolve_instruction_scopes(
    registry: Registry,
    *,
    route_id: str,
    phase: str,
    changed_paths: list[str],
    include_shadow: bool = False,
) -> ScopeResolution:
    """Assemble additive Rule IDs from matching instruction scopes.

    Default excludes shadow scopes. ``include_shadow=True`` is only for migration
    review and AT-04 observability.

    Fail-closed on invalid runtime input: an unknown ``route_id``, unknown
    ``phase``, or any non-repo-relative POSIX ``changed_paths`` entry returns a
    blocked resolution with stable diagnostics and an empty assembly. Valid
    input then assembles rules additively; a matched active scope referencing a
    non-active Rule, or an explicit ``conflicts_with`` pair in the assembled set,
    also fails closed (never pick an ordering).
    """
    diagnostics: list[str] = []
    invalid = False
    routes = registry.by_id("task_routes")
    if route_id not in routes:
        diagnostics.append(f"unknown route_id: {route_id}")
        invalid = True
    if phase not in PHASE_ENUM:
        diagnostics.append(f"unknown phase: {phase}")
        invalid = True
    invalid_paths = [repr(p) for p in (changed_paths or []) if not is_valid_changed_path(p)]
    if invalid_paths:
        diagnostics.append(
            "invalid changed path (must be repo-relative POSIX, no backslash/absolute/./..): "
            + ", ".join(invalid_paths)
        )
        invalid = True
    if invalid:
        return ScopeResolution(diagnostics=tuple(diagnostics), blocked=True)

    changed = [p for p in (changed_paths or [])]
    matched: list[str] = []
    rule_sources: list[tuple[str, str]] = []
    for scope in registry.scopes():
        scope_id = scope.get("id")
        if not isinstance(scope_id, str) or not scope_id:
            continue
        enforcement = scope.get("enforcement", "shadow")
        if enforcement == "retired":
            continue
        if enforcement == "shadow" and not include_shadow:
            continue
        if not _selector_matches(scope, route_id=route_id, phase=phase, changed_paths=changed):
            continue
        matched.append(scope_id)
        for rule_id in scope.get("rules", []):
            if isinstance(rule_id, str) and rule_id:
                rule_sources.append((rule_id, scope_id))
                if enforcement == "active" and registry.by_id("rules").get(rule_id, {}).get("status") not in SCOPE_EXECUTABLE_RULE_STATUSES:
                    diagnostics.append(f"active scope {scope_id} references non-active Rule {rule_id}")

    # stable ordering: by first appearance in registry scope order
    seen: list[str] = []
    for rule_id, _source in rule_sources:
        if rule_id not in seen:
            seen.append(rule_id)

    blocked = False
    if diagnostics:
        blocked = True
    conflicts = registry.conflict_map()
    for i in range(len(seen)):
        for j in range(i + 1, len(seen)):
            left, right = seen[i], seen[j]
            if right in conflicts.get(left, set()):
                diagnostics.append(f"resolved Rule conflict: {left} <-> {right}")
                blocked = True
    return ScopeResolution(
        matched_scope_ids=tuple(matched),
        assembled_rule_ids=tuple(seen),
        rule_sources=tuple(rule_sources),
        diagnostics=tuple(diagnostics),
        blocked=blocked,
    )


# ---------------------------------------------------------------------------
# AT-06 phase-aware Skill plan (schema v4).
# ---------------------------------------------------------------------------
@dataclass(frozen=True)
class PhaseSkillPlan:
    """Deterministic, fail-closed phase-aware Skill loading plan for a route.

    Built by :func:`resolve_phase_skill_plan` -- the single shared entry point
    consumed by Context (v3), Projection (v2) and the AT-06 checker so the three
    cannot drift. ``blocked`` is True whenever any runtime or registry rule is
    violated; callers must then refuse to read/load any Skill asset.
    """
    route_id: str
    phase: str
    route_declared_skill_ids: tuple[str, ...] = ()
    phase_required_skill_ids: tuple[str, ...] = ()
    deferred_route_skill_ids: tuple[str, ...] = ()
    eligible_conditional_skills: tuple[tuple[str, str], ...] = ()  # (id, when)
    ineligible_conditional_skills: tuple[tuple[str, str], ...] = ()  # (id, when)
    selected_conditional_skill_ids: tuple[str, ...] = ()
    default_full_body_count: int = 0
    effective_full_body_count: int = 0
    diagnostics: tuple[str, ...] = ()
    blocked: bool = False

    def as_dict(self) -> dict[str, Any]:
        return {
            "route_id": self.route_id,
            "phase": self.phase,
            "route_declared_skill_ids": list(self.route_declared_skill_ids),
            "phase_required_skill_ids": list(self.phase_required_skill_ids),
            "deferred_route_skill_ids": list(self.deferred_route_skill_ids),
            "eligible_conditional_skills": [
                {"id": skill_id, "when": when} for skill_id, when in self.eligible_conditional_skills
            ],
            "ineligible_conditional_skills": [
                {"id": skill_id, "when": when} for skill_id, when in self.ineligible_conditional_skills
            ],
            "selected_conditional_skill_ids": list(self.selected_conditional_skill_ids),
            "default_full_body_count": self.default_full_body_count,
            "effective_full_body_count": self.effective_full_body_count,
            "diagnostics": list(self.diagnostics),
            "blocked": self.blocked,
        }


def _frozen_conditional_phases(registry: Registry, route_id: str, skill_id: str) -> tuple[str, ...]:
    """Return the frozen phase window for a conditional Skill on a route.

    For the non-release ``owner-gate`` conditional the window is the frozen
    FROZEN_CONDITIONAL_PHASES["owner-gate"]; otherwise the Skill's own frozen
    window. A conditional Skill with no frozen window defaults to empty (never
    loadable), failing closed.
    """
    if skill_id == "owner-gate":
        route = registry.by_id("task_routes").get(route_id)
        if route is not None and "owner-gate" in {s for s in route.get("skills", []) if isinstance(s, str)}:
            # release.delivery drives owner-gate as a required Skill; no window here.
            return ()
    return FROZEN_CONDITIONAL_PHASES.get(skill_id, ())


def resolve_phase_skill_plan(
    registry: Registry,
    *,
    route_id: str,
    phase: str,
    selected_conditional_skill_ids: list[str] | None = None,
) -> PhaseSkillPlan:
    """Resolve the phase-aware Skill loading plan for a route/phase (fail-closed).

    Rules enforced here (mirrored by validate_registry v4 and the AT-06 checker):
      * unknown route / unknown phase / unknown selection -> blocked
      * duplicate selection -> blocked
      * a selected Skill must be an *eligible* conditional Skill for the route AND
        have a frozen phase window containing ``phase`` -> otherwise blocked
      * a conditional Skill must not also be a required route Skill
      * required Skills outside their phase window are *deferred* (never loaded)
      * non-executable lifecycle Skills are never loaded and fail closed
      * default/effective full body count per phase must be <= 2 (frozen contract)
    """
    diagnostics: list[str] = []
    blocked = False
    routes = registry.by_id("task_routes")
    skills = registry.by_id("skills")
    route = routes.get(route_id)
    if route is None:
        return PhaseSkillPlan(route_id=route_id, phase=phase,
                              diagnostics=(f"unknown route_id: {route_id}",), blocked=True)
    if phase not in PHASE_ENUM:
        return PhaseSkillPlan(route_id=route_id, phase=phase,
                              diagnostics=(f"unknown phase: {phase}",), blocked=True)

    declared_skills = [s for s in route.get("skills", []) if isinstance(s, str)]
    declared_set = set(declared_skills)

    # --- A2: fail closed independent of any external checker. -------------------
    # 1) malformed phase plan: phase_skills must be a dict carrying all seven
    #    phases as lists of valid, duplicate-free route Skill ids.
    raw_phase_skills = route.get("phase_skills")
    if not isinstance(raw_phase_skills, dict):
        diagnostics.append(f"route has no phase_skills plan: {route_id}")
        blocked = True
        phase_plan: dict[str, tuple[str, ...]] = {}
    else:
        phase_plan = {}
        seen_in_phase: dict[str, list[str]] = {}
        for ph in PHASE_ENUM:
            window = raw_phase_skills.get(ph)
            if not isinstance(window, list):
                diagnostics.append(f"malformed phase plan: {route_id}.phase_skills[{ph}] not a list")
                blocked = True
                continue
            if any(not isinstance(item, str) or not item for item in window):
                diagnostics.append(f"malformed phase plan: {route_id}.phase_skills[{ph}] non-text skill id")
                blocked = True
                continue
            if len(window) != len(set(window)):
                diagnostics.append(f"malformed phase plan: {route_id}.phase_skills[{ph}] duplicate skill id")
                blocked = True
            phase_plan[ph] = tuple(window)
            seen_in_phase[ph] = list(window)
        if list(raw_phase_skills) != list(PHASE_ENUM):
            diagnostics.append(
                f"malformed phase plan: {route_id}.phase_skills keys not exactly {list(PHASE_ENUM)}"
            )
            blocked = True
        # phase union must equal the declared route Skills.
        union = set()
        for ph in PHASE_ENUM:
            union.update(seen_in_phase.get(ph, []))
        if union != declared_set:
            diagnostics.append(
                f"malformed phase plan: {route_id}.phase_skills union != declared skills: "
                f"missing={sorted(declared_set - union)} extra={sorted(union - declared_set)}"
            )
            blocked = True

    # 2) unknown declared Skill + 3) non-executable lifecycle, for EVERY declared
    #    route Skill (phase-effective or deferred) -> fail closed.
    for skill_id in declared_skills:
        entry = skills.get(skill_id)
        if entry is None:
            diagnostics.append(f"route references unknown Skill: {route_id}.{skill_id}")
            blocked = True
            continue
        if entry.get("status") not in LOADABLE_SKILL_STATUSES:
            diagnostics.append(f"route Skill not executable: {route_id}.{skill_id} ({entry.get('status')})")
            blocked = True

    # Invert the phase-keyed plan to a skill->phases map for resolution.
    skill_to_phases: dict[str, tuple[str, ...]] = {}
    for skill_id in declared_skills:
        skill_to_phases[skill_id] = tuple(ph for ph in PHASE_ENUM if skill_id in phase_plan.get(ph, ()))
    # Phase-effective vs deferred subset (frozen windows are the source of truth).
    phase_required = [s for s in declared_skills if phase in skill_to_phases.get(s, ())]
    deferred = [s for s in declared_skills if s not in phase_required]

    cond_raw = route.get("conditional_skills", [])
    cond_list = [c for c in cond_raw if isinstance(c, dict)]
    eligible: list[tuple[str, str]] = []
    ineligible: list[tuple[str, str]] = []
    for cond in cond_list:
        skill_id = cond.get("id")
        when = cond.get("when")
        if not isinstance(skill_id, str) or not skill_id or not isinstance(when, str) or not when:
            diagnostics.append(f"malformed conditional Skill on {route_id}")
            blocked = True
            continue
        if skill_id in declared_set:
            diagnostics.append(f"conditional Skill also required on route: {route_id}.{skill_id}")
            blocked = True
            continue
        entry = skills.get(skill_id)
        if entry is None or entry.get("status") not in LOADABLE_SKILL_STATUSES:
            diagnostics.append(f"conditional Skill unknown or non-executable: {route_id}.{skill_id}")
            blocked = True
            continue
        # A2: validate the declared conditional phases (illegal -> fail closed).
        declared_phases = cond.get("phases")
        expected_phases = _frozen_conditional_phases(registry, route_id, skill_id)
        if not isinstance(declared_phases, list) or not declared_phases:
            diagnostics.append(f"conditional Skill missing/invalid phases: {route_id}.{skill_id}")
            blocked = True
            declared_phases_list: list[str] = []
        else:
            declared_phases_list = [p for p in declared_phases if isinstance(p, str)]
            if any(not isinstance(p, str) or not p for p in declared_phases):
                diagnostics.append(f"conditional Skill phases non-text: {route_id}.{skill_id}")
                blocked = True
            if len(declared_phases) != len(set(declared_phases_list)):
                diagnostics.append(f"conditional Skill phases duplicate: {route_id}.{skill_id}")
                blocked = True
            if any(p not in PHASE_ENUM for p in declared_phases_list):
                diagnostics.append(f"conditional Skill phases unknown phase: {route_id}.{skill_id}")
                blocked = True
            if tuple(declared_phases_list) != expected_phases:
                diagnostics.append(
                    f"conditional Skill phases != frozen window: {route_id}.{skill_id} "
                    f"{declared_phases_list} != {list(expected_phases)}"
                )
                blocked = True
        window = expected_phases
        if phase in window:
            eligible.append((skill_id, when))
        else:
            ineligible.append((skill_id, when))

    selections = [s for s in (selected_conditional_skill_ids or []) if isinstance(s, str) and s]
    if len(selections) != len(set(selections)):
        diagnostics.append(f"duplicate conditional Skill selection: {selections}")
        blocked = True
    eligible_ids = [skill_id for skill_id, _when in eligible]
    selected: list[str] = []
    for sel in selections:
        if sel not in eligible_ids:
            diagnostics.append(
                f"selected conditional Skill not eligible in phase '{phase}': {route_id}.{sel}"
            )
            blocked = True
        elif sel not in selected:
            selected.append(sel)

    # Mutually-exclusive ownership (wbs-planner vs planning): selecting both in one
    # plan context is an ownership conflict and MUST fail closed. This is an explicit
    # conflict declaration, not an implicit "disable one when the other is chosen".
    selected_set = set(selected)
    for pair in MUTUALLY_EXCLUSIVE_OWNERSHIP:
        both = sorted(pair & selected_set)
        if len(both) == 2:
            diagnostics.append(
                f"conflicting Skill ownership selected together: {route_id}/{phase}: "
                f"{both[0]} and {both[1]} are mutually exclusive"
            )
            blocked = True

    default_full_body_count = len(phase_required)
    effective_full_body_count = default_full_body_count + len(selected)
    # Frozen contract (Issue #1298 §4): default (unselected) full body count must
    # be <= 2. Explicitly selected conditional Skills MAY raise the effective
    # count above 2, but that must stay explicit and observable.
    if default_full_body_count > 2:
        diagnostics.append(
            f"phase '{phase}' default full body count {default_full_body_count} exceeds frozen limit 2"
        )
        blocked = True

    return PhaseSkillPlan(
        route_id=route_id,
        phase=phase,
        route_declared_skill_ids=tuple(declared_skills),
        phase_required_skill_ids=tuple(phase_required),
        deferred_route_skill_ids=tuple(deferred),
        eligible_conditional_skills=tuple(eligible),
        ineligible_conditional_skills=tuple(ineligible),
        selected_conditional_skill_ids=tuple(selected),
        default_full_body_count=default_full_body_count,
        effective_full_body_count=effective_full_body_count,
        diagnostics=tuple(diagnostics),
        blocked=blocked,
    )


def _check_entries(reporter: Reporter, registry: Registry, group: str, status_set: set[str]) -> dict[str, dict[str, Any]]:
    raw = registry.data.get(group)
    if not isinstance(raw, list):
        reporter.error("R011", f"{group} must be a list", REGISTRY_PATH)
        return {}
    result: dict[str, dict[str, Any]] = {}
    paths: set[str] = set()
    for index, entry in enumerate(raw):
        location = f"{REGISTRY_PATH}#{group}[{index}]"
        if not isinstance(entry, dict):
            reporter.error("R012", f"{group} entry must be an object", location)
            continue
        asset_id = entry.get("id")
        if not isinstance(asset_id, str) or not asset_id.strip():
            reporter.error("R005", "entry id must be non-empty text", location)
            continue
        if asset_id in result:
            reporter.error("R006", f"duplicate {group} id: {asset_id}", location)
        result[asset_id] = entry
        if group not in {"validation_profiles", "task_routes"}:
            path_value = entry.get("path")
            if not isinstance(path_value, str) or not path_value.strip():
                reporter.error("R007", "entry path must be non-empty text", location)
            else:
                normalized = normalize_path(path_value)
                if normalized in paths:
                    reporter.error("R008", f"duplicate {group} path: {normalized}", location)
                paths.add(normalized)
                try:
                    resolved = resolve_repo_path(registry.root, path_value)
                except ValueError as exc:
                    reporter.error("R014", str(exc), path_value)
                else:
                    optional_adapter = group == "adapters" and entry.get("required") is False
                    if not resolved.exists() and not optional_adapter:
                        reporter.error("R015", "registered path does not exist", path_value)
                    elif resolved.is_file():
                        try:
                            if not read_text(resolved).strip():
                                reporter.error("R016", "registered file is empty", path_value)
                        except (OSError, UnicodeError) as exc:
                            reporter.error("R017", f"registered file unreadable: {exc}", path_value)
            if entry.get("status") not in status_set:
                reporter.error("R013", f"unknown lifecycle status: {entry.get('status')}", location)
    return result


# ---------------------------------------------------------------------------
# Shared scope / conflict validation (V2.1).
# Both the core validate_registry (R-codes) and the dedicated
# check_agent_instruction_scopes.py (S-codes) consume the SAME collectors so
# their diagnostics cannot drift. Each issue is a (category, message, location)
# triple; the emitting layer maps category -> its own diagnostic code.
# ---------------------------------------------------------------------------
#: category -> core validate_registry code
SCOPE_CATEGORY_RCODES = {
    "missing-key": "R060",
    "not-list": "R061",
    "entry-not-object": "R062",
    "missing-id": "R063",
    "duplicate-id": "R064",
    "id-prefix": "R065",
    "invalid-enforcement": "R066",
    "forbidden-field": "R067",
    "selectors-missing-empty": "R068",
    "routes-invalid": "R069",
    "route-non-text": "R069",
    "unknown-route": "R070",
    "phases-invalid": "R071",
    "phase-non-text": "R071",
    "unknown-phase": "R072",
    "paths-invalid": "R073",
    "path-non-text": "R073",
    "bad-path-pattern": "R073",
    "no-selector-category": "R074",
    "rules-not-list-empty": "R075",
    "rules-non-text": "R075",
    "duplicate-rule": "R076",
    "unknown-rule": "R077",
    "active-non-active-rule": "R078",
}
#: category -> dedicated checker code
SCOPE_CATEGORY_SCODES = {
    "missing-key": "S001",
    "not-list": "S001",
    "entry-not-object": "S002",
    "missing-id": "S003",
    "duplicate-id": "S004",
    "id-prefix": "S005",
    "invalid-enforcement": "S006",
    "forbidden-field": "S007",
    "selectors-missing-empty": "S008",
    "routes-invalid": "S009",
    "route-non-text": "S009",
    "unknown-route": "S010",
    "phases-invalid": "S011",
    "phase-non-text": "S011",
    "unknown-phase": "S012",
    "paths-invalid": "S013",
    "path-non-text": "S013",
    "bad-path-pattern": "S105",
    "no-selector-category": "S014",
    "rules-not-list-empty": "S015",
    "rules-non-text": "S015",
    "duplicate-rule": "S016",
    "unknown-rule": "S017",
    "active-non-active-rule": "S018",
}
#: category -> core conflict code
CONFLICT_CATEGORY_RCODES = {
    "not-list": "R077",
    "non-text": "R078",
    "duplicate": "R078",
    "self": "R079",
    "unknown": "R080",
    "not-symmetric": "R081",
}
#: category -> checker conflict code
CONFLICT_CATEGORY_SCODES = {
    "not-list": "S021",
    "non-text": "S023",
    "duplicate": "S023",
    "self": "S022",
    "unknown": "S023",
    "not-symmetric": "S024",
}


def _collect_scope_issues(scope: dict[str, Any], registry: Registry, location: str) -> list[tuple[str, str]]:
    """Per-scope validation issues shared by core + checker. Returns (category, message)."""
    issues: list[tuple[str, str]] = []
    rules = registry.by_id("rules")
    routes = registry.by_id("task_routes")
    scope_id = scope.get("id")
    if not isinstance(scope_id, str) or not scope_id.strip():
        # id handled by the outer collector (duplicate-id / missing-id / prefix).
        return issues
    enforcement = scope.get("enforcement", "shadow")
    if enforcement not in ENFORCEMENT_VALUES:
        issues.append(("invalid-enforcement", f"invalid enforcement value: {enforcement}"))
    for forbidden in FORBIDDEN_SCOPE_FIELDS:
        if forbidden in scope:
            issues.append(("forbidden-field", f"forbidden field: {scope_id}.{forbidden}"))
    selectors = scope.get("selectors")
    if not isinstance(selectors, dict) or not selectors:
        issues.append(("selectors-missing-empty", f"scope selectors missing or empty: {scope_id}"))
        return issues
    provided = 0
    route_values = selectors.get("routes")
    if route_values is not None:
        if not isinstance(route_values, list) or not route_values:
            issues.append(("routes-invalid", f"scope routes must be a non-empty list: {scope_id}"))
        else:
            provided += 1
            for value in route_values:
                if not isinstance(value, str) or not value.strip():
                    issues.append(("route-non-text", f"scope route id must be non-empty text: {scope_id}"))
                elif value not in routes:
                    issues.append(("unknown-route", f"scope references unknown route: {scope_id}.{value}"))
    phase_values = selectors.get("phases")
    if phase_values is not None:
        if not isinstance(phase_values, list) or not phase_values:
            issues.append(("phases-invalid", f"scope phases must be a non-empty list: {scope_id}"))
        else:
            provided += 1
            for value in phase_values:
                if not isinstance(value, str) or not value.strip():
                    issues.append(("phase-non-text", f"scope phase id must be non-empty text: {scope_id}"))
                elif value not in PHASE_ENUM:
                    issues.append(("unknown-phase", f"scope references unknown phase: {scope_id}.{value}"))
    path_values = selectors.get("paths")
    if path_values is not None:
        if not isinstance(path_values, list):
            issues.append(("paths-invalid", f"scope paths must be a list: {scope_id}"))
        elif path_values:
            provided += 1
            for value in path_values:
                if not isinstance(value, str) or not value:
                    issues.append(("path-non-text", f"scope path pattern must be non-empty text: {scope_id}"))
                elif not validate_path_pattern(value):
                    issues.append(("bad-path-pattern", f"unsafe path pattern: {scope_id}.{value}"))
    if provided == 0:
        issues.append(("no-selector-category", f"scope must provide at least one selector category: {scope_id}"))
    referenced = scope.get("rules")
    if not isinstance(referenced, list) or not referenced:
        # retired scope may keep selectors/rules (or omit rules) as audit facts.
        if enforcement != "retired":
            issues.append(("rules-not-list-empty", f"scope rules must be a non-empty list: {scope_id}"))
    else:
        if any(not isinstance(item, str) or not item.strip() for item in referenced):
            issues.append(("rules-non-text", f"scope rules must be non-empty text ids: {scope_id}"))
        rule_ids = [item for item in referenced if isinstance(item, str) and item.strip()]
        if len(rule_ids) != len(set(rule_ids)):
            issues.append(("duplicate-rule", f"scope has duplicate rule ids: {scope_id}"))
        for rule_id in rule_ids:
            entry = rules.get(rule_id)
            if entry is None:
                issues.append(("unknown-rule", f"scope references unknown Rule: {scope_id}.{rule_id}"))
            elif enforcement == "active" and entry.get("status") not in SCOPE_EXECUTABLE_RULE_STATUSES:
                issues.append(("active-non-active-rule", f"active scope references non-active Rule: {scope_id}.{rule_id}"))
    return issues


def collect_scope_validation(registry: Registry) -> list[tuple[str, str, str]]:
    """All instruction_scopes issues as (category, message, location).

    Single source of truth consumed by core validate_registry and the dedicated
    checker so both entry points cannot drift.
    """
    issues: list[tuple[str, str, str]] = []
    raw = registry.data.get("instruction_scopes")
    if raw is None:
        issues.append(("missing-key", "instruction_scopes is missing", REGISTRY_PATH))
        return issues
    if not isinstance(raw, list):
        issues.append(("not-list", "instruction_scopes must be a list", REGISTRY_PATH))
        return issues
    seen: set[str] = set()
    for index, scope in enumerate(raw):
        location = f"{REGISTRY_PATH}#instruction_scopes[{index}]"
        if not isinstance(scope, dict):
            issues.append(("entry-not-object", "instruction_scopes entry must be an object", location))
            continue
        scope_id = scope.get("id")
        if not isinstance(scope_id, str) or not scope_id.strip():
            issues.append(("missing-id", "scope id must be non-empty text", location))
        else:
            if scope_id in seen:
                issues.append(("duplicate-id", f"duplicate scope id: {scope_id}", location))
            seen.add(scope_id)
            if not scope_id.startswith("scope."):
                issues.append(("id-prefix", f"scope id must start with 'scope.': {scope_id}", location))
        for category, message in _collect_scope_issues(scope, registry, location):
            issues.append((category, message, location))
    return issues


def collect_conflict_validation(registry: Registry) -> list[tuple[str, str, str]]:
    """All Rule conflicts_with issues as (category, message, location); shared."""
    issues: list[tuple[str, str, str]] = []
    rules = registry.by_id("rules")
    for rule_id, entry in rules.items():
        raw = entry.get("conflicts_with")
        if raw is None:
            continue
        if not isinstance(raw, list):
            issues.append(("not-list", f"conflicts_with must be a list: {rule_id}", REGISTRY_PATH))
            continue
        if any(not isinstance(item, str) or not item.strip() for item in raw):
            issues.append(("non-text", f"conflicts_with must be non-empty text ids: {rule_id}", REGISTRY_PATH))
        targets = [item for item in raw if isinstance(item, str) and item.strip()]
        if len(targets) != len(set(targets)):
            issues.append(("duplicate", f"conflicts_with has duplicates: {rule_id}", REGISTRY_PATH))
        if rule_id in targets:
            issues.append(("self", f"Rule conflicts with itself: {rule_id}", REGISTRY_PATH))
        for target in targets:
            if target not in rules:
                issues.append(("unknown", f"conflicts_with target unknown: {rule_id} -> {target}", REGISTRY_PATH))
        for target in targets:
            other = rules.get(target, {}).get("conflicts_with")
            if not isinstance(other, list) or rule_id not in other:
                issues.append(("not-symmetric", f"conflicts_with not symmetric: {rule_id} <-> {target}", REGISTRY_PATH))
    return issues


def _check_phase_skill_matrix(reporter: Reporter, registry: Registry) -> None:
    """AT-06 (schema v4) validation of per-route phase_skills and conditional phases.

    Enforces the frozen matrix contract so Context/Projection cannot drift:
      * route phase_skills must exactly match FROZEN_PHASE_SKILLS for that route
      * every route Skill must have a (possibly empty) frozen phase window
      * every phase window must only contain valid phases and no duplicates
      * each phase default full body count (phase_skills length) must be <= 2
      * conditional Skill phases must exactly match FROZEN_CONDITIONAL_PHASES
      * a conditional Skill must not also be a required route Skill
    """
    routes = registry.by_id("task_routes")
    skills = registry.by_id("skills")
    for route_id, route in routes.items():
        phase_skills = route.get("phase_skills")
        if not isinstance(phase_skills, dict):
            reporter.error("R090", f"{route_id}.phase_skills must be an object", REGISTRY_PATH)
            continue
        declared_skills = [s for s in route.get("skills", []) if isinstance(s, str)]
        declared_set = set(declared_skills)
        # Frozen contract: all seven phase keys present in fixed enum order.
        if list(phase_skills) != list(PHASE_ENUM):
            reporter.error(
                "R091",
                f"{route_id}.phase_skills keys must be exactly the seven frozen phases "
                f"in order: {list(phase_skills)}",
                REGISTRY_PATH,
            )
        # phase union must equal the route's required skills set.
        union: set[str] = set()
        for phase in PHASE_ENUM:
            window = phase_skills.get(phase)
            if not isinstance(window, list):
                reporter.error("R092", f"{route_id}.phase_skills[{phase}] must be a skill list", REGISTRY_PATH)
                continue
            if any(not isinstance(s, str) or not s for s in window):
                reporter.error("R092", f"{route_id}.phase_skills[{phase}] has non-text skill id", REGISTRY_PATH)
            if len(window) != len(set(window)):
                reporter.error("R093", f"{route_id}.phase_skills[{phase}] has duplicate skills", REGISTRY_PATH)
            for skill_id in window:
                if isinstance(skill_id, str) and skill_id:
                    union.add(skill_id)
                    if skill_id not in skills:
                        reporter.error("R094", f"{route_id}.phase_skills references unknown Skill: {skill_id}", REGISTRY_PATH)
            if len(window) > 2:
                reporter.error(
                    "R095", f"{route_id} phase '{phase}' default body count {len(window)} exceeds 2", REGISTRY_PATH
                )
        if union != declared_set:
            reporter.error(
                "R096",
                f"{route_id}.phase_skills union must exactly match required skills: "
                f"missing={sorted(declared_set - union)} extra={sorted(union - declared_set)}",
                REGISTRY_PATH,
            )
        frozen = FROZEN_PHASE_SKILLS.get(route_id, {})
        for phase in PHASE_ENUM:
            if tuple(phase_skills.get(phase, [])) != frozen.get(phase, ()):
                reporter.error(
                    "R097",
                    f"{route_id}.phase_skills[{phase}] deviates from frozen matrix: "
                    f"{phase_skills.get(phase)} != {list(frozen.get(phase, ()))}",
                    REGISTRY_PATH,
                )
        for cond in route.get("conditional_skills", []):
            if not isinstance(cond, dict):
                continue
            skill_id = cond.get("id")
            if not isinstance(skill_id, str) or not skill_id:
                continue
            if skill_id in declared_set:
                reporter.error(
                    "R101", f"conditional Skill also required on route: {route_id}.{skill_id}", REGISTRY_PATH
                )
            phases = cond.get("phases")
            if not isinstance(phases, list) or not all(isinstance(p, str) and p for p in phases):
                reporter.error("R098", f"{route_id}.{skill_id}.phases must be a phase list", REGISTRY_PATH)
                continue
            if any(p not in PHASE_ENUM for p in phases):
                reporter.error("R099", f"{route_id}.{skill_id}.phases has unknown phase", REGISTRY_PATH)
            if skill_id == "owner-gate" and "owner-gate" in declared_set:
                # release.delivery drives owner-gate as required; phases list must be empty.
                expected: tuple[str, ...] = ()
            else:
                expected = FROZEN_CONDITIONAL_PHASES.get(skill_id, ())
            if tuple(phases) != expected:
                reporter.error(
                    "R100",
                    f"{route_id}.{skill_id}.phases deviates from frozen window: "
                    f"{phases} != {list(expected)}",
                    REGISTRY_PATH,
                )


def _check_instruction_scopes(reporter: Reporter, registry: Registry) -> None:
    for category, message, location in collect_scope_validation(registry):
        reporter.error(SCOPE_CATEGORY_RCODES.get(category, "R088"), message, location)


def _check_conflicts(reporter: Reporter, registry: Registry) -> None:
    for category, message, location in collect_conflict_validation(registry):
        reporter.error(CONFLICT_CATEGORY_RCODES.get(category, "R088"), message, location)


def validate_registry(registry: Registry) -> tuple[Diagnostic, ...]:
    reporter = Reporter()
    data = registry.data
    for key in sorted(REQUIRED_TOP_LEVEL - set(data)):
        reporter.error("R003", f"missing top-level key: {key}", REGISTRY_PATH)
    if data.get("schema_version") != SCHEMA_VERSION:
        reporter.error("R004", f"schema_version must be {SCHEMA_VERSION}", REGISTRY_PATH)
    if data.get("phase_enum") != list(PHASE_ENUM):
        reporter.error("R055", "phase_enum must exactly equal the frozen V2.1 phase enum", REGISTRY_PATH)
    statuses = data.get("status_values")
    if not _string_list(statuses) or not statuses:
        reporter.error("R009", "status_values must be a non-empty string list", REGISTRY_PATH)
        status_set: set[str] = set()
    else:
        status_set = set(statuses)
        if len(status_set) != len(statuses):
            reporter.error("R010", "status_values contains duplicates", REGISTRY_PATH)

    maps = {group: _check_entries(reporter, registry, group, status_set) for group in ENTRY_GROUPS}
    skills = maps.get("skills", {})
    rules = maps.get("rules", {})
    profiles = maps.get("validation_profiles", {})
    routes = maps.get("task_routes", {})

    for skill_id, entry in skills.items():
        target = entry.get("replaced_by")
        if entry.get("status") == "redirected":
            if not isinstance(target, str) or not target:
                reporter.error("R018", f"redirected Skill missing replaced_by: {skill_id}", REGISTRY_PATH)
            elif target not in skills:
                reporter.error("R019", f"redirect target missing: {skill_id} -> {target}", REGISTRY_PATH)
            elif skills[target].get("status") not in EXECUTABLE_SKILL_STATUSES:
                reporter.error("R020", f"redirect target not executable: {skill_id} -> {target}", REGISTRY_PATH)
        elif target is not None:
            reporter.error("R021", f"non-redirected Skill declares replaced_by: {skill_id}", REGISTRY_PATH)
    for skill_id in skills:
        seen: set[str] = set()
        cursor = skill_id
        while cursor in skills and skills[cursor].get("status") == "redirected":
            if cursor in seen:
                reporter.error("R022", f"redirect cycle detected at: {skill_id}", REGISTRY_PATH)
                break
            seen.add(cursor)
            target = skills[cursor].get("replaced_by")
            if not isinstance(target, str):
                break
            cursor = target

    cross_ids: set[str] = set()
    cross = data.get("cross_cutting_rules")
    if not isinstance(cross, list):
        reporter.error("R023", "cross_cutting_rules must be a list", REGISTRY_PATH)
        cross = []
    for index, item in enumerate(cross):
        if not isinstance(item, dict):
            reporter.error("R023", "cross-cutting entry must be an object", REGISTRY_PATH)
            continue
        rule_id = item.get("id")
        if not isinstance(rule_id, str) or not rule_id:
            reporter.error("R023", "cross-cutting rule id must be non-empty", REGISTRY_PATH)
        elif rule_id in cross_ids:
            reporter.error("R024", f"duplicate cross-cutting rule: {rule_id}", REGISTRY_PATH)
        elif rule_id not in rules or rules[rule_id].get("status") not in EXECUTABLE_RULE_STATUSES:
            reporter.error("R025", f"cross-cutting rule unknown or inactive: {rule_id}", REGISTRY_PATH)
        else:
            cross_ids.add(rule_id)
        if not isinstance(item.get("applies_when"), str) or not item["applies_when"].strip():
            reporter.error("R026", f"cross-cutting rule has empty applies_when: {rule_id}", REGISTRY_PATH)

    for route_id, route in routes.items():
        for field, assets, allowed, conditional in (
            ("rules", rules, EXECUTABLE_RULE_STATUSES, False),
            ("conditional_rules", rules, EXECUTABLE_RULE_STATUSES, True),
            ("skills", skills, EXECUTABLE_SKILL_STATUSES, False),
            ("conditional_skills", skills, EXECUTABLE_SKILL_STATUSES, True),
        ):
            value = route.get(field, [] if conditional else None)
            if conditional and value is None:
                continue
            if not isinstance(value, list):
                reporter.error("R027", f"{route_id}.{field} must be a list", REGISTRY_PATH)
                continue
            found: set[str] = set()
            for index, item in enumerate(value):
                asset_id = item
                if conditional:
                    if not isinstance(item, dict):
                        reporter.error("R028", f"{route_id}.{field}[{index}] must be an object", REGISTRY_PATH)
                        continue
                    asset_id = item.get("id")
                    if not isinstance(item.get("when"), str) or not item["when"].strip():
                        reporter.error("R029", f"conditional asset has empty when: {route_id}.{asset_id}", REGISTRY_PATH)
                if not isinstance(asset_id, str) or not asset_id:
                    reporter.error("R030", f"{route_id}.{field}[{index}] has invalid id", REGISTRY_PATH)
                    continue
                if asset_id in found:
                    reporter.error("R031", f"duplicate route asset: {route_id}.{field}.{asset_id}", REGISTRY_PATH)
                found.add(asset_id)
                entry = assets.get(asset_id)
                if entry is None:
                    reporter.error("R032", f"unknown route asset: {route_id}.{asset_id}", REGISTRY_PATH)
                elif entry.get("status") not in allowed:
                    reporter.error("R033", f"route references non-executable asset: {route_id}.{asset_id}", REGISTRY_PATH)
            for duplicated in sorted(found & cross_ids if field in {"rules", "conditional_rules"} else set()):
                reporter.error("R034", f"route duplicates cross-cutting rule: {route_id}.{duplicated}", REGISTRY_PATH)
        required_rules = {item for item in route.get("rules", []) if isinstance(item, str)}
        conditional_rules = {item.get("id") for item in route.get("conditional_rules", []) if isinstance(item, dict)}
        required_skills = {item for item in route.get("skills", []) if isinstance(item, str)}
        conditional_skills = {item.get("id") for item in route.get("conditional_skills", []) if isinstance(item, dict)}
        for item in sorted(required_rules & conditional_rules):
            reporter.error("R035", f"rule is required and conditional: {route_id}.{item}", REGISTRY_PATH)
        for item in sorted(required_skills & conditional_skills):
            reporter.error("R036", f"Skill is required and conditional: {route_id}.{item}", REGISTRY_PATH)
        profile_id = route.get("validation_profile")
        if profile_id not in profiles:
            reporter.error("R037", f"route references unknown validation profile: {route_id}.{profile_id}", REGISTRY_PATH)
        for field in ("semantic_sources", "machine_sources", "stop_conditions"):
            if not _string_list(route.get(field)) or not route.get(field):
                reporter.error("R038", f"{route_id}.{field} must be a non-empty string list", REGISTRY_PATH)

    for profile_id, profile in profiles.items():
        if not isinstance(profile.get("canonical_source"), str) or not profile["canonical_source"].strip():
            reporter.error("R039", f"validation profile canonical_source is empty: {profile_id}", REGISTRY_PATH)
        if not _string_list(profile.get("required_checks")) or not profile.get("required_checks"):
            reporter.error("R040", f"validation profile required_checks is empty: {profile_id}", REGISTRY_PATH)

    for group in ("memory_layers", "adapters", "external_assets"):
        for entry_id, entry in maps.get(group, {}).items():
            if entry.get("canonical") is not False:
                reporter.error("R041", f"{group} entry must declare canonical=false: {entry_id}", REGISTRY_PATH)
    for entry_id, entry in maps.get("memory_layers", {}).items():
        if not _string_list(entry.get("subordinate_to")) or not entry.get("subordinate_to"):
            reporter.error("R042", f"memory layer subordinate_to is empty: {entry_id}", REGISTRY_PATH)

    policies = data.get("governance_policies")
    if not isinstance(policies, dict):
        reporter.error("R043", "governance_policies must be an object", REGISTRY_PATH)
    else:
        required_routes = policies.get("required_routes")
        if not _string_list(required_routes) or set(required_routes) != set(routes):
            reporter.error("R044", "required_routes must exactly match task_routes ids", REGISTRY_PATH)
        deprecated = policies.get("deprecated_references")
        if not isinstance(deprecated, list):
            reporter.error("R045", "deprecated_references must be a list", REGISTRY_PATH)
        else:
            ids: set[str] = set()
            for index, item in enumerate(deprecated):
                if not isinstance(item, dict):
                    reporter.error("R046", f"deprecated_references[{index}] must be an object", REGISTRY_PATH)
                    continue
                ref_id = item.get("id")
                if not isinstance(ref_id, str) or not ref_id:
                    reporter.error("R047", "deprecated reference id must be non-empty", REGISTRY_PATH)
                elif ref_id in ids:
                    reporter.error("R048", f"duplicate deprecated reference id: {ref_id}", REGISTRY_PATH)
                else:
                    ids.add(ref_id)
                if not isinstance(item.get("pattern"), str) or not item["pattern"]:
                    reporter.error("R049", f"deprecated reference pattern is empty: {ref_id}", REGISTRY_PATH)
                if not _string_list(item.get("allowed_paths", [])):
                    reporter.error("R050", f"deprecated reference allowed_paths invalid: {ref_id}", REGISTRY_PATH)

    _check_phase_skill_matrix(reporter, registry)
    _check_instruction_scopes(reporter, registry)
    _check_conflicts(reporter, registry)
    return reporter.items
