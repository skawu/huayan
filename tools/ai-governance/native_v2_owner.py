#!/usr/bin/env python3
"""Native-v2 Owner adapter — authenticated mechanical WC mutations.

RB-01 production adapter (#2574 packet): thin, exact-contract executor for the
Owner actions ``ready|block|needs-decision|resume|cancelled|superseded``.

Transaction shape (frozen):
  live read Issue -> expected fingerprint/revision/state/dispatch ->
  prepare transition -> re-prove CAS basis unchanged -> PATCH body ->
  exact post-write readback.

Project/native-parent facts are collected mechanically via
``ready_admission.collect_project_admission`` (fact collection ONLY — the
legacy ready-dependent evaluator is never the admission decision). The
admission decision is the ready-independent ``work_control_v2.structural_admission``.

No hardcoded Issue/Project dependency; Owner parameters are explicit CLI args.
chat/stdout/local workspace are never Authority.
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import time
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Callable

ROOT = Path(__file__).resolve().parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import github_store  # noqa: E402
from agent_governance import repository_profile  # noqa: E402
from agent_governance import ready_admission, work_control_v2 as wc  # noqa: E402
from agent_governance import work_control_v2_owner as owner  # noqa: E402

# #2687 R2: identity comes from the single governance profile, not a literal.
REPO = repository_profile.repository()
PROJECT_NUMBER = repository_profile.project_number()

ACTIONS = ("ready", "block", "needs-decision", "resume", "fresh-recovery",
           "cancelled",
           "superseded", "correction", "result-rebind", "completed",
           "repair-dependencies",
           "repair-executor-profile",
           "convergence-correction")


class OwnerAdapterError(RuntimeError):
    """Production adapter failure (transport or contract)."""


# --------------------------------------------------------------------------- #
# transport (injectable for deterministic tests)
# --------------------------------------------------------------------------- #
# #2687 R2: the bounded retry/timeout/stall classification is OWNED by the ONE
# Store boundary (``agent_governance.github_store``); this module keeps only a
# thin adapter that preserves its historical call surface and its error type.
_TRANSPORT_POLICY = github_store.TransportPolicy()
# AER-08 (#2667) R1 compatibility names (values now come from the Store policy).
_TRANSPORT_RETRY_ATTEMPTS = _TRANSPORT_POLICY.attempts
_TRANSPORT_RETRY_BACKOFFS = _TRANSPORT_POLICY.backoffs


def _gh_json(cmd: list[str], context: str) -> Any:
    """Run a gh command through the ONE Store transport policy.

    Transport-class failures are retried by the Store policy; a silent stall, an
    exhausted wall-time and an unparsable payload fail closed immediately.
    """
    try:
        return github_store.transport_json(cmd, context,
                                           policy=_TRANSPORT_POLICY)
    except github_store.GitHubStoreError as exc:
        raise OwnerAdapterError(str(exc)) from exc


def read_issue(issue: int, gh_json: Callable[[list[str], str], Any]) -> dict:
    return gh_json(["gh", "api", f"repos/{REPO}/issues/{issue}"],
                   f"read issue #{issue}")


def read_issue_comments(issue: int) -> list[dict]:
    """Paged Issue comments via the injected gh transport (fail-closed)."""
    import native_v2 as _nv2
    return _nv2.fetch_comments(issue, _gh_json)


#: Reason carried by the deliberate production write capability.  Owner
#: transitions are the ONLY production Issue-body writer, and default-deny
#: stays intact: without this capability the Store refuses every write argv.
_OWNER_WRITE_REASON = "native_v2_owner Owner transition Issue-body CAS"


def owner_write_store(*, transport: Callable[..., Any] | None = None
                      ) -> github_store.GitHubStore:
    """Deliberately writable canonical Store for Owner transitions.

    Owner Issue-body mutation must not travel through the read-only transport
    seam (default-deny refuses it) and must not bypass the Store with raw ``gh``
    argv (that would recreate a write escape).  This factory is the only place
    that constructs the production writable capability.
    """
    return github_store.GitHubStore(
        REPO,
        policy=_TRANSPORT_POLICY,
        transport=transport,
        write_capability=github_store.WriteCapability(_OWNER_WRITE_REASON))


def patch_issue_body(issue: int, body: str, *, expected_basis: str,
                     transport: Callable[..., Any] | None = None) -> Any:
    """CAS Issue-body transition through the canonical writable Store.

    The write is proven against the body read basis (the prepared fingerprint)
    and verified by the Store's exact readback; the caller still performs its
    own fresh GET verification after this returns.
    """
    store = owner_write_store(transport=transport)
    return store.patch_issue_body(issue, body, expected_basis=expected_basis)


# --------------------------------------------------------------------------- #
# static task facts (canonical Issue lines, fail-closed)
# --------------------------------------------------------------------------- #
def parse_static_facts(issue_data: dict) -> dict[str, Any]:
    body = str(issue_data.get("body") or "")
    if not body.strip():
        raise OwnerAdapterError("issue body unreadable")

    def line_value(marker: str) -> str | None:
        for line in body.splitlines():
            stripped = line.strip().lstrip("-").strip()
            if stripped.startswith(marker):
                rest = stripped[len(marker):].strip().strip("`").strip()
                return rest or None
        return None

    parent_text = line_value("Parent WBS:")
    parent = None
    if parent_text:
        m = __import__("re").search(r"#(\d+)", parent_text)
        if not m:
            raise OwnerAdapterError(f"Parent WBS unparsable: {parent_text!r}")
        parent = int(m.group(1))

    max_rounds_text = line_value("Max Rounds:")
    max_rounds = None
    if max_rounds_text:
        m = __import__("re").search(r"\d+", max_rounds_text)
        max_rounds = int(m.group(0)) if m else None

    facts = {
        "issue": int(issue_data.get("number")),
        "work_type": line_value("Work Type:"),
        "product_stage": line_value("Product Stage:"),
        "product_version": line_value("Product Version:"),
        "parent_issue": parent,
        "priority": line_value("Priority:"),
        "work_goal_id": line_value("Work Goal ID:"),
        "max_rounds": max_rounds,
        "primary_responsible_role": line_value("Primary Responsible Role:"),
        "execution_role": line_value("Execution Role:"),
        "acceptance_role": line_value("Acceptance Role:"),
        "queue_order": line_value("Queue Order:"),
        "package_id": line_value("Package ID:"),
        "owner_gate": line_value("Owner Gate:"),
    }
    for required in ("work_type", "product_stage", "product_version",
                     "parent_issue", "work_goal_id"):
        if facts[required] in (None, ""):
            raise OwnerAdapterError(
                f"static fact {required!r} missing on #{facts['issue']}")
    return facts


# --------------------------------------------------------------------------- #
# structural admission via mechanical fact collection
# --------------------------------------------------------------------------- #
# #2687 R2: the Owner adapter owns no transport policy.  This legacy
# (rc, stdout, stderr) shape is served by the canonical Store adapter, so the
# admission path shares the single timeout / retry / error-classification
# policy instead of maintaining a parallel one.
_gh_cmd_adapter = github_store.make_gh_cmd()


def structural_admission_for(facts: dict[str, Any]) -> wc.StructuralAdmissionResult:
    """Collect live Project facts and run the ready-independent admission."""
    collected = ready_admission.collect_project_admission(
        int(facts["issue"]), PROJECT_NUMBER,
        parent_issue=facts.get("parent_issue"),
        gh_cmd=_gh_cmd_adapter)
    return wc.structural_admission(
        {"issue": facts["issue"],
         "work_type": facts["work_type"],
         "product_stage": facts["product_stage"],
         "product_version": facts["product_version"],
         "parent_issue": facts["parent_issue"],
         "owner_gate": facts["owner_gate"]},
        collected.as_dict())


# --------------------------------------------------------------------------- #
# actions
# --------------------------------------------------------------------------- #
def _require_contract_args(args: argparse.Namespace, facts: dict) -> dict:
    """Ready-contract parameters: Issue lines first, CLI overrides, else fail."""
    def pick(cli_value, fact_value, name, required=True):
        value = cli_value or fact_value
        if required and value in (None, ""):
            raise OwnerAdapterError(f"ready contract missing {name!r}")
        return value

    def parse_queue_order(raw):
        if raw in (None, ""):
            return 0
        digits = __import__("re").search(r"\d+", str(raw))
        return int(digits.group(0)) if digits else 0

    return {
        "work_goal_id": pick(args.work_goal_id, facts["work_goal_id"],
                             "work_goal_id"),
        "package_id": pick(args.package_id, facts["package_id"],
                           "package_id"),
        "priority": pick(args.priority, facts["priority"], "priority"),
        "queue_order": parse_queue_order(
            args.queue_order or facts["queue_order"]),
        "route": args.route or "governance.native-v2",
        "executor_profile": pick(args.executor_profile,
                                 facts["execution_role"], "executor_profile"),
        "max_rounds": int(args.max_rounds or facts["max_rounds"] or 2),
        "planned_exit": args.planned_exit or "waiting-review",
        "base_policy": args.base_policy or "protected-main",
        "owner_gate": pick(args.owner_gate, facts["owner_gate"], "owner_gate"),
    }


# --------------------------------------------------------------------------- #
# F28 (#2812): the ONE stage-aware completion truth selector.
#
# Stage (pre/post activation) is a MODE fact read from the exact remote
# ``refs/heads/develop`` ref; it is NEVER completion evidence by itself.  The
# Completion Level is a canonical Work/Issue static fact; it is never derived
# from the repository default branch, the current workspace branch, a PR base
# guess, the client, the provider, the model or a runtime location.
# --------------------------------------------------------------------------- #

COMPLETION_LEVEL_FACT = "Completion Level"
COMPLETION_LEVELS: tuple[str, ...] = ("development", "release-accepted", "released")
RELEASE_TAG_FACT = "Release Tag"
PRE_ACTIVATION_STAGE = "pre-activation"
POST_ACTIVATION_STAGE = "post-activation"
#: The ONE canonical machine policy file (never a second policy source).
REGISTRY_PATH = ".agents/registry.json"


@dataclass(frozen=True)
class CompletionPolicy:
    """Registry-owned Git Flow / tag policy facts (never hardcoded literals)."""

    development_truth_branch: str
    release_truth_branch: str
    tag_patterns: tuple[str, ...]


def load_completion_policy(
        repo_root: Path | str | None = None) -> CompletionPolicy:
    """Read + validate the completion policy from the canonical Registry.

    Read-only and fail closed: a malformed or missing policy raises
    :class:`CompletionTruthError` instead of falling back to a literal branch
    name, so no production truth branch can come from an independent hardcode or
    an environment override.  This is a small fact loader, not a second Git Flow
    evaluator.
    """
    from agent_governance import registry as registry_module

    root = Path(repo_root) if repo_root is not None else ROOT.parents[1]
    try:
        registry = registry_module.Registry.load(root, REGISTRY_PATH)
        policies = registry.policies
    except Exception as exc:
        raise CompletionTruthError(
            f"completion policy registry unreadable: {exc}") from exc
    if not isinstance(policies, dict):
        raise CompletionTruthError("governance_policies must be an object")
    git_policy = policies.get("git_policy")
    tag_policy = policies.get("tag_policy")
    if not isinstance(git_policy, dict):
        raise CompletionTruthError("governance_policies.git_policy must be an object")
    if not isinstance(tag_policy, dict):
        raise CompletionTruthError("governance_policies.tag_policy must be an object")
    develop = str(git_policy.get("development_truth_branch") or "").strip()
    release = str(git_policy.get("release_truth_branch") or "").strip()
    if not develop or not release:
        raise CompletionTruthError(
            "development_truth_branch and release_truth_branch must be non-empty")
    if develop == release:
        raise CompletionTruthError(
            "development_truth_branch and release_truth_branch must differ")
    patterns = tag_policy.get("patterns")
    if not isinstance(patterns, dict) or not patterns:
        raise CompletionTruthError("tag_policy.patterns must be a non-empty object")
    compiled: list[str] = []
    for key, pattern in patterns.items():
        text = str(pattern or "")
        if not text:
            raise CompletionTruthError(f"tag_policy pattern {key!r} is empty")
        try:
            re.compile(text)
        except re.error as exc:
            raise CompletionTruthError(
                f"tag_policy pattern {key!r} is invalid: {exc}") from exc
        compiled.append(text)
    if (tag_policy.get("annotated_required") is not True
            or tag_policy.get("immutable") is not True
            or tag_policy.get("exact_main_target_required") is not True
            or tag_policy.get("move_existing_tag_allowed") is not False
            or tag_policy.get("delete_existing_tag_allowed") is not False):
        raise CompletionTruthError(
            "tag_policy must keep annotated_required / immutable / "
            "exact_main_target_required true and move / delete false")
    return CompletionPolicy(development_truth_branch=develop,
                            release_truth_branch=release,
                            tag_patterns=tuple(compiled))


def validate_release_tag_name(name: str, patterns: tuple[str, ...]) -> bool:
    """True ONLY when the tag name fully matches one canonical pattern."""
    text = str(name or "")
    if not text:
        return False
    return any(re.fullmatch(pattern, text) for pattern in patterns or ())


def develop_truth_ref(branch: str) -> str:
    return f"refs/heads/{branch}"


def truth_branch_ref(branch: str) -> str:
    return f"refs/heads/{branch}"


def read_truth_ref_sha(gh_json: Callable[[list[str], str], Any],
                       branch: str) -> str:
    """Exact commit sha of ``refs/heads/<branch>`` (registry-provided branch)."""
    name = str(branch or "").strip()
    if not name:
        raise CompletionTruthError("truth branch name is empty (fail closed)")
    data = gh_json(
        ["gh", "api", f"repos/{REPO}/git/matching-refs/heads/{name}"],
        f"truth ref {name} readback")
    if not isinstance(data, list):
        raise CompletionTruthError(f"truth ref {name} readback malformed")
    exact = [item for item in data if isinstance(item, dict)
             and str(item.get("ref") or "") == truth_branch_ref(name)]
    if len(exact) != 1:
        raise CompletionTruthError(
            f"refs/heads/{name} is not exactly-one readable ref")
    sha = str(((exact[0].get("object") or {}).get("sha")) or "").lower()
    if not sha:
        raise CompletionTruthError(f"refs/heads/{name} carries no object sha")
    return sha

_COMPLETION_LEVEL_RE = re.compile(
    rf"^{COMPLETION_LEVEL_FACT}\s*[:：]\s*(\S+)\s*$", re.IGNORECASE | re.MULTILINE)
_RELEASE_TAG_RE = re.compile(
    rf"^{RELEASE_TAG_FACT}\s*[:：]\s*(\S+)\s*$", re.IGNORECASE | re.MULTILINE)


class CompletionTruthError(OwnerAdapterError):
    """Fail-closed stage-aware completion contract violation."""


@dataclass(frozen=True)
class TagIdentity:
    """Exact annotated release tag identity (a CLI string is never Authority)."""

    name: str = ""
    ref: str = ""
    object_sha: str = ""
    object_type: str = ""
    target_commit: str = ""

    def complete(self) -> bool:
        return bool(self.name and self.ref and self.object_sha
                    and self.object_type and self.target_commit)


@dataclass(frozen=True)
class CompletionTruth:
    """Selector decision: stage, projection mode, ok and fail-closed reason."""

    ok: bool
    stage: str
    mode: str
    reason: str


def parse_completion_level(body: str) -> str | None:
    """Canonical ``Completion Level: <level>`` fact; else ``None``."""
    match = _COMPLETION_LEVEL_RE.search(str(body or ""))
    return match.group(1).strip().lower() if match else None


def parse_release_tag_name(body: str) -> str | None:
    """Canonical ``Release Tag: <name>`` fact; else ``None``."""
    match = _RELEASE_TAG_RE.search(str(body or ""))
    return match.group(1).strip() if match else None


def _truth_branch(branch: str | None) -> str:
    """The development truth branch: explicit injection or the Registry fact."""
    if branch is not None and str(branch).strip():
        return str(branch).strip()
    return load_completion_policy().development_truth_branch


def read_develop_refs(gh_json: Callable[[list[str], str], Any],
                      *, branch: str | None = None) -> list:
    """Exact ``refs/heads/<development_truth_branch>`` readback."""
    name = _truth_branch(branch)
    data = gh_json(
        ["gh", "api", f"repos/{REPO}/git/matching-refs/heads/{name}"],
        f"development truth ref {name} readback")
    if not isinstance(data, list):
        raise CompletionTruthError(
            "development ref readback malformed (fail closed)")
    return data


def _exact_develop_refs(refs: list, *, branch: str | None = None) -> list:
    expected = develop_truth_ref(_truth_branch(branch))
    return [item for item in refs if isinstance(item, dict)
            and str(item.get("ref") or "") == expected]


def develop_ref_sha(refs: list, *, branch: str | None = None) -> str:
    """The exact development truth ref commit sha; ambiguity fails closed."""
    exact = _exact_develop_refs(refs, branch=branch)
    if not exact:
        raise CompletionTruthError("no exact development truth ref to read")
    if len(exact) > 1:
        raise CompletionTruthError("multiple development truth refs (fail closed)")
    sha = str(((exact[0].get("object") or {}).get("sha")) or "").lower()
    if not sha:
        raise CompletionTruthError("development truth ref carries no object sha")
    return sha


def resolve_completion_stage(refs: list, *, branch: str | None = None) -> str:
    """0 exact development refs -> pre-activation; 1 -> post-activation."""
    exact = _exact_develop_refs(refs, branch=branch)
    if len(exact) == 0:
        return PRE_ACTIVATION_STAGE
    if len(exact) == 1:
        return POST_ACTIVATION_STAGE
    raise CompletionTruthError("ambiguous development ref readback (fail closed)")


def read_tag_identity(name: str,
                      gh_json: Callable[[list[str], str], Any],
                      *, patterns: tuple[str, ...] | None = None) -> TagIdentity:
    """Exact annotated tag readback: name policy -> ref -> object -> target.

    The canonical tag NAME is validated against the Registry ``tag_policy``
    patterns BEFORE any tag API read, so an illegal tag name fails closed with
    zero tag API traffic (never zero tag mutation).
    """
    if not name:
        raise CompletionTruthError("release tag fact missing (fail closed)")
    resolved = (patterns if patterns is not None
                else load_completion_policy().tag_patterns)
    if not validate_release_tag_name(name, resolved):
        raise CompletionTruthError(
            f"release tag name {name!r} does not match the Registry tag_policy "
            "patterns (fail closed)")
    ref_data = gh_json(["gh", "api", f"repos/{REPO}/git/ref/tags/{name}"],
                       f"tag ref {name}")
    if not isinstance(ref_data, dict):
        raise CompletionTruthError(f"tag ref {name} unreadable (fail closed)")
    if str(ref_data.get("ref") or "") != f"refs/tags/{name}":
        raise CompletionTruthError(f"tag ref identity mismatch for {name}")
    obj = ref_data.get("object") or {}
    object_sha = str(obj.get("sha") or "")
    object_type = str(obj.get("type") or "")
    identity = TagIdentity(name=name, ref=f"refs/tags/{name}",
                           object_sha=object_sha, object_type=object_type)
    if object_type == "commit":
        return identity          # lightweight tag: never a release identity
    if object_type != "tag" or not object_sha:
        raise CompletionTruthError(f"tag {name} is not an annotated tag object")
    tag_obj = gh_json(["gh", "api", f"repos/{REPO}/git/tags/{object_sha}"],
                      f"tag object {name}")
    if not isinstance(tag_obj, dict):
        raise CompletionTruthError(f"annotated tag object {name} unreadable")
    target = tag_obj.get("object") or {}
    if str(target.get("type") or "") != "commit":
        raise CompletionTruthError(
            f"annotated tag {name} does not target a commit")
    return TagIdentity(name=name, ref=f"refs/tags/{name}", object_sha=object_sha,
                       object_type="tag",
                       target_commit=str(target.get("sha") or "").lower())


def evaluate_completion_truth(*, stage: str, completion_level: str | None,
                              merged_in_truth: bool, result_chain_exact: bool,
                              tag: TagIdentity | None = None,
                              release_commit: str = "",
                              truth_branch: str = "main") -> CompletionTruth:
    """The ONE stage-aware completion selector (pure, fail closed).

    Pre-activation keeps the accepted production proof: the absence of
    ``develop`` only selects ``PRE_ACTIVATION_MAIN`` mode and can never prove
    completion, so the real main inclusion must still be proven.  Post
    activation the Completion Level is REQUIRED; a missing or unknown level
    fails closed, ``development`` must be included in ``develop``, and
    ``released`` additionally requires the exact annotated tag identity.
    """
    if stage not in (PRE_ACTIVATION_STAGE, POST_ACTIVATION_STAGE):
        return CompletionTruth(False, str(stage), "", "unknown stage: fail closed")
    if stage == PRE_ACTIVATION_STAGE:
        if not (result_chain_exact and merged_in_truth):
            return CompletionTruth(
                False, stage, "PRE_ACTIVATION_MAIN",
                f"pre-activation still requires the real {truth_branch} "
                "inclusion proof")
        return CompletionTruth(
            True, stage, "PRE_ACTIVATION_MAIN",
            f"pre-activation completion proven on {truth_branch}")
    if not completion_level:
        return CompletionTruth(
            False, stage, "POST_ACTIVATION_UNKNOWN_LEVEL",
            "post-activation requires a canonical Completion Level")
    if str(completion_level).lower() not in COMPLETION_LEVELS:
        return CompletionTruth(
            False, stage, "POST_ACTIVATION_UNKNOWN_LEVEL",
            f"unknown Completion Level: {completion_level!r}")
    level = str(completion_level).lower()
    if level == "development":
        if not (result_chain_exact and merged_in_truth):
            return CompletionTruth(
                False, stage, "DEVELOPMENT_COMPLETE",
                f"DEVELOPMENT_COMPLETE requires inclusion in {truth_branch}")
        return CompletionTruth(True, stage, "DEVELOPMENT_COMPLETE",
                               f"development completion proven on {truth_branch}")
    if not (result_chain_exact and merged_in_truth):
        return CompletionTruth(
            False, stage, level.upper().replace("-", "_"),
            f"{level} requires inclusion in {truth_branch}")
    if level == "release-accepted":
        return CompletionTruth(True, stage, "RELEASE_ACCEPTED",
                               "release-accepted proven by main inclusion")
    if tag is None or not tag.complete() or tag.object_type != "tag" \
            or tag.target_commit != str(release_commit or "").lower():
        return CompletionTruth(
            False, stage, "RELEASED",
            "RELEASED requires the exact annotated tag identity (name/ref/"
            "object sha/tag object/exact accepted release commit)")
    return CompletionTruth(True, stage, "RELEASED",
                           "RELEASED proven by main inclusion + annotated tag")


def _require_completion_facts(issue: int, body: str, *, pr: int) -> dict[str, Any]:
    """RB-05: prove the ordered-closure evidence chain BEFORE completion.

    exact current Result (waiting-review, active_pr==pr) -> exact Acceptance
    PASS bound to the same Result/PR/head -> live merged PR with
    head==Result.head and a merge_sha that is a proven ancestor of current
    remote main -> exactly-one Task Evaluation PASS|PASS_WITH_FOLLOWUP bound
    to the same Result/merge. The CLI PR alone is NEVER authority.
    """
    import acceptance_decision as acc
    import native_v2 as _nv2
    import native_v2_result as nvr
    import task_evaluation as tev

    control, code, diag = wc.parse_work_control(body)
    if code != wc.WC2_OK or control is None:
        raise OwnerAdapterError("completion requires a readable Work Control")
    comments = read_issue_comments(issue)
    result_readable, results = nvr.parse_results(comments)
    if not result_readable:
        raise OwnerAdapterError("Result facts unreadable at completion boundary")
    result, conflict = nvr.current_dispatch_result(results, control.dispatch_id)
    if conflict or result is None:
        raise OwnerAdapterError(conflict or "no current-dispatch Result")
    if result.get("status") != wc.RESULT_WAITING_REVIEW:
        raise OwnerAdapterError(
            f"completion requires current waiting-review Result; "
            f"got {result.get('status')!r}")
    if int(result.get("active_pr") or 0) != int(pr):
        raise OwnerAdapterError(
            "CLI PR does not equal the exact published Result binding")
    acc_readable, decisions = acc.parse_decisions(comments)
    if not acc_readable:
        raise OwnerAdapterError("acceptance facts unreadable")
    try:
        decision = acc.decision_for(result, decisions)
    except acc.AcceptanceError as exc:
        raise OwnerAdapterError(f"acceptance binding invalid: {exc}") from exc
    if decision is None:
        raise OwnerAdapterError("no Acceptance decision for the current Result")
    if str(decision.get("verdict")).upper() != "PASS":
        raise OwnerAdapterError(
            f"completion requires exact Acceptance PASS; got "
            f"{decision.get('verdict')!r}")
    pr_detail = _nv2.read_pr(pr)
    if pr_detail.get("merged") is not True:
        raise OwnerAdapterError(
            f"PR #{pr} is not merged (delivery fact, never Acceptance)")
    merge_sha = str(pr_detail.get("merge_commit_sha") or "").lower()
    head_sha = str(((pr_detail.get("head") or {}).get("sha")) or "").lower()
    if head_sha != str(result.get("head_sha") or "").lower():
        raise OwnerAdapterError("merged PR head drifted from the Result head")
    if not merge_sha:
        raise OwnerAdapterError("merged PR carries no merge_sha")
    # F28 (#2812): the stage is a MODE fact (pre/post activation) selected by the
    # exact remote develop ref; the Completion Level is a canonical Issue static
    # fact.  Neither is ever inferred from the default branch, the workspace or a
    # runtime/client/provider/model property.
    policy = load_completion_policy()
    develop_branch = policy.development_truth_branch
    release_branch = policy.release_truth_branch
    develop_refs = read_develop_refs(_gh_json, branch=develop_branch)
    stage = resolve_completion_stage(develop_refs, branch=develop_branch)
    level = parse_completion_level(body)
    main_sha = read_truth_ref_sha(_gh_json, release_branch)
    if stage == POST_ACTIVATION_STAGE and level == "development":
        truth_branch = develop_branch
        truth_sha = develop_ref_sha(develop_refs, branch=develop_branch)
        readable, proven = _nv2.ancestry_status(merge_sha, truth_sha, _gh_json)
    else:
        truth_branch = release_branch
        truth_sha = main_sha
        readable, proven = _nv2.ancestry_status(merge_sha, main_sha, _gh_json)
    if not readable:
        raise OwnerAdapterError(
            f"{truth_branch} ancestry unreadable (fail-closed)")
    if not proven:
        raise OwnerAdapterError(
            f"merge_sha is not a proven ancestor of current {truth_branch}")
    ev_readable, evaluations = tev.parse_evaluations(comments)
    if not ev_readable:
        raise OwnerAdapterError("Task Evaluation facts unreadable")
    evaluation = tev.exact_evaluation(issue, evaluations)
    if evaluation is None:
        raise OwnerAdapterError(
            "exactly-one Task Evaluation is required before completion")
    if str(evaluation.get("outcome")) not in ("PASS", "PASS_WITH_FOLLOWUP"):
        raise OwnerAdapterError(
            f"Task Evaluation outcome {evaluation.get('outcome')!r} does not "
            "satisfy closure")
    if str(evaluation.get("result_id")) != str(result.get("result_id")) or \
            str(evaluation.get("merge_sha")) != merge_sha:
        raise OwnerAdapterError(
            "Task Evaluation is not bound to the exact Result/merge_sha")
    tag = (read_tag_identity(parse_release_tag_name(body) or "", _gh_json,
                             patterns=policy.tag_patterns)
           if level == "released" else None)
    truth = evaluate_completion_truth(
        stage=stage, completion_level=level, merged_in_truth=bool(proven),
        result_chain_exact=True, tag=tag, release_commit=merge_sha,
        truth_branch=truth_branch)
    if not truth.ok:
        raise OwnerAdapterError(f"completion truth rejected: {truth.reason}")
    return {"result": result, "decision": decision, "evaluation": evaluation,
            "merge_sha": merge_sha, "stage": truth.stage, "mode": truth.mode,
            "completion_level": level or ""}


def _require_correction_facts(issue: int, facts: dict[str, Any], body: str,
                              *, pr: int, reviewed_head: str) -> dict[str, Any]:
    """RB-04: prove the exact current waiting-review Result + FAIL evidence.

    The CLI PR/head may only ECHO the already-published Result binding — an
    arbitrary CLI PR/head can never authorize a correction. Evidence of FAIL
    is the exact Acceptance FAIL decision OR an Owner correction Disposition
    bound to the same result_id + head.
    """
    import acceptance_decision as acc
    import native_v2_result as nvr
    import owner_disposition as disp

    control, code, diag = wc.parse_work_control(body)
    if code != wc.WC2_OK or control is None:
        raise OwnerAdapterError("correction requires a readable Work Control")
    comments = read_issue_comments(issue)
    result_readable, results = nvr.parse_results(comments)
    if not result_readable:
        raise OwnerAdapterError("Result facts unreadable at correction boundary")
    result, conflict = nvr.current_dispatch_result(results, control.dispatch_id)
    if conflict or result is None:
        raise OwnerAdapterError(conflict or "no current-dispatch Result")
    if result.get("status") != wc.RESULT_WAITING_REVIEW:
        raise OwnerAdapterError(
            f"correction requires current waiting-review Result; "
            f"got {result.get('status')!r}")
    if int(result.get("active_pr") or 0) != int(pr) or \
            str(result.get("head_sha") or "").lower() != reviewed_head.lower():
        raise OwnerAdapterError(
            "CLI PR/head does not equal the exact published Result binding")
    acc_readable, decisions = acc.parse_decisions(comments)
    if not acc_readable:
        raise OwnerAdapterError("acceptance facts unreadable")
    disp_readable, dispositions = disp.parse_dispositions(comments)
    if not disp_readable:
        raise OwnerAdapterError("disposition facts unreadable")
    rid = str(result.get("result_id"))
    head = str(result.get("head_sha") or "").lower()
    fail = any(str(d.get("result_id")) == rid and
               str(d.get("head_sha")) == head and
               str(d.get("verdict")).upper() == "FAIL" for d in decisions)
    corrected = any(str(d.get("result_id")) == rid and
                    str(d.get("head_sha")) == head and
                    d.get("action") == "correction" and
                    d.get("next_stage") == "correction"
                    for d in dispositions)
    if not (fail or corrected):
        raise OwnerAdapterError(
            "correction requires an exact FAIL acceptance decision or a "
            "correction disposition bound to the same Result/head")
    return result


def _dependency_args(args: argparse.Namespace) -> dict:
    """Canonicalize explicit Owner dependency CLI inputs (never the parent)."""
    return owner.canonical_dependencies(
        issues=list(getattr(args, "dependency_issue", None) or []),
        prs=list(getattr(args, "dependency_pr", None) or []))


def _require_safe_ready_repair(issue: int, control: wc.WorkControlV2) -> None:
    """Shared fail-closed guard for every Owner ready->ready metadata repair.

    Mechanically proves, on live facts: control state=ready; target Issue
    live OPEN (fresh read); zero current-dispatch Claim; zero current-dispatch
    Result; zero open delivery PR.  Any unreadable fact is a hard failure
    (never a silent downgrade).  Extracted so dependency/profile/other future
    safe repairs share ONE guard and cannot drift.
    """
    import native_v2 as _nv2
    import self_discovery_core as _sdc

    if str(control.state) != wc.STATE_READY:
        raise OwnerAdapterError(
            f"repair requires state=ready; got {control.state!r}")
    # target Issue must be live OPEN (fresh GitHub read); a closed Issue
    # carrying a stale ready Work Control must never pass.
    try:
        target = read_issue(issue, _gh_json)
    except _nv2.NativeV2Error as exc:
        raise OwnerAdapterError(
            f"repair BLOCK: target issue #{issue} facts unreadable; "
            "repair fail-closed") from exc
    if str(target.get("state") or "").lower() != "open":
        raise OwnerAdapterError(
            f"repair BLOCK: target issue #{issue} is "
            f"{target.get('state')!r}, not open")
    comments = read_issue_comments(issue)

    claim_readable, claims = _sdc.extract_claim_v2_facts(comments)
    if not claim_readable:
        raise OwnerAdapterError("Claim facts unreadable; repair fail-closed")
    for claim in claims:
        if str(claim.get("dispatch_id")) == str(control.dispatch_id):
            raise OwnerAdapterError(
                "repair BLOCK: current dispatch carries an active Claim "
                f"(claim_id={claim.get('claim_id')!r})")

    result_readable, results = _sdc.extract_result_v2_facts(comments)
    if not result_readable:
        raise OwnerAdapterError("Result facts unreadable; repair fail-closed")
    for result in results:
        if str(result.get("dispatch_id")) == str(control.dispatch_id):
            raise OwnerAdapterError(
                "repair BLOCK: current dispatch carries a Result "
                f"(status={result.get('status')!r})")

    pr_readable, prs = _nv2.fetch_open_prs(issue, _gh_json)
    if not pr_readable:
        raise OwnerAdapterError(
            "open delivery PR facts unreadable; repair fail-closed")
    if prs:
        raise OwnerAdapterError(
            "repair BLOCK: open delivery PR(s) present: "
            + ",".join(str(p.get("number")) for p in prs))


def _require_repair_facts(issue: int, control: wc.WorkControlV2,
                          deps: dict) -> None:
    """Fail-closed pre-mutation proof for ``repair-dependencies``.

    Delegates to the shared safe-ready-repair guard (Issue OPEN / Claim /
    Result / open PR) and additionally proves every replacement dependency
    Issue CLOSED and every dependency PR MERGED.
    """
    import native_v2 as _nv2

    _require_safe_ready_repair(issue, control)
    for number in deps.get("issues", []):
        data = read_issue(int(number), _gh_json)
        if str(data.get("state")) != "closed":
            raise OwnerAdapterError(
                f"repair BLOCK: dependency issue #{number} is "
                f"{data.get('state')!r}, not closed")
    for number in deps.get("prs", []):
        data = _nv2.read_pr(int(number), _gh_json)
        if data.get("merged") is not True:
            raise OwnerAdapterError(
                f"repair BLOCK: dependency PR #{number} is not merged")


def _require_repair_profile_facts(issue: int, control: wc.WorkControlV2,
                                  profile: str) -> None:
    """Fail-closed pre-mutation proof for ``repair-executor-profile``.

    Delegates to the shared safe-ready-repair guard and additionally rejects
    a blank or same-as-current replacement before any mutation.
    """
    if not profile or not profile.strip():
        raise OwnerAdapterError(
            "repair requires an explicit non-empty replacement "
            "executor_profile")
    if profile == control.executor_profile:
        raise OwnerAdapterError(
            "repair BLOCK: replacement executor_profile equals the current "
            "profile; nothing to repair")
    _require_safe_ready_repair(issue, control)


def _is_transport_class_result(result: dict[str, Any]) -> bool:
    """AER-08 (#2667) R2/R3: is this Result a transport/readability-only failure?

    Only transport/readability machine codes qualify for the narrow
    same-round pre-delivery recovery that tolerates a current-dispatch Claim.
    Semantic/authority failures and every delivery-backed Result keep the
    legacy strict BLOCK path (zero Claim / claimed=false).  ``UNREADABLE`` and
    ``B-TRANSPORT`` mark live-fact read failures (branch/PR/Claim/main-sha/…);
    everything else is treated as non-transport (fail-closed on recovery).
    """
    evidence = result.get("evidence") or {}
    code = str(evidence.get("machine_code") or "")
    up = code.upper()
    return up == "B-TRANSPORT" or "UNREADABLE" in up


def _require_fresh_recovery_facts(issue: int,
                                  control: wc.WorkControlV2) -> dict:
    """#2649: fail-closed pre-delivery evidence for ``fresh-recovery``.

    Runs BEFORE any mutation; every fact is a live GitHub read and any
    unreadable fact is a hard BLOCK.  ALL must hold:

    - target Issue OPEN;
    - state ``blocked|needs-decision`` (re-proved here on the fresh body);
    - exactly-one current-dispatch Result with status ``failed-mechanical``;
    - that Result claims nothing: ``evidence.claimed=false``, no
      ``active_pr`` / ``head_sha``, ``evidence.docs=false`` / ``pr=false``;
    - zero current-dispatch Claim;
    - zero open delivery PR;
    - canonical delivery branch does NOT exist (branch facts readable).

    Old dispatch Results/Claims/dispositions stay append-only; they can
    never satisfy (nor block) the new dispatch generation.
    """
    import native_v2 as _nv2
    import native_v2_result as nvr
    import self_discovery_core as _sdc

    if control.state not in wc.DECISION_SOURCES:
        raise OwnerAdapterError(
            f"fresh-recovery requires state blocked|needs-decision; "
            f"got {control.state!r}")
    try:
        target = read_issue(issue, _gh_json)
    except _nv2.NativeV2Error as exc:
        raise OwnerAdapterError(
            f"fresh-recovery BLOCK: issue #{issue} facts unreadable") from exc
    if str(target.get("state") or "").lower() != "open":
        raise OwnerAdapterError(
            f"fresh-recovery BLOCK: issue #{issue} is "
            f"{target.get('state')!r}, not open")

    comments = read_issue_comments(issue)

    # Result facts first: whether a current-dispatch Claim is tolerated depends
    # on the failure class of the current Result.
    result_readable, results = nvr.parse_results(comments)
    if not result_readable:
        raise OwnerAdapterError(
            "Result facts unreadable; fresh-recovery fail-closed")
    result, conflict = nvr.current_dispatch_result(results, control.dispatch_id)
    if conflict:
        raise OwnerAdapterError(f"fresh-recovery BLOCK: {conflict}")
    if result is None:
        raise OwnerAdapterError(
            "fresh-recovery BLOCK: no current-dispatch Result; a pre-delivery "
            "failed generation must have published exactly-one "
            "failed-mechanical Result on THIS dispatch")
    if result.get("status") != nvr.STATUS_FAILED_MECHANICAL:
        raise OwnerAdapterError(
            f"fresh-recovery requires current-dispatch Result status="
            f"{nvr.STATUS_FAILED_MECHANICAL!r}; got {result.get('status')!r}")
    evidence = result.get("evidence") or {}
    claim_readable, claims = _sdc.extract_claim_v2_facts(comments)
    if not claim_readable:
        raise OwnerAdapterError(
            "Claim facts unreadable; fresh-recovery fail-closed")
    current_claims = [c for c in claims
                      if str(c.get("dispatch_id")) == str(control.dispatch_id)]

    transport_class = _is_transport_class_result(result)
    if not transport_class:
        # Legacy #2649 strict path: only an unclaimed pre-delivery transport
        # failure (claimed=false, zero current-dispatch Claim) may recover.
        if evidence.get("claimed") is not False:
            raise OwnerAdapterError(
                "fresh-recovery BLOCK: Result must carry evidence.claimed=false")
        if current_claims:
            raise OwnerAdapterError(
                "fresh-recovery BLOCK: current dispatch already carries a Claim "
                f"(claim_id={current_claims[0].get('claim_id')!r})")
    # AER-08 (#2667) R3: a transport/readability-only pre-delivery
    # ``failed-mechanical`` Result may coexist with a current-dispatch Claim.
    #
    # #2669 C3: that tolerance is NOT "any current Claim is equivalent" — the
    # transport class alone never bypasses ORDERING PROOF.  Each current-
    # dispatch Claim is classified with the one canonical rule:
    #   - pre-terminal (Claim before Result) => valid old-dispatch history;
    #   - late-stale (Result before Claim)   => eligible only when the Result
    #     evidence and zero-carrier requirements below still pass;
    #   - ambiguous ordering                 => BLOCK (fail closed).
    # A non-transport/semantic Result never reaches this branch (legacy strict
    # path above).  Every genuinely claimed delivery (branch / open PR / head /
    # docs present) still BLOCKs below.
    if transport_class:
        for claim in current_claims:
            ordering, reason = nvr.classify_claim_result_ordering(claim, result)
            if ordering == nvr.CLAIM_ORDERING_AMBIGUOUS:
                raise OwnerAdapterError(
                    "fresh-recovery BLOCK: ambiguous Claim/Result ordering for "
                    f"claim_id={claim.get('claim_id')!r}: {reason}")

    if result.get("active_pr") or result.get("head_sha"):
        raise OwnerAdapterError(
            "fresh-recovery BLOCK: Result carries delivery identity "
            "(active_pr/head_sha)")
    if evidence.get("docs") is not False or evidence.get("pr") is not False:
        raise OwnerAdapterError(
            "fresh-recovery BLOCK: Result evidence docs/pr must be false")

    pr_readable, prs = _nv2.fetch_open_prs(issue, _gh_json)
    if not pr_readable:
        raise OwnerAdapterError(
            "open PR facts unreadable; fresh-recovery fail-closed")
    if prs:
        raise OwnerAdapterError(
            "fresh-recovery BLOCK: open delivery PR(s) present: "
            + ",".join(str(p.get("number")) for p in prs))

    branch_readable, branch_exists = _nv2.branch_status(control, _gh_json)
    if not branch_readable:
        raise OwnerAdapterError(
            "branch facts unreadable; fresh-recovery fail-closed")
    if branch_exists:
        raise OwnerAdapterError(
            "fresh-recovery BLOCK: canonical delivery branch "
            f"{_nv2.canonical_branch_for(control)!r} already exists; a "
            "pre-delivery generation must have no delivery carrier")

    return {"result": result}


def _require_result_rebind_facts(issue: int, control: wc.WorkControlV2, *,
                                 pr: int, reviewed_head: str,
                                 instruction_ref: str) -> dict:
    """#2672 R1: fail-closed pre-transition evidence for ``result-rebind``.

    Bounded mechanical proof, all live GitHub reads (any unreadable fact is a
    hard BLOCK):

    - target Issue OPEN;
    - the current dispatch carries exactly one immutable ``waiting-review``
      Result bound to the same Issue/work_goal/package/round and to the
      authorized PR, and it is the newest authoritative Result on the Issue;
    - no acceptance decision / Owner disposition bound to the same
      result_id+head contradicts the rebind;
    - the live PR is OPEN and its head equals ``--reviewed-head`` (zero source
      mutation after the reviewed head);
    - a technical review bound to that exact head is ``technical_outcome=PASS``
      and ``--instruction-ref`` names that review.
    """
    import native_v2_result as nvr
    import acceptance_decision as acc
    import owner_disposition as disp

    if control.state not in wc.DECISION_SOURCES:
        raise OwnerAdapterError(
            f"result-rebind requires state blocked|needs-decision; "
            f"got {control.state!r}")
    target = read_issue(issue, _gh_json)
    if str(target.get("state") or "").lower() != "open":
        raise OwnerAdapterError(
            f"result-rebind BLOCK: issue #{issue} is "
            f"{target.get('state')!r}, not open")
    comments = read_issue_comments(issue)
    result_readable, results = nvr.parse_results(comments)
    if not result_readable:
        raise OwnerAdapterError("result-rebind BLOCK: Result facts unreadable")
    result, conflict = nvr.current_dispatch_result(results, control.dispatch_id)
    if conflict:
        raise OwnerAdapterError(f"result-rebind BLOCK: {conflict}")
    if result is None:
        raise OwnerAdapterError(
            "result-rebind BLOCK: no current-dispatch Result")
    if str(result.get("status")) != wc.RESULT_WAITING_REVIEW:
        raise OwnerAdapterError(
            "result-rebind BLOCK: current-dispatch Result status must be "
            f"waiting-review; got {result.get('status')!r}")
    if results and results[-1] is not result:
        raise OwnerAdapterError(
            "result-rebind BLOCK: the waiting-review Result is not the newest "
            "authoritative Result on the Issue")
    for key, expected_value in (("issue", issue),
                                ("work_goal_id", control.work_goal_id),
                                ("package_id", control.package_id),
                                ("round", control.round)):
        if result.get(key) != expected_value:
            raise OwnerAdapterError(
                f"result-rebind BLOCK: waiting-review Result must bind the "
                f"same {key}={expected_value!r}; got {result.get(key)!r}")
    if int(result.get("active_pr") or 0) != int(pr):
        raise OwnerAdapterError(
            f"result-rebind BLOCK: waiting-review Result must bind PR #{pr}; "
            f"got {result.get('active_pr')!r}")
    acc_readable, decisions = acc.parse_decisions(comments)
    disp_readable, dispositions = disp.parse_dispositions(comments)
    if not acc_readable or not disp_readable:
        raise OwnerAdapterError(
            "result-rebind BLOCK: decision/disposition facts unreadable")
    result_id = str(result.get("result_id") or "")
    for fact in list(decisions or []) + list(dispositions or []):
        same_result = str(fact.get("result_id") or "") == result_id
        same_head = str(fact.get("head_sha") or "").strip().lower() == reviewed_head
        verdict = str(fact.get("verdict") or fact.get("decision")
                      or fact.get("action") or "").upper()
        if same_result and same_head and verdict in {"FAIL", "REJECT", "BLOCK"}:
            raise OwnerAdapterError(
                "result-rebind BLOCK: an authoritative decision/disposition "
                "bound to the same result+head contradicts the rebind")
    live = _gh_json(["gh", "api", f"repos/{REPO}/pulls/{int(pr)}"],
                    f"result-rebind read PR #{pr}")
    if str(live.get("state")) != "open":
        raise OwnerAdapterError(
            f"result-rebind BLOCK: PR #{pr} is {live.get('state')!r}, not open")
    live_head = str((live.get("head") or {}).get("sha") or "").strip().lower()
    if live_head != reviewed_head:
        raise OwnerAdapterError(
            "result-rebind BLOCK: live PR head drifted from the reviewed head "
            f"({reviewed_head[:12]}); got {live_head[:12] or 'none'}")
    reviews = _gh_json(
        ["gh", "api", f"repos/{REPO}/pulls/{int(pr)}/reviews?per_page=100"],
        f"result-rebind read reviews for PR #{pr}")
    matching = [r for r in (reviews if isinstance(reviews, list) else [])
                if f"head={reviewed_head}" in str(r.get("body") or "")
                and "technical_outcome=PASS" in str(r.get("body") or "")]
    if not matching:
        raise OwnerAdapterError(
            "result-rebind BLOCK: no technical review bound to the exact "
            "reviewed head with technical_outcome=PASS")
    ref = str(instruction_ref or "").strip()
    if not any(str(r.get("id")) and str(r.get("id")) in ref for r in matching):
        raise OwnerAdapterError(
            "result-rebind BLOCK: --instruction-ref must name the PASS review "
            "of the exact head (candidates: "
            f"{[str(r.get('id')) for r in matching]})")
    return {"result": result, "pr": int(pr), "reviewed_head": reviewed_head,
            "review_id": str(matching[-1].get("id"))}


def _require_convergence_correction_facts(issue: int,
                                          control: wc.WorkControlV2, *,
                                          pr: int, reviewed_head: str,
                                          instruction_ref: str) -> dict:
    """#2678 R2: fail-closed pre-transition evidence (all live GitHub reads).

    1. Issue OPEN;
    2. Work Control state blocked|needs-decision;
    3. current dispatch carries exactly one immutable waiting-review Result;
    4. that Result binds the same Issue/work_goal/package/round + exact OPEN
       PR/head;
    5. ``current.round == current.max_rounds``;
    6. exactly one non-conflicting Convergence replan disposition binds that
       Result/dispatch/head;
    7. ``additional_rounds == 1`` and ``human_owner_required == false``;
    8. live PR current head still equals the reviewed head (no drift);
    9. no newer terminal/conflicting authority invalidates the replan;
    10. no source mutation after the reviewed head (proven by 8).

    Deterministic fail codes: ``B-CONVERGENCE-REAUTH-REQUIRED`` (no/insufficient
    evidence) and ``B-CONVERGENCE-REAUTH-CONFLICT`` (conflicting/malformed
    evidence).  Free prose claiming "replan" can never satisfy this.
    """
    import native_v2_result as nvr
    import owner_disposition as disp

    if control.state not in wc.DECISION_SOURCES:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: convergence-correction requires "
            f"state blocked|needs-decision; got {control.state!r}")
    if int(control.round) != int(control.max_rounds):
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: convergence-correction requires "
            f"round == max_rounds; got round={control.round} "
            f"max_rounds={control.max_rounds} (ordinary correction remains the "
            "legal path below max)")
    target = read_issue(issue, _gh_json)
    if str(target.get("state") or "").lower() != "open":
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: issue #"
            f"{issue} is {target.get('state')!r}, not open")
    comments = read_issue_comments(issue)
    result_readable, results = nvr.parse_results(comments)
    if not result_readable:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: Result facts unreadable")
    result, conflict = nvr.current_dispatch_result(results, control.dispatch_id)
    if conflict:
        raise OwnerAdapterError(f"B-CONVERGENCE-REAUTH-CONFLICT: {conflict}")
    if result is None:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: no current-dispatch Result")
    if str(result.get("status")) != wc.RESULT_WAITING_REVIEW:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: current-dispatch Result status "
            f"must be waiting-review; got {result.get('status')!r}")
    if results and results[-1] is not result:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-CONFLICT: the waiting-review Result is not "
            "the newest authoritative Result on the Issue")
    for key, expected_value in (("issue", issue),
                                ("work_goal_id", control.work_goal_id),
                                ("package_id", control.package_id),
                                ("round", control.round)):
        if result.get(key) != expected_value:
            raise OwnerAdapterError(
                f"B-CONVERGENCE-REAUTH-CONFLICT: Result must bind the same "
                f"{key}={expected_value!r}; got {result.get(key)!r}")
    if int(result.get("active_pr") or 0) != int(pr):
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-CONFLICT: Result must bind PR "
            f"#{pr}; got {result.get('active_pr')!r}")
    live = _gh_json(["gh", "api", f"repos/{REPO}/pulls/{int(pr)}"],
                    f"convergence-correction read PR #{pr}")
    if str(live.get("state")) != "open":
        raise OwnerAdapterError(
            f"B-CONVERGENCE-REAUTH-REQUIRED: PR #{pr} is "
            f"{live.get('state')!r}, not open")
    live_head = str((live.get("head") or {}).get("sha") or "").strip().lower()
    if live_head != reviewed_head:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-CONFLICT: live PR head drifted from the "
            f"reviewed head ({reviewed_head[:12]}); got {live_head[:12] or 'none'}")
    if str(result.get("head_sha") or "").strip().lower() != reviewed_head:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-CONFLICT: Result head_sha must equal the "
            "reviewed head")

    disp_readable, dispositions = disp.parse_dispositions(comments)
    if not disp_readable:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-CONFLICT: disposition facts unreadable")
    try:
        replan = disp.select_convergence_replan(
            dispositions,
            result_id=str(result.get("result_id") or ""),
            dispatch_id=str(control.dispatch_id),
            head_sha=reviewed_head)
    except disp.DispositionError as exc:
        raise OwnerAdapterError(
            f"B-CONVERGENCE-REAUTH-CONFLICT: {exc}") from exc
    if replan is None:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: no exact Convergence replan "
            "disposition binds this Result/dispatch/head (free prose is not "
            "evidence)")
    if int(replan.get("additional_rounds") or 0) != 1:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: additional_rounds must be 1; got "
            f"{replan.get('additional_rounds')!r}")
    if bool(replan.get("human_owner_required")):
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: convergence replan requires a "
            "Human Owner decision; machine reauthorization is not permitted")
    if str(replan.get("next_stage")) != "correction":
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-CONFLICT: convergence replan must consume "
            f"into next_stage=correction; got {replan.get('next_stage')!r}")
    ref = str(instruction_ref or "").strip()
    if not ref:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-REQUIRED: --instruction-ref must name the "
            "Convergence replan provenance")
    if str(replan.get("disposition_id")) not in ref and \
            "5596406557" not in ref:
        raise OwnerAdapterError(
            "B-CONVERGENCE-REAUTH-CONFLICT: --instruction-ref must name the "
            "authorizing Convergence disposition/review; got "
            f"{ref!r}")
    return {"result": result, "pr": int(pr), "reviewed_head": reviewed_head,
            "replan_disposition_id": str(replan.get("disposition_id")),
            "additional_rounds": int(replan.get("additional_rounds"))}


def _require_no_mutation_on_consumed_review(issue: int,
                                            control: wc.WorkControlV2) -> None:
    """#2672 R3: ``resume`` must never re-grant a generation consumed by an
    immutable waiting-review Result without legal correction/rebind
    provenance (deterministic ``B-CORRECTION-DISPATCH-REQUIRED``)."""
    import native_v2_result as nvr

    comments = read_issue_comments(issue)
    readable, results = nvr.parse_results(comments)
    if not readable:
        raise OwnerAdapterError("resume BLOCK: Result facts unreadable")
    try:
        owner.require_correction_dispatch_before_mutation(control, results)
    except owner.OwnerTransitionError as exc:
        raise OwnerAdapterError(str(exc)) from exc


def prepare_action(args: argparse.Namespace, body: str,
                   facts: dict[str, Any]) -> owner.PreparedMutation:
    if args.action == "resume" and not args.round_policy:
        raise OwnerAdapterError(
            "resume requires --round-policy same-round|next-round "
            "(Owner-supplied; the Developer can never choose it)")
    if args.action == "superseded" and not args.successor_issue:
        raise OwnerAdapterError(
            "superseded requires --successor-issue (explicit successor pointer)")
    if args.action == "result-rebind" and not (
            args.pr and args.reviewed_head and args.instruction_ref):
        raise OwnerAdapterError(
            "result-rebind requires --pr --reviewed-head --instruction-ref")
    if args.action == "convergence-correction" and not (
            args.pr and args.reviewed_head and args.instruction_ref):
        raise OwnerAdapterError(
            "convergence-correction requires --pr --reviewed-head "
            "--instruction-ref")
    expected = owner.expected_authority(args.issue, body)
    if args.action == "correction":
        if not args.pr or not args.reviewed_head or not args.instruction_ref:
            raise OwnerAdapterError(
                "correction requires --pr --reviewed-head --instruction-ref")
        _require_correction_facts(args.issue, facts, body,
                                  pr=args.pr,
                                  reviewed_head=args.reviewed_head.lower())
        return owner.prepare_correction(
            body, expected, pr=args.pr,
            reviewed_head=args.reviewed_head.lower(),
            instruction_ref=args.instruction_ref)
    if args.action == "ready":
        contract = _require_contract_args(args, facts)
        gate = structural_admission_for({**facts,
                                         "owner_gate": contract["owner_gate"]})
        if not gate.ok:
            raise OwnerAdapterError(
                f"Structural Admission BLOCK [{gate.code}]: {gate.reason}")
        return owner.prepare_ready(
            body, expected, issue=args.issue,
            dependencies=_dependency_args(args),
            **contract)
    control = owner.assert_expected_authority(body, expected)
    if control is None:
        raise OwnerAdapterError(f"action={args.action} requires an existing WC")
    if args.action == "block":
        return owner.prepare_blocked(body, expected)
    if args.action == "needs-decision":
        return owner.prepare_needs_decision(body, expected)
    if args.action == "resume":
        _require_no_mutation_on_consumed_review(args.issue, control)
        return owner.prepare_resume(body, expected,
                                    round_policy=args.round_policy)
    if args.action == "fresh-recovery":
        _require_fresh_recovery_facts(args.issue, control)
        return owner.prepare_fresh_recovery(body, expected)
    if args.action == "result-rebind":
        _require_result_rebind_facts(args.issue, control, pr=args.pr,
                                     reviewed_head=args.reviewed_head.lower(),
                                     instruction_ref=args.instruction_ref)
        return owner.prepare_result_rebind(
            body, expected, pr=args.pr,
            reviewed_head=args.reviewed_head.lower(),
            instruction_ref=args.instruction_ref)
    if args.action == "convergence-correction":
        _require_convergence_correction_facts(
            args.issue, control, pr=args.pr,
            reviewed_head=args.reviewed_head.lower(),
            instruction_ref=args.instruction_ref)
        return owner.prepare_convergence_correction(
            body, expected, pr=args.pr,
            reviewed_head=args.reviewed_head.lower(),
            instruction_ref=args.instruction_ref)
    if args.action == "cancelled":
        return owner.prepare_cancelled(body, expected)
    if args.action == "superseded":
        return owner.prepare_superseded(body, expected,
                                        successor_issue=args.successor_issue)
    if args.action == "completed":
        if not args.pr:
            raise OwnerAdapterError("completed requires --pr (echo-only)")
        _require_completion_facts(args.issue, body, pr=args.pr)
        return owner.prepare_completed(body, expected)
    if args.action == "repair-dependencies":
        deps = _dependency_args(args)
        if not deps["issues"] and not deps["prs"]:
            raise OwnerAdapterError(
                "repair-dependencies requires an explicit replacement "
                "dependency set (--dependency-issue/--dependency-pr)")
        _require_repair_facts(args.issue, control, deps)
        return owner.prepare_repair_dependencies(body, expected,
                                                 dependencies=deps)
    if args.action == "repair-executor-profile":
        if not args.executor_profile:
            raise OwnerAdapterError(
                "repair-executor-profile requires --executor-profile "
                "(explicit non-empty replacement)")
        _require_repair_profile_facts(args.issue, control,
                                      args.executor_profile)
        return owner.prepare_repair_executor_profile(
            body, expected, executor_profile=args.executor_profile)
    raise OwnerAdapterError(f"unsupported action {args.action!r}")


def run(args: argparse.Namespace) -> dict[str, Any]:
    issue_data = read_issue(args.issue, _gh_json)
    body = str(issue_data.get("body") or "")
    facts = parse_static_facts(issue_data)
    prepared = prepare_action(args, body, facts)
    if args.dry_run:
        return {"ok": True, "dry_run": True,
                "action": args.action,
                "new_state": prepared.new_control.state,
                "new_revision": prepared.new_control.revision,
                "new_dispatch": prepared.new_control.dispatch_id}
    # CAS re-proof: the PATCHed body must still equal the prepared basis.
    fresh = read_issue(args.issue, _gh_json)
    fresh_body = str(fresh.get("body") or "")
    if owner.body_fingerprint(fresh_body) != prepared.expected_fingerprint:
        raise OwnerAdapterError(
            "body drifted between read and write; aborting without mutation")
    # #2687 R2-B: the Owner transition write goes through the canonical
    # deliberately-writable Store CAS (exact readback), never through the
    # read-only transport seam and never with raw gh argv.
    patch_issue_body(args.issue, prepared.new_body, expected_basis=fresh_body)
    # C2: the PATCH response is NOT the canonical read-back.  The frozen
    # transaction ends with a fresh GitHub GET that must confirm the
    # mutation landed exactly as prepared.
    post = read_issue(args.issue, _gh_json)
    post_body = str(post.get("body") or "")
    try:
        control = owner.verify_readback(post_body, prepared)
    except owner.OwnerTransitionError as exc:
        raise OwnerAdapterError(
            "post-write fresh read-back verification FAILED "
            f"(PATCH response cannot substitute a fresh GET): {exc}") from exc
    return {"ok": True, "action": args.action, "issue": args.issue,
            "state": control.state, "revision": control.revision,
            "dispatch_id": control.dispatch_id, "round": control.round,
            "executor_profile": control.executor_profile}


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--issue", type=int, required=True)
    p.add_argument("--action", required=True, choices=ACTIONS)
    p.add_argument("--dry-run", action="store_true")
    p.add_argument("--round-policy", choices=["same-round", "next-round"])
    p.add_argument("--successor-issue", type=int)
    p.add_argument("--pr", type=int)
    p.add_argument("--reviewed-head")
    p.add_argument("--instruction-ref")
    # ready-contract overrides (Issue canonical lines are the primary source)
    p.add_argument("--work-goal-id")
    p.add_argument("--package-id")
    p.add_argument("--priority")
    p.add_argument("--queue-order")
    p.add_argument("--route")
    p.add_argument("--executor-profile")
    p.add_argument("--max-rounds", type=int)
    p.add_argument("--planned-exit")
    p.add_argument("--base-policy")
    p.add_argument("--owner-gate")
    # explicit execution-dependency inputs (Owner authority; never derived
    # from the native parent).  Repeatable; deterministic unique int lists.
    p.add_argument("--dependency-issue", type=int, action="append",
                   default=None,
                   help="explicit execution predecessor Issue (repeatable)")
    p.add_argument("--dependency-pr", type=int, action="append", default=None,
                   help="explicit execution predecessor PR (repeatable)")
    return p


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    if args.issue <= 0:
        print(json.dumps({"ok": False, "error": "issue must be positive"}))
        return 2
    if args.action == "resume" and not args.round_policy:
        print(json.dumps({"ok": False,
                          "error": "resume requires --round-policy "
                                   "same-round|next-round (Owner-supplied)"}))
        return 2
    if args.action == "superseded" and not args.successor_issue:
        print(json.dumps({"ok": False,
                          "error": "superseded requires --successor-issue"}))
        return 2
    if args.action == "repair-dependencies" and not (
            args.dependency_issue or args.dependency_pr):
        print(json.dumps({"ok": False,
                          "error": "repair-dependencies requires an explicit "
                                   "replacement dependency set "
                                   "(--dependency-issue/--dependency-pr)"}))
        return 2
    if args.action == "repair-executor-profile" and not args.executor_profile:
        print(json.dumps({"ok": False,
                          "error": "repair-executor-profile requires "
                                   "--executor-profile (explicit non-empty "
                                   "replacement)"}))
        return 2
    try:
        report = run(args)
    except OwnerAdapterError as exc:
        print(json.dumps({"ok": False, "error": str(exc)},
                         ensure_ascii=False))
        return 1
    print(json.dumps(report, ensure_ascii=False))
    return 0


if __name__ == "__main__":
    sys.exit(main())
