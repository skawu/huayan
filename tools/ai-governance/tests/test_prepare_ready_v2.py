"""Focused contract tests for gh 2.92 Ready adapters (#2385/#2395)."""
from __future__ import annotations

import importlib.util
import json
import sys
from pathlib import Path

import pytest

SCRIPT = Path(__file__).resolve().parents[1] / "prepare_ready_v2.py"
spec = importlib.util.spec_from_file_location("prepare_ready_v2", SCRIPT)
assert spec and spec.loader
mod = importlib.util.module_from_spec(spec)
sys.modules["prepare_ready_v2"] = mod
spec.loader.exec_module(mod)


def _meta(data_type="TEXT", *, option_name="AtomicTask"):
    field = {"id": "FIELD1", "name": "WorkType", "dataType": data_type}
    if data_type == "SINGLE_SELECT":
        field["options"] = [{"id": "OPT1", "name": option_name}]
    return {"project_id": "PROJ1", "item_id": "ITEM1", "fields": {"WorkType": field}}


def test_text_edit_uses_gh_292_id_contract(monkeypatch):
    calls = []
    monkeypatch.setattr(mod, "_editor_meta", lambda *args: _meta())
    monkeypatch.setattr(mod.legacy, "_run", lambda cmd, ctx: calls.append((list(cmd), ctx)) or "{}")
    mod._set_project_field_v292(2, "skawu", "https://github.com/skawu/huayan/issues/2376", "WorkType", "AtomicTask")
    cmd = calls[0][0]
    assert cmd[:3] == ["gh", "project", "item-edit"]
    assert "--id" in cmd and "ITEM1" in cmd
    assert "--project-id" in cmd and "PROJ1" in cmd
    assert "--field-id" in cmd and "FIELD1" in cmd
    assert "--text" in cmd and "AtomicTask" in cmd
    assert "--owner" not in cmd and "--url" not in cmd and "--field" not in cmd and "--value" not in cmd


def test_single_select_edit_uses_option_id(monkeypatch):
    calls = []
    monkeypatch.setattr(mod, "_editor_meta", lambda *args: _meta("SINGLE_SELECT"))
    monkeypatch.setattr(mod.legacy, "_run", lambda cmd, ctx: calls.append(list(cmd)) or "{}")
    mod._set_project_field_v292(2, "skawu", "https://github.com/skawu/huayan/issues/2376", "WorkType", "AtomicTask")
    cmd = calls[0]
    assert "--single-select-option-id" in cmd
    assert "OPT1" in cmd
    assert "--text" not in cmd


def test_missing_option_fails_closed(monkeypatch):
    monkeypatch.setattr(mod, "_editor_meta", lambda *args: _meta("SINGLE_SELECT", option_name="Other"))
    with pytest.raises(mod.ProjectAdapterError):
        mod._set_project_field_v292(2, "skawu", "https://github.com/skawu/huayan/issues/2376", "WorkType", "AtomicTask")


def test_missing_field_fails_closed(monkeypatch):
    monkeypatch.setattr(mod, "_editor_meta", lambda *args: {"project_id": "P", "item_id": "I", "fields": {}})
    with pytest.raises(mod.ProjectAdapterError):
        mod._set_project_field_v292(2, "skawu", "https://github.com/skawu/huayan/issues/2376", "WorkType", "AtomicTask")


def test_native_parent_graphql_uses_add_sub_issue(monkeypatch):
    calls = []

    def fake_run(cmd, ctx):
        calls.append((list(cmd), ctx))
        if ctx == "native parent node-id read":
            return json.dumps({"data": {"repository": {
                "parent": {"id": "PARENT", "number": 2371},
                "child": {"id": "CHILD", "number": 2376},
            }}})
        if ctx == "native parent GraphQL projection":
            return json.dumps({"data": {"addSubIssue": {
                "issue": {"id": "PARENT", "number": 2371},
                "subIssue": {"id": "CHILD", "number": 2376},
            }}})
        raise AssertionError(ctx)

    monkeypatch.setattr(mod.legacy, "_run", fake_run)
    mod._ensure_native_parent_graphql("skawu/huayan", 2376, 2371, None)
    mutation_cmd = calls[1][0]
    joined = " ".join(mutation_cmd)
    assert "addSubIssue" in joined
    assert "issueId:$parentId" in joined
    assert "subIssueId:$childId" in joined
    assert "replaceParent:false" in joined
    assert "parentId=PARENT" in mutation_cmd
    assert "childId=CHILD" in mutation_cmd


def test_native_parent_existing_expected_is_noop(monkeypatch):
    monkeypatch.setattr(mod.legacy, "_run", lambda *args: pytest.fail("no GraphQL write expected"))
    mod._ensure_native_parent_graphql("skawu/huayan", 2376, 2371, 2371)


def test_native_parent_conflict_fails_closed(monkeypatch):
    monkeypatch.setattr(mod.legacy, "_run", lambda *args: pytest.fail("no GraphQL write expected"))
    with pytest.raises(mod.ProjectAdapterError, match="native parent conflict"):
        mod._ensure_native_parent_graphql("skawu/huayan", 2376, 2371, 999)


def test_native_parent_missing_child_node_fails_closed(monkeypatch):
    payload = json.dumps({"data": {"repository": {
        "parent": {"id": "PARENT", "number": 2371},
        "child": None,
    }}})
    monkeypatch.setattr(mod.legacy, "_run", lambda *args: payload)
    with pytest.raises(mod.ProjectAdapterError, match="child Issue #2376 node id missing"):
        mod._ensure_native_parent_graphql("skawu/huayan", 2376, 2371, None)
