"""Focused tests for the unified Workspace/Branch Entry Gate (#2333).

Acceptance matrix coverage (Issue #2333 cases 1..10) over a PRODUCTION-SHAPED
git fixture (bare origin + clones; real ``collect_workspace_facts`` runs), plus
pure-fact decision tests for scenarios that cannot be mechanically staged
without GitHub write access.
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))

from agent_governance.runtime_gate import (  # noqa: E402
    ACTION_ENTER_TASK,
    ActionRequest,
    GitHubWorkStateResolver,
    WorkState,
    compute_request_fingerprint,
    compute_state_fingerprint,
    evaluate_enter_task,
    require_gate_receipt,
    resolve_runtime_gate,
    RuntimeGateBlocked,
)
from agent_governance import workspace_entry  # noqa: E402
from agent_governance.workspace_entry import (  # noqa: E402
    GATE_OK,
    EXECUTOR_CAPACITY_UNAVAILABLE,
    EXECUTOR_WORKSPACE_READY,
    WORKSPACE_DIRTY,
    INCOMPLETE_GIT_OPERATION,
    CONTROL_PLANE_BASELINE_MISMATCH,
    EXECUTOR_IDENTITY_ABSENT,
    PROVISIONING_SURFACE_ABSENT,
    GATE151,
    GATE152,
    GATE153,
    GATE154,
    GATE155,
    GATE156,
    GATE157,
    GATE158,
    WS_MODE_EXTERNAL_WORKTREE,
    WS_MODE_PRIMARY,
    WS_PHASE_PLAN,
    WS_PHASE_PRE_WRITE,
    WorkspaceEntryCollectError,
    WorkspaceFacts,
    collect_workspace_facts,
    compute_workspace_facts_fingerprint,
    evaluate_workspace_entry,
    evaluate_executor_readiness,
)


def _git(args: list[str], cwd: str | Path | None = None) -> subprocess.CompletedProcess:
    proc = subprocess.run(
        ["git"] + args, cwd=str(cwd) if cwd else None,
        capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    assert proc.returncode == 0, f"git {args} failed: {proc.stderr}"
    return proc


@pytest.fixture(scope="module")
def prod_repo(tmp_path_factory: pytest.TempPathFactory) -> dict:
    """Bare origin with one commit on ``main`` plus one clean clone."""
    base = tmp_path_factory.mktemp("entry-gate-prod")
    origin = base / "origin.git"
    _git(["init", "--bare", "--initial-branch=main", str(origin)])
    work = base / "work-primary"
    _git(["clone", str(origin), str(work)])
    seed = work / "seed.txt"
    seed.write_text("seed\n", encoding="utf-8")
    _git(["-C", str(work), "add", "seed.txt"])
    _git(["-C", str(work), "-c", "user.name=t", "-c", "user.email=t@e.x",
          "commit", "-m", "seed"])
    _git(["-C", str(work), "push", "origin", "main"])
    sha = _git(["-C", str(work), "rev-parse", "HEAD"]).stdout.strip()
    return {"base": base, "origin": str(origin), "primary": str(work),
            "main_sha": sha}


def _clone(prod_repo: dict, name: str) -> str:
    target = Path(prod_repo["base"]) / name
    if not target.exists():
        _git(["clone", prod_repo["origin"], str(target)])
    return str(target)


CANONICAL = "chore/task-entry-2333"


# ---------------------------------------------------------------------------
# Case 1: correct repo + clean primary + fresh base + canonical branch => PASS
# ---------------------------------------------------------------------------
def test_case1_canonical_prewrite_allows(prod_repo: dict) -> None:
    work = _clone(prod_repo, "case1")
    _git(["-C", work, "checkout", "-b", CANONICAL])
    facts = collect_workspace_facts(work)
    d = evaluate_workspace_entry(
        facts, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert d["ok"] and d["code"] == GATE_OK
    assert d["evidence"]["facts"]["current_branch"] == CANONICAL


# ---------------------------------------------------------------------------
# Case 2: clean primary on default/main, plan phase => entry plan PASS
# ---------------------------------------------------------------------------
def test_case2_default_main_plan_pass_with_required_switch(prod_repo: dict) -> None:
    work = _clone(prod_repo, "case2")
    facts = collect_workspace_facts(work)
    d = evaluate_workspace_entry(
        facts, phase=WS_PHASE_PLAN, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert d["ok"]
    assert d["evidence"]["required_action"] == \
        "create-and-switch-to-canonical-task-branch-before-first-tracked-write"


# ---------------------------------------------------------------------------
# Case 3: default/main directly preparing a tracked write => BLOCK
# ---------------------------------------------------------------------------
def test_case3_default_main_prewrite_blocks(prod_repo: dict) -> None:
    work = _clone(prod_repo, "case3")
    facts = collect_workspace_facts(work)
    d = evaluate_workspace_entry(
        facts, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert not d["ok"] and d["code"] == GATE152


# ---------------------------------------------------------------------------
# Case 4: current branch belongs to another active Issue/PR => BLOCK
# ---------------------------------------------------------------------------
def test_case4_foreign_open_pr_head_blocks(prod_repo: dict) -> None:
    work = _clone(prod_repo, "case4")
    foreign = "fix/some-other-open-pr"
    _git(["-C", work, "checkout", "-b", foreign])
    facts = collect_workspace_facts(work)
    d = evaluate_workspace_entry(
        facts, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL,
        other_open_pr_head_branches=(foreign,))
    assert not d["ok"] and d["code"] == GATE153


# ---------------------------------------------------------------------------
# Case 5: shared workspace with another task's uncommitted delta => BLOCK
# ---------------------------------------------------------------------------
def test_case5_shared_dirty_workspace_blocks(prod_repo: dict) -> None:
    work = _clone(prod_repo, "case5")
    (Path(work) / "old-task-scratch.txt").write_text("leftover\n", encoding="utf-8")
    (Path(work) / "seed.txt").write_text("modified-by-old-task\n", encoding="utf-8")
    facts = collect_workspace_facts(work)
    d = evaluate_workspace_entry(
        facts, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert not d["ok"] and d["code"] == GATE154
    assert d["evidence"]["untracked_count"] == 1
    assert d["evidence"]["tracked_dirty_count"] == 1


# ---------------------------------------------------------------------------
# Case 6: unknown dirty primary + valid isolation reason + safe external
# worktree => isolation path PASS
# ---------------------------------------------------------------------------
def test_case6_isolation_path_allows(prod_repo: dict) -> None:
    primary = _clone(prod_repo, "case6-primary")
    (Path(primary) / "unknown-user-file.txt").write_text("?\n", encoding="utf-8")
    wt = _clone(prod_repo, "case6-worktree")
    # The isolated external workspace must itself reach the canonical task
    # branch BEFORE the first tracked write (rule holds in every mode).
    _git(["-C", wt, "checkout", "-b", CANONICAL])
    facts_primary = collect_workspace_facts(primary)
    facts_wt = collect_workspace_facts(wt)

    blocked = evaluate_workspace_entry(
        facts_primary, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert not blocked["ok"] and blocked["code"] == GATE154

    no_reason = evaluate_workspace_entry(
        facts_wt, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_EXTERNAL_WORKTREE,
        canonical_branch=CANONICAL)
    assert not no_reason["ok"] and no_reason["code"] == GATE154

    allowed = evaluate_workspace_entry(
        facts_wt, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_EXTERNAL_WORKTREE,
        canonical_branch=CANONICAL,
        isolation_reason="primary carries unattributable unknown user state")
    assert allowed["ok"] and allowed["code"] == GATE_OK


def _branch_of(repo: str) -> str:
    return _git(["-C", repo, "rev-parse", "--abbrev-ref", "HEAD"]).stdout.strip()


# ---------------------------------------------------------------------------
# Case 7: stale remote base => BLOCK before write
# ---------------------------------------------------------------------------
def test_case7_stale_base_blocks(prod_repo: dict) -> None:
    other = _clone(prod_repo, "case7-pusher")
    task = _clone(prod_repo, "case7-task")
    _git(["-C", task, "checkout", "-b", CANONICAL])
    # A third party advances origin/main AFTER the task branched off.
    (Path(other) / "advance.txt").write_text("later\n", encoding="utf-8")
    _git(["-C", other, "add", "advance.txt"])
    _git(["-C", other, "-c", "user.name=t", "-c", "user.email=t@e.x",
          "commit", "-m", "advance"])
    _git(["-C", other, "push", "origin", "main"])

    facts = collect_workspace_facts(task)
    # The fresh remote SHA is unknown to this local clone (no fetch yet):
    # containment cannot be PROVEN => undetermined counts as stale (fail-closed).
    assert facts.main_is_ancestor_of_head is not True
    d = evaluate_workspace_entry(
        facts, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert not d["ok"] and d["code"] == GATE155


# ---------------------------------------------------------------------------
# Case 8: repo-internal nested worktree => BLOCK
# ---------------------------------------------------------------------------
def test_case8_nested_worktree_blocks(prod_repo: dict) -> None:
    work = _clone(prod_repo, "case8")
    _git(["-C", work, "worktree", "add", "nested-wt", "-b", "nested-b"])
    facts = collect_workspace_facts(work)
    assert facts.nested_worktree_paths
    d = evaluate_workspace_entry(
        facts, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert not d["ok"] and d["code"] == GATE156


# ---------------------------------------------------------------------------
# Case 9: same-task canonical recovery => reuse/resume, no second branch
# ---------------------------------------------------------------------------
def test_case9_canonical_recovery_reuse(prod_repo: dict) -> None:
    work = _clone(prod_repo, "case9")
    _git(["-C", work, "checkout", "-b", CANONICAL])
    facts_on_canonical = collect_workspace_facts(work)
    d_resume = evaluate_workspace_entry(
        facts_on_canonical, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert d_resume["ok"] and d_resume["evidence"]["resume_or_reuse"] is True

    # Same task resuming after switching away (plan phase): switch-back plan.
    _git(["-C", work, "checkout", "main"])
    facts_back_on_main = collect_workspace_facts(work)
    assert facts_back_on_main.current_branch == "main"
    d_plan = evaluate_workspace_entry(
        facts_back_on_main, phase=WS_PHASE_PLAN, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    assert d_plan["ok"]

    # Pre-write while on a non-canonical legacy task branch still BLOCKs.
    d_prewrite_wrong = evaluate_workspace_entry(
        facts_on_canonical, phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL, other_active_task_branches=(CANONICAL,))
    assert not d_prewrite_wrong["ok"] and d_prewrite_wrong["code"] == GATE157


# ---------------------------------------------------------------------------
# Pure-fact edge decisions (no mechanical staging possible without GitHub).
# ---------------------------------------------------------------------------
def _facts(**kw) -> WorkspaceFacts:
    base = dict(
        repo_root="r:/repo", current_branch=CANONICAL, detached_head=False,
        tracked_dirty=(), untracked=(), remote_main_sha="a" * 40,
        main_is_ancestor_of_head=True, nested_worktree_paths=(),
    )
    base.update(kw)
    return WorkspaceFacts(**base)


def test_edge_missing_facts_block() -> None:
    d = evaluate_workspace_entry(None, phase=WS_PHASE_PRE_WRITE,
                                 mode=WS_MODE_PRIMARY,
                                 canonical_branch=CANONICAL)
    assert not d["ok"] and d["code"] == GATE151


def test_edge_invalid_phase_mode_block() -> None:
    d_phase = evaluate_workspace_entry(_facts(), phase="mid-write",
                                       mode=WS_MODE_PRIMARY,
                                       canonical_branch=CANONICAL)
    d_mode = evaluate_workspace_entry(_facts(), phase=WS_PHASE_PLAN,
                                      mode="shared", canonical_branch=CANONICAL)
    assert d_phase["code"] == GATE151 and d_mode["code"] == GATE151


def test_edge_detached_head_blocks() -> None:
    f = _facts(current_branch="HEAD", detached_head=True)
    for phase in (WS_PHASE_PLAN, WS_PHASE_PRE_WRITE):
        d = evaluate_workspace_entry(f, phase=phase, mode=WS_MODE_PRIMARY,
                                     canonical_branch=CANONICAL)
        assert not d["ok"] and d["code"] == GATE158


def test_edge_unknown_ancestor_fail_closed() -> None:
    f = _facts(main_is_ancestor_of_head=None)
    d = evaluate_workspace_entry(f, phase=WS_PHASE_PRE_WRITE,
                                 mode=WS_MODE_PRIMARY,
                                 canonical_branch=CANONICAL)
    assert not d["ok"] and d["code"] == GATE155


def test_edge_two_active_identities_block() -> None:
    f = _facts()
    d = evaluate_workspace_entry(f, phase=WS_PHASE_PRE_WRITE,
                                 mode=WS_MODE_PRIMARY,
                                 canonical_branch=CANONICAL,
                                 other_active_task_branches=(CANONICAL,))
    assert not d["ok"] and d["code"] == GATE157


def test_edge_unbound_current_branch_no_canonical() -> None:
    f = _facts()
    d = evaluate_workspace_entry(f, phase=WS_PHASE_PRE_WRITE,
                                 mode=WS_MODE_PRIMARY, canonical_branch=None)
    assert not d["ok"] and d["code"] == GATE158


def test_collector_not_a_repo(tmp_path: Path) -> None:
    plain = tmp_path / "plain"
    plain.mkdir()
    with pytest.raises(WorkspaceEntryCollectError):
        collect_workspace_facts(str(plain))


def test_collector_offline_remote_fails_closed(tmp_path: Path) -> None:
    origin = tmp_path / "offline-origin.git"
    _git(["init", "--bare", "--initial-branch=main", str(origin)])
    work = tmp_path / "offline-work"
    _git(["clone", str(origin), str(work)])
    with pytest.raises(WorkspaceEntryCollectError):
        collect_workspace_facts(str(work))  # no commits pushed yet: unreadable


# ---------------------------------------------------------------------------
# Runtime-gate wiring: dispatch, fingerprint binding, receipts (case 10)
# ---------------------------------------------------------------------------
def _ws(**kw) -> WorkState:
    defaults: dict = {
        "issue": 2333, "status": "active", "max_rounds": 2,
        "canonical_branch": CANONICAL,
    }
    defaults.update(kw)
    return WorkState(**defaults)


def test_gate_dispatch_enter_task_allow_and_receipt() -> None:
    ws = _ws()
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY,
                        workspace_facts=_facts())
    receipt = resolve_runtime_gate(req, ws)
    assert receipt.ok and receipt.code == GATE_OK
    payload = json.loads(json.dumps(receipt.as_dict()))
    assert payload["decision"]["evidence"]["resume_or_reuse"] is True
    # F4 binding: the ALLOW receipt is bound to the live canonical state.
    assert receipt.state_fingerprint
    assert receipt.active_branch is None  # no active branch claimed yet


def test_gate_dispatch_missing_facts_block() -> None:
    ws = _ws()
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY)
    d = evaluate_enter_task(ws, req)
    assert not d.ok and d.code == GATE151


def test_gate_dispatch_collection_error_block() -> None:
    ws = _ws()
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY,
                        workspace_facts_error="not a git repository")
    d = evaluate_enter_task(ws, req)
    assert not d.ok and d.code == GATE151
    assert "collection failed" in d.reason


def test_receipt_fingerprint_binds_entry_selectors() -> None:
    a = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                      workspace_phase=WS_PHASE_PLAN,
                      workspace_mode=WS_MODE_PRIMARY,
                      workspace_facts=_facts())
    b = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                      workspace_phase=WS_PHASE_PRE_WRITE,
                      workspace_mode=WS_MODE_PRIMARY,
                      workspace_facts=_facts())
    assert compute_request_fingerprint(a) != compute_request_fingerprint(b)


def test_evaluate_enter_task_consume_context_case1_flow() -> None:
    """Self-discovery handoff consumption shape: facts in, decision out."""
    raw = evaluate_workspace_entry(
        _facts(), phase=WS_PHASE_PRE_WRITE, mode=WS_MODE_PRIMARY,
        canonical_branch=CANONICAL)
    ws = _ws()
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY,
                        workspace_facts=_facts())
    d = evaluate_enter_task(ws, req)
    assert raw["ok"] is True
    assert d.ok and d.code == raw["code"]


# ---------------------------------------------------------------------------
# B1 (Review 5039579330): production occupancy wiring. GATE153/GATE157 are fed
# from resolver-produced WorkState fields (live remote PR/branch channels),
# never from caller injection at the evaluator boundary.
# ---------------------------------------------------------------------------
def _fake_gh_resolver(open_prs: list[dict], issue_data: dict,
                      issue_comments: list[dict]):
    def gh(cmd: list[str]) -> tuple[int, str, str]:
        target = cmd[2] if len(cmd) > 2 else ""
        if "pulls?state=open" in target:
            return 0, json.dumps(open_prs), ""
        if target.endswith(f"/issues/{2333}"):
            return 0, json.dumps(issue_data), ""
        if f"/issues/{2333}/comments" in target:
            return 0, json.dumps(issue_comments), ""
        return 1, "", f"unexpected gh call: {target}"

    return gh


def _fake_git(head_branch: str, remote_heads: list[str],
              fail_remote: bool = False):
    def git(cmd: list[str]) -> tuple[int, str, str]:
        joined = " ".join(cmd)
        if "rev-parse --abbrev-ref HEAD" in joined:
            return 0, head_branch, ""
        if "ls-remote --heads origin" in joined:
            if fail_remote:
                return 128, "", "network unreachable (injected)"
            body = "".join(
                f"{'b' * 40}\trefs/heads/{name}\n" for name in remote_heads)
            return 0, body, ""
        return 1, "", f"unexpected git call: {joined}"

    return git


_ISSUE_MIN = {"state": "open", "body": "# t\n"}


def test_b1_resolver_fills_foreign_occupancy_fields() -> None:
    """Live channels populate competing-occupancy facts on the WorkState."""
    resolver = GitHubWorkStateResolver(
        gh_cmd=_fake_gh_resolver(
            open_prs=[{"head": {"ref": "fix/other-open-pr"}},
                      {"head": {"ref": CANONICAL}}],
            issue_data=_ISSUE_MIN, issue_comments=[]),
        git_cmd=_fake_git(
            "main", ["main", CANONICAL, "chore/inflight-other", "fix/other-open-pr"]),
        canonical_branch=CANONICAL,
    )
    ws = resolver.resolve(issue=2333)
    # own set = {CANONICAL} (canonical binding); open foreign PR heads exclude it;
    # remote heads without open PRs and outside own set are foreign tasks.
    assert ws.foreign_open_pr_head_branches == ("fix/other-open-pr",)
    assert ws.foreign_task_branches == ("chore/inflight-other",)
    assert ws.occupancy_source_error is None


def test_b1_production_dispatch_blocks_foreign_pr_head() -> None:
    ws = _ws(foreign_open_pr_head_branches=("fix/other-open-pr",))
    f = _facts(current_branch="fix/other-open-pr")
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY,
                        workspace_facts=f)
    d = evaluate_enter_task(ws, req)
    assert not d.ok and d.code == GATE153


def test_b1_production_dispatch_blocks_foreign_inflight_task_branch() -> None:
    ws = _ws(foreign_task_branches=("chore/inflight-other",))
    f = _facts(current_branch="chore/inflight-other")
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY,
                        workspace_facts=f)
    d = evaluate_enter_task(ws, req)
    assert not d.ok and d.code == GATE157


def test_b1_own_canonical_branch_is_never_foreign() -> None:
    ws = _ws(foreign_open_pr_head_branches=(), foreign_task_branches=())
    f = _facts()
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY,
                        workspace_facts=f)
    d = evaluate_enter_task(ws, req)
    assert d.ok and d.code == GATE_OK


def test_b1_occupancy_read_failure_blocks_entry_fail_closed() -> None:
    ws = _ws(occupancy_source_error="open PR heads unreadable: injected")
    req = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                        workspace_phase=WS_PHASE_PRE_WRITE,
                        workspace_mode=WS_MODE_PRIMARY,
                        workspace_facts=_facts())
    d = evaluate_enter_task(ws, req)
    assert not d.ok and d.code == GATE151
    assert "occupancy" in d.reason


def test_b1_occupancy_failure_is_enter_task_scoped() -> None:
    """Occupancy read failure must NOT poison other actions (e.g. create-branch)."""
    from agent_governance.runtime_gate import (
        ACTION_CREATE_BRANCH,
        evaluate_create_branch,
    )
    ws = _ws(occupancy_source_error="open PR heads unreadable")
    d = evaluate_create_branch(
        ws, ActionRequest(action=ACTION_CREATE_BRANCH, target_branch=CANONICAL))
    assert d.ok


def test_b1_occupancy_state_changes_invalidate_fingerprint() -> None:
    """A competing PR/task appearing changes the canonical state fingerprint."""
    ws_clean = _ws()
    ws_occupied = _ws(foreign_open_pr_head_branches=("fix/other-open-pr",))
    assert compute_state_fingerprint(ws_clean) != compute_state_fingerprint(ws_occupied)


# ---------------------------------------------------------------------------
# B2 (Review 5039579330): workspace-facts freshness binding. An ALLOW receipt
# never survives a branch/dirty/base/HEAD change (negative regression).
# ---------------------------------------------------------------------------
def _receipt(scene: WorkspaceFacts):
    ws = _ws()
    req = ActionRequest(
        action=ACTION_ENTER_TASK, issue=2333,
        workspace_phase=WS_PHASE_PRE_WRITE, workspace_mode=WS_MODE_PRIMARY,
        workspace_facts=scene,
        workspace_facts_fingerprint=compute_workspace_facts_fingerprint(
            scene, canonical_binding=CANONICAL))
    return resolve_runtime_gate(req, ws), req


def test_b2_fingerprint_reacts_to_every_scene_dimension() -> None:
    base = _facts()
    fp0 = compute_workspace_facts_fingerprint(base, canonical_binding=CANONICAL)
    variants = [
        _facts(current_branch="other/branch"),
        _facts(tracked_dirty=("m file.txt",)),
        _facts(untracked=("new.txt",)),
        _facts(remote_main_sha="b" * 40),
        _facts(head_sha="c" * 40),
        _facts(nested_worktree_paths=("nested",)),
        _facts(main_is_ancestor_of_head=False),
    ]
    for variant in variants:
        assert compute_workspace_facts_fingerprint(
            variant, canonical_binding=CANONICAL) != fp0, variant
    # Rebinding the same scene is a different freshness identity as well.
    assert compute_workspace_facts_fingerprint(
        base, canonical_binding="chore/other") != fp0


def test_b2_request_fingerprint_binds_scene() -> None:
    a = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                      workspace_phase=WS_PHASE_PRE_WRITE,
                      workspace_mode=WS_MODE_PRIMARY,
                      workspace_facts_fingerprint="sha256:scene-a")
    b = ActionRequest(action=ACTION_ENTER_TASK, issue=2333,
                      workspace_phase=WS_PHASE_PRE_WRITE,
                      workspace_mode=WS_MODE_PRIMARY,
                      workspace_facts_fingerprint="sha256:scene-b")
    assert compute_request_fingerprint(a) != compute_request_fingerprint(b)


def test_b2_receipt_carries_scene_binding_roundtrip() -> None:
    receipt, _req = _receipt(_facts())
    assert receipt.workspace_facts_fingerprint and \
        receipt.workspace_facts_fingerprint.startswith("sha256:")
    payload = receipt.as_dict()
    assert payload["workspace_facts_fingerprint"] == \
        receipt.workspace_facts_fingerprint


def test_b2_receipt_accepts_same_scene_rejects_changed_scene() -> None:
    receipt, _req = _receipt(_facts())
    # Same scene -> receipt stays trustworthy.
    assert require_gate_receipt(
        receipt, context="unit", current_workspace_facts=_facts(),
        current_workspace_binding=CANONICAL) is receipt


def test_b2_stale_scene_dirty_rejected() -> None:
    receipt, _req = _receipt(_facts())
    dirtier = _facts(untracked=("late-file.txt",))
    with pytest.raises(RuntimeGateBlocked) as excinfo:
        require_gate_receipt(receipt, context="unit",
                             current_workspace_facts=dirtier,
                             current_workspace_binding=CANONICAL)
    assert excinfo.value.decision.code == "GATE145"


def test_b2_stale_scene_branch_switch_rejected() -> None:
    receipt, _req = _receipt(_facts())
    switched = _facts(current_branch="fix/other-open-pr")
    with pytest.raises(RuntimeGateBlocked) as excinfo:
        require_gate_receipt(receipt, context="unit",
                             current_workspace_facts=switched,
                             current_workspace_binding=CANONICAL)
    assert excinfo.value.decision.code == "GATE145"


def test_b2_stale_scene_base_move_rejected() -> None:
    receipt, _req = _receipt(_facts())
    moved = _facts(remote_main_sha="d" * 40, main_is_ancestor_of_head=False)
    with pytest.raises(RuntimeGateBlocked) as excinfo:
        require_gate_receipt(receipt, context="unit",
                             current_workspace_facts=moved,
                             current_workspace_binding=CANONICAL)
    assert excinfo.value.decision.code == "GATE145"


def test_b2_stale_scene_head_advance_rejected() -> None:
    receipt, _req = _receipt(_facts())
    advanced = _facts(head_sha="e" * 40)
    with pytest.raises(RuntimeGateBlocked) as excinfo:
        require_gate_receipt(receipt, context="unit",
                             current_workspace_facts=advanced,
                             current_workspace_binding=CANONICAL)
    assert excinfo.value.decision.code == "GATE145"


def test_b2_rebinding_rejected() -> None:
    receipt, _req = _receipt(_facts())
    with pytest.raises(RuntimeGateBlocked) as excinfo:
        require_gate_receipt(receipt, context="unit",
                             current_workspace_facts=_facts(),
                             current_workspace_binding="chore/other")
    assert excinfo.value.decision.code == "GATE145"


# ---------------------------------------------------------------------------
# #2770 packet-007: workspace-bound local executor identity
# ---------------------------------------------------------------------------
def _local_git_workspace(path: Path) -> Path:
    path.mkdir(parents=True, exist_ok=True)
    subprocess.run(["git", "init", "-q", str(path)], check=True)
    subprocess.run(["git", "-C", str(path), "remote", "add", "origin",
                    "https://github.com/skawu/huayan.git"], check=True)
    return path


def test_local_executor_identity_is_workspace_bound_and_epoch_free(tmp_path):
    repo = _local_git_workspace(tmp_path / "ws")
    identity = workspace_entry.provision_executor_identity(
        repo, writer_id="opaque-writer", workspace_id="ws-one")
    assert identity.writer_id == "opaque-writer"
    assert workspace_entry.validate_executor_identity(repo) == identity
    assert identity.argv() == ["--writer-id", "opaque-writer",
                               "--workspace-id", "ws-one"]
    receipt = Path(workspace_entry.identity_path(repo))
    record = json.loads(receipt.read_text(encoding="utf-8"))
    # one-time local capability only: never lease/generation, never tracked state
    assert "lease_id" not in record
    assert "assignment_generation" not in record
    status = subprocess.run(
        ["git", "-C", str(repo), "status", "--porcelain"],
        capture_output=True, text=True, encoding="utf-8").stdout
    assert status.strip() == ""


def test_local_executor_identity_replay_and_absence_fail_closed(tmp_path):
    repo = _local_git_workspace(tmp_path / "ws")
    with pytest.raises(workspace_entry.ExecutorIdentityError) as missing:
        workspace_entry.validate_executor_identity(repo)
    assert missing.value.code == workspace_entry.EXECUTOR_IDENTITY_UNPROVISIONED
    workspace_entry.provision_executor_identity(
        repo, writer_id="w", workspace_id="ws")
    other = _local_git_workspace(tmp_path / "ws-other")
    shutil.copyfile(workspace_entry.identity_path(repo),
                    workspace_entry.identity_path(other))
    with pytest.raises(workspace_entry.ExecutorIdentityError) as replay:
        workspace_entry.validate_executor_identity(other)
    assert replay.value.code == workspace_entry.EXECUTOR_IDENTITY_MISMATCH
    assert (workspace_entry.validate_executor_identity(repo).writer_id == "w")


def test_local_executor_identity_corruption_and_overwrite_are_explicit(tmp_path):
    repo = _local_git_workspace(tmp_path / "ws")
    assert workspace_entry.read_executor_identity(repo) is None
    with pytest.raises(workspace_entry.ExecutorIdentityError) as missing_ids:
        workspace_entry.provision_executor_identity(
            repo, writer_id="", workspace_id="ws")
    assert missing_ids.value.code == workspace_entry.EXECUTOR_IDENTITY_INVALID
    workspace_entry.provision_executor_identity(
        repo, writer_id="w1", workspace_id="ws")
    with pytest.raises(workspace_entry.ExecutorIdentityError) as overwrite:
        workspace_entry.provision_executor_identity(
            repo, writer_id="w2", workspace_id="ws")
    assert overwrite.value.code == workspace_entry.EXECUTOR_IDENTITY_INVALID
    replaced = workspace_entry.provision_executor_identity(
        repo, writer_id="w2", workspace_id="ws", replace=True)
    assert replaced.writer_id == "w2"
    Path(workspace_entry.identity_path(repo)).write_text(
        "{ not json", encoding="utf-8")
    with pytest.raises(workspace_entry.ExecutorIdentityError) as corrupt:
        workspace_entry.validate_executor_identity(repo)
    assert corrupt.value.code == workspace_entry.EXECUTOR_IDENTITY_INVALID


def test_executor_readiness_separates_healthy_developer_checkout_from_recovery() -> None:
    facts = _facts(
        current_branch="fix/developer-work",
        tracked_dirty=("D .github/documentation-validation/example.md",),
        main_is_ancestor_of_head=False,
        git_operation_markers=("REBASE_HEAD",),
    )
    decision = evaluate_executor_readiness(
        facts,
        identity_valid=False,
        provisioning_surface_available=False,
    )
    assert decision["ok"] is False
    assert decision["code"] == EXECUTOR_CAPACITY_UNAVAILABLE
    assert decision["repository_health"] == "USABLE"
    assert decision["executor_readiness"] == "UNAVAILABLE"
    assert decision["safe_action"] == "PRESERVE_AND_REPORT"
    assert decision["reasons"] == [
        WORKSPACE_DIRTY,
        INCOMPLETE_GIT_OPERATION,
        CONTROL_PLANE_BASELINE_MISMATCH,
        EXECUTOR_IDENTITY_ABSENT,
        PROVISIONING_SURFACE_ABSENT,
    ]


def test_executor_readiness_allows_only_complete_idle_capacity() -> None:
    decision = evaluate_executor_readiness(
        _facts(),
        identity_valid=True,
        provisioning_surface_available=True,
    )
    assert decision == {
        "ok": True,
        "code": EXECUTOR_WORKSPACE_READY,
        "repository_health": "USABLE",
        "executor_readiness": "AVAILABLE",
        "reasons": [],
        "safe_action": "CLAIM_MAY_BE_REQUESTED",
    }
