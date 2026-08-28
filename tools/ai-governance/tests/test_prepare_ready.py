"""Focused contract tests for Owner Ready publication (#2377)."""
from __future__ import annotations

import importlib.util
import sys
from pathlib import Path
from types import SimpleNamespace

import pytest

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "tools" / "ai-governance" / "prepare_ready.py"
spec = importlib.util.spec_from_file_location("prepare_ready", SCRIPT)
assert spec and spec.loader
prepare_ready = importlib.util.module_from_spec(spec)
sys.modules["prepare_ready"] = prepare_ready
spec.loader.exec_module(prepare_ready)


def _body(state: str = "defined") -> str:
    return (
        "header\n"
        "<!-- huayan-execution:v1 -->\n"
        "```json\n"
        "{\n"
        '  "huayan_execution": {\n'
        '    "schema_version": 1,\n'
        '    "kind": "execution-package",\n'
        '    "package_id": "PKG",\n'
        '    "work_goal_id": "GOAL-1",\n'
        f'    "state": "{state}"\n'
        "  }\n"
        "}\n"
        "```\n"
    )


def _expected():
    return SimpleNamespace(
        work_type="AtomicTask",
        product_stage="V0.0",
        product_version="V0.0.0.0",
        parent_wbs_number=2371,
    )


def test_publication_changes_defined_to_ready_and_adds_receipt() -> None:
    out = prepare_ready._publish_ready_body(
        _body(), 2376, _expected(), 2, "epoch-1")
    assert '"state": "ready"' in out
    assert prepare_ready.READY_MARKER in out
    assert '"ready_epoch": "epoch-1"' in out
    assert '"work_goal_id": "GOAL-1"' in out


def test_publication_rejects_already_ready_package() -> None:
    with pytest.raises(prepare_ready.PrepareReadyError):
        prepare_ready._publish_ready_body(
            _body("ready"), 2376, _expected(), 2, "epoch-1")


def test_existing_project_item_does_not_mutate(monkeypatch) -> None:
    calls = []
    monkeypatch.setattr(prepare_ready, "_run", lambda *args, **kwargs: calls.append(args))
    prepare_ready._ensure_project_item(2, "skawu", "https://example/1", 1, "issue")
    assert calls == []


def test_missing_project_item_uses_canonical_gh_project_command(monkeypatch) -> None:
    calls = []

    def fake_run(cmd, context):
        calls.append((list(cmd), context))
        return "{}"

    monkeypatch.setattr(prepare_ready, "_run", fake_run)
    prepare_ready._ensure_project_item(2, "skawu", "https://example/1", 0, "issue")
    assert calls
    cmd = calls[0][0]
    assert cmd[:4] == ["gh", "project", "item-add", "2"]
    assert "--owner" in cmd and "--url" in cmd


def test_duplicate_project_item_fails_closed() -> None:
    with pytest.raises(prepare_ready.PrepareReadyError):
        prepare_ready._ensure_project_item(
            2, "skawu", "https://example/1", 2, "issue")
