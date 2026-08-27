"""Focused tests for the unified Workspace/Branch Entry Gate (#2333).

Acceptance matrix coverage (Issue #2333 cases 1..10) over a PRODUCTION-SHAPED
git fixture (bare origin + clones; real ``collect_workspace_facts`` runs), plus
pure-fact decision tests for scenarios that cannot be mechanically staged
without GitHub write access.
"""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ai-governance"))

from agent_governance.runtime_gate import (  # noqa: E402
    ACTION_ENTER_TASK,
    ActionRequest,
    WorkState,
    compute_request_fingerprint,
    evaluate_enter_task,
    resolve_runtime_gate,
)
from agent_governance.workspace_entry import (  # noqa: E402
    GATE_OK,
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
    evaluate_workspace_entry,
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
