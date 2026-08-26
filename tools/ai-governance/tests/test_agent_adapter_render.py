from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.adapter_render import (
    ALL_PLACEHOLDERS,
    AdapterError,
    extract_embedded_payload,
    load_global_ownership,
    load_projection_adapters,
    render_agent_adapter,
    atomic_write_target,
    classify_target,
    _template_bytes,
)
from agent_governance.registry import Registry
from agent_governance.runtime_gate import (
    ActionRequest,
    GateReceipt,
    GateDecision,
    WorkState,
    StaticWorkStateResolver,
    ACTION_DISPATCH_ROUND,
    ACTION_SCOPE_MUTATION,
)
from tests.test_agent_context import _configure_routes
from tests.test_governance import Fixture

CLI = ROOT / "render_agent_adapter.py"
MANIFEST_PATH = ".agents/adapters/manifest.json"

# B3: payload is the final raw-byte section, no closing fence, no trailing newline.
TEMPLATE = (
    "---\ndescription: fixture\nmode: subagent\n---\n\n"
    "{{MANAGED_MARKER}}\n\n## 渲染 Receipt\n\n```json\n{{RECEIPT_JSON}}\n```\n\n"
    "## Projection Payload\n\n{{PROJECTION_PAYLOAD}}"
)


def _manifest(projection_adapters: list[dict]) -> dict:
    return {
        "schema_version": 1,
        "canonical": False,
        "adapters": [],
        "projection_adapters": projection_adapters,
    }


def _base_adapter(**overrides) -> dict:
    entry = {
        "id": "opencode-huayan-projection",
        "tool": "opencode",
        "canonical": False,
        "activation": "explicit",
        "template": ".agents/adapters/opencode/agents/huayan-projection.md.tmpl",
        "target": ".opencode/agents/huayan-projection.md",
        "renderer": "opencode-agent-v1",
        "managed_marker": "HUAYAN-MANAGED: opencode-huayan-projection",
        "required_tool_root": False,
        "allow_unmanaged_overwrite": False,
    }
    entry.update(overrides)
    return entry


def _write_template(fx: Fixture) -> None:
    fx.write(".agents/adapters/opencode/agents/huayan-projection.md.tmpl", TEMPLATE)


def _write_manifest(fx: Fixture, entries: list[dict]) -> None:
    fx.write(MANIFEST_PATH, json.dumps(_manifest(entries), ensure_ascii=False) + "\n")


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


class ManifestParserTests(unittest.TestCase):
    """B1: global ownership, single opencode projection, template path, strict flag."""

    def setUp(self) -> None:
        self.fx = Fixture()
        self.root = self.fx.root
        self.manifest = self.root / MANIFEST_PATH

    def tearDown(self) -> None:
        self.fx.close()

    def _valid(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter()])

    def test_valid_entry_parsed(self) -> None:
        self._valid()
        items = load_projection_adapters(self.manifest)
        self.assertEqual(len(items), 1)
        self.assertEqual(items[0].id, "opencode-huayan-projection")

    def test_cross_region_duplicate_id_rejected(self) -> None:
        # a static adapter uses the same id -> global id collision
        self._valid()
        data = json.loads(self.manifest.read_text(encoding="utf-8"))
        data["adapters"] = [{
            "id": "opencode-huayan-projection", "tool": "opencode", "canonical": False,
            "source": ".agents/adapters/opencode/agents/office.md",
            "target": ".opencode/agents/office.md", "sync_mode": "copy",
            "required": False, "managed_marker": "HUAYAN-MANAGED: opencode-huayan-projection",
            "allow_orphan_delete": False,
        }]
        self.manifest.write_text(json.dumps(data, ensure_ascii=False) + "\n", encoding="utf-8")
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_cross_region_duplicate_target_rejected(self) -> None:
        self._valid()
        data = json.loads(self.manifest.read_text(encoding="utf-8"))
        data["adapters"] = [{
            "id": "opencode-office", "tool": "opencode", "canonical": False,
            "source": ".agents/adapters/opencode/agents/office.md",
            "target": ".opencode/agents/huayan-projection.md", "sync_mode": "copy",
            "required": False, "managed_marker": "HUAYAN-MANAGED: opencode-office",
            "allow_orphan_delete": False,
        }]
        self.manifest.write_text(json.dumps(data, ensure_ascii=False) + "\n", encoding="utf-8")
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_cross_region_duplicate_marker_rejected(self) -> None:
        self._valid()
        data = json.loads(self.manifest.read_text(encoding="utf-8"))
        data["adapters"] = [{
            "id": "opencode-office", "tool": "opencode", "canonical": False,
            "source": ".agents/adapters/opencode/agents/office.md",
            "target": ".opencode/agents/office.md", "sync_mode": "copy",
            "required": False, "managed_marker": "HUAYAN-MANAGED: opencode-huayan-projection",
            "allow_orphan_delete": False,
        }]
        self.manifest.write_text(json.dumps(data, ensure_ascii=False) + "\n", encoding="utf-8")
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_second_projection_adapter_rejected(self) -> None:
        self._valid()
        second = _base_adapter(id="opencode-projection-2",
                               managed_marker="HUAYAN-MANAGED: opencode-projection-2",
                               target=".opencode/agents/projection-2.md")
        _write_manifest(self.fx, [_base_adapter(), second])
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_template_outside_adapters_rejected(self) -> None:
        self._valid()
        _write_manifest(self.fx, [_base_adapter(template=".agents/other/x.md.tmpl")])
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_allow_unmanaged_true_rejected(self) -> None:
        self._valid()
        _write_manifest(self.fx, [_base_adapter(allow_unmanaged_overwrite=True)])
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_unsupported_tool_rejected(self) -> None:
        self._valid()
        _write_manifest(self.fx, [_base_adapter(tool="claude")])
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_unsupported_activation_rejected(self) -> None:
        self._valid()
        _write_manifest(self.fx, [_base_adapter(activation="auto")])
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_target_outside_tool_root_rejected(self) -> None:
        self._valid()
        _write_manifest(self.fx, [_base_adapter(target=".claude/agents/x.md")])
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)

    def test_missing_manifest_rejected(self) -> None:
        (self.root / MANIFEST_PATH).unlink()
        with self.assertRaises(AdapterError):
            load_global_ownership(self.manifest)


class TemplateTests(unittest.TestCase):
    """B2/B3 template contract: marker own line, payload final section, no fences."""

    def setUp(self) -> None:
        self.fx = Fixture()
        self.root = self.fx.root
        _configure_routes(self.fx)
        self.fx.save_registry()
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter()])
        self.registry = Registry.load(self.root)

    def tearDown(self) -> None:
        self.fx.close()

    def _tpl_path(self) -> Path:
        return self.root / ".agents/adapters/opencode/agents/huayan-projection.md.tmpl"

    def test_template_contract(self) -> None:
        text = self._tpl_path().read_text(encoding="utf-8")
        for placeholder in ALL_PLACEHOLDERS:
            self.assertEqual(text.count(placeholder), 1)
        self.assertTrue(text.endswith("{{PROJECTION_PAYLOAD}}"))
        self.assertIn("{{MANAGED_MARKER}}", text.splitlines())

    def test_payload_not_final_rejected(self) -> None:
        self._tpl_path().write_text(TEMPLATE + "\n```\n", encoding="utf-8")
        adapter = load_projection_adapters(self.root / MANIFEST_PATH)[0]
        with self.assertRaises(AdapterError):
            _template_bytes(self.registry, adapter)

    def test_marker_not_own_line_rejected(self) -> None:
        self._tpl_path().write_text(
            TEMPLATE.replace("{{MANAGED_MARKER}}\n", "prefix {{MANAGED_MARKER}} suffix\n"),
            encoding="utf-8")
        adapter = load_projection_adapters(self.root / MANIFEST_PATH)[0]
        with self.assertRaises(AdapterError):
            _template_bytes(self.registry, adapter)

    def test_unknown_placeholder_rejected(self) -> None:
        self._tpl_path().write_text(TEMPLATE.replace("{{PROJECTION_PAYLOAD}}", "{{UNKNOWN_X}}"),
                                    encoding="utf-8")
        adapter = load_projection_adapters(self.root / MANIFEST_PATH)[0]
        with self.assertRaises(AdapterError):
            _template_bytes(self.registry, adapter)


class RenderTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()
        self.root = self.fx.root
        _configure_routes(self.fx)
        self.fx.save_registry()
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter()])
        self.registry = Registry.load(self.root)

    def tearDown(self) -> None:
        self.fx.close()

    def _render(self, **kwargs):
        return render_agent_adapter(self.registry, **kwargs)

    def test_ui_qml_render_ok(self) -> None:
        r = self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        self.assertFalse(r.blocked, r.diagnostics)
        self.assertIn("HUAYAN-MANAGED: opencode-huayan-projection", r.rendered_text())

    def test_deterministic(self) -> None:
        kwargs = dict(adapter_id="opencode-huayan-projection", route_id="ui.qml",
                      phase="implement", changed_paths=["apps/a.qml"])
        self.assertEqual(self._render(**kwargs).rendered_text(),
                         self._render(**kwargs).rendered_text())
        self.assertEqual(self._render(**kwargs).receipt, self._render(**kwargs).receipt)

    def test_payload_offset_integrity(self) -> None:
        """B3/B4: embedded payload == trailing slice; hash/size match receipt+metadata."""
        r = self._render(adapter_id="opencode-huayan-projection", route_id="ui.qml",
                         phase="implement", changed_paths=["apps/a.qml"])
        self.assertFalse(r.blocked, r.diagnostics)
        rb = r.rendered_text().encode("utf-8")
        embedded = extract_embedded_payload(rb, r.payload_offset)
        self.assertEqual(len(embedded), r.projection_payload_unique_bytes)
        self.assertEqual(_sha256_bytes(embedded), r.projection_payload_hash)
        self.assertEqual(r.payload_offset + len(embedded), len(rb))
        self.assertEqual(r.receipt["projection_payload_hash"], r.projection_payload_hash)
        self.assertEqual(r.receipt["projection_payload_unique_bytes"],
                         r.projection_payload_unique_bytes)
        # no stray placeholder in header/receipt region.
        header = rb[:r.payload_offset].decode("utf-8")
        for placeholder in ("{{MANAGED_MARKER}}", "{{RECEIPT_JSON}}", "{{PROJECTION_PAYLOAD}}"):
            self.assertNotIn(placeholder, header)

    def test_payload_contains_fences_and_markers(self) -> None:
        """B3: payload text with backticks/comments/marker-like/placeholder-like stays intact."""
        r = self._render(adapter_id="opencode-huayan-projection", route_id="ui.qml",
                         phase="implement", changed_paths=["apps/a.qml"], include_shadow=True)
        self.assertFalse(r.blocked, r.diagnostics)
        rb = r.rendered_text().encode("utf-8")
        embedded = extract_embedded_payload(rb, r.payload_offset)
        # the payload region is byte-identical to the rendered payload hash.
        self.assertEqual(_sha256_bytes(embedded), r.projection_payload_hash)

    def test_blocked_projection_propagates(self) -> None:
        r = self._render(adapter_id="opencode-huayan-projection", route_id="no-such-route",
                         phase="implement", changed_paths=["apps/a.qml"])
        self.assertTrue(r.blocked)
        self.assertEqual(r.rendered_bytes, 0)

    def test_unknown_adapter_fails_closed(self) -> None:
        r = self._render(adapter_id="no-such-adapter", route_id="ui.qml",
                         phase="implement", changed_paths=["apps/a.qml"])
        self.assertTrue(r.blocked)
        self.assertTrue(any("unknown projection adapter" in d for d in r.diagnostics))

    def test_typed_selector_shadow_deny(self) -> None:
        r = self._render(adapter_id="opencode-huayan-projection", route_id="ui.qml",
                         phase="implement", changed_paths=["apps/a.qml"],
                         selected_conditional_skill_ids=["no-such-skill"])
        self.assertTrue(r.blocked)
        r2 = self._render(adapter_id="opencode-huayan-projection", route_id="ui.qml",
                          phase="implement", changed_paths=["apps/a.qml"], include_shadow=True,
                          selected_conditional_rule_ids=["qt-cmake-qml"])
        self.assertTrue(r2.blocked)

    def test_include_shadow_payload_equivalence(self) -> None:
        base = self._render(adapter_id="opencode-huayan-projection", route_id="ui.qml",
                            phase="implement", changed_paths=["apps/a.qml"])
        shadow = self._render(adapter_id="opencode-huayan-projection", route_id="ui.qml",
                              phase="implement", changed_paths=["apps/a.qml"], include_shadow=True)
        self.assertEqual(base.projection_payload_hash, shadow.projection_payload_hash)
        self.assertEqual(base.projection_payload_unique_bytes, shadow.projection_payload_unique_bytes)


def _write_manifest_with_static_owner(fx: Fixture, projection_entries: list[dict]) -> None:
    manifest = {
        "schema_version": 1,
        "canonical": False,
        "adapters": [
            {
                "id": "opencode-office-deliverable", "tool": "opencode", "canonical": False,
                "source": ".agents/adapters/opencode/agents/office-deliverable.md",
                "target": ".opencode/agents/office-deliverable.md", "sync_mode": "copy",
                "required": False, "managed_marker": "HUAYAN-MANAGED: opencode-office-deliverable",
                "allow_orphan_delete": False,
            }
        ],
        "projection_adapters": projection_entries,
    }
    fx.write(MANIFEST_PATH, json.dumps(manifest, ensure_ascii=False) + "\n")


class WriteSafetyTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()
        self.root = self.fx.root
        _configure_routes(self.fx)
        self.fx.save_registry()
        _write_template(self.fx)
        _write_manifest_with_static_owner(self.fx, [_base_adapter()])
        self.registry = Registry.load(self.root)
        self.target = self.root / ".opencode" / "agents" / "huayan-projection.md"
        self.target.parent.mkdir(parents=True, exist_ok=True)
        # #2297: every TRUE file write re-derives the canonical state from a
        # resolver and re-evaluates the gate before writing (mutation-boundary
        # recompute). The B5 write-safety tests run inside that authorized
        # context: a resolver that ALLOWs the dispatch-round action + the request.
        self.gate_receipt = GateReceipt(
            action=ACTION_SCOPE_MUTATION,
            decision=GateDecision(ok=True, code="GATE0", reason="authorized write (K4 test)"),
            work_state=WorkState(),
        )
        self._write_resolver = StaticWorkStateResolver({
            "status": "active", "work_goal_id": "AI-L4-AUTHORITY-RECEIPT-01",
            "allowed_next_actions": {ACTION_DISPATCH_ROUND, ACTION_SCOPE_MUTATION},
            "current_round": 1, "max_rounds": 2,
            "active_branch": "chore/l4-authority-receipt-2297",
        })
        self._write_req = ActionRequest(ACTION_DISPATCH_ROUND)

    def tearDown(self) -> None:
        self.fx.close()

    def _mk(self):
        return render_agent_adapter(self.registry, adapter_id="opencode-huayan-projection",
                                    route_id="ui.qml", phase="implement",
                                    changed_paths=["apps/a.qml"])

    def test_missing_then_write_then_current(self) -> None:
        r = self._mk()
        self.assertFalse(r.blocked, r.diagnostics)
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "missing")
        ok, _ = atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertTrue(ok)
        self.assertEqual(_sha256_bytes(self.target.read_bytes()), r.rendered_sha256)
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "current")

    def test_stale_atomic_update(self) -> None:
        r = self._mk()
        atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.target.write_text("HUAYAN-MANAGED: opencode-huayan-projection\n# stale\n", encoding="utf-8")
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "stale")
        ok, _ = atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertTrue(ok)
        self.assertEqual(_sha256_bytes(self.target.read_bytes()), r.rendered_sha256)

    def test_unmanaged_never_overwritten(self) -> None:
        r = self._mk()
        self.target.write_text("# hand-written\n", encoding="utf-8")
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "unmanaged")
        ok, _ = atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertFalse(ok)
        self.assertEqual(self.target.read_text(encoding="utf-8"), "# hand-written\n")

    def test_own_marker_on_line_required(self) -> None:
        """B2: marker buried mid-line must not classify as owned."""
        r = self._mk()
        self.target.write_text("prefix HUAYAN-MANAGED: opencode-huayan-projection suffix\n",
                               encoding="utf-8")
        status, _ = classify_target(self.registry, r)
        self.assertNotEqual(status, "current")

    def test_atomic_write_no_temp_file(self) -> None:
        r = self._mk()
        atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertEqual(list(self.target.parent.glob("*.tmp")), [])

    def test_write_failure_rolls_back_no_temp(self) -> None:
        r = self._mk()
        with mock.patch("agent_governance.adapter_render.os.replace",
                        side_effect=OSError("boom")):
            ok, _ = atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertFalse(ok)
        self.assertEqual(list(self.target.parent.glob("*.tmp")), [])

    def test_foreign_static_marker_blocked(self) -> None:
        """B2: a static-adapter marker makes the target foreign-owned."""
        r = self._mk()
        self.target.write_text("HUAYAN-MANAGED: opencode-office-deliverable\n", encoding="utf-8")
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "foreign-marker")
        ok, _ = atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertFalse(ok)

    def test_own_and_foreign_marker_blocked(self) -> None:
        r = self._mk()
        self.target.write_text(
            "HUAYAN-MANAGED: opencode-huayan-projection\n"
            "HUAYAN-MANAGED: opencode-office-deliverable\n", encoding="utf-8")
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "blocked")
        ok, _ = atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertFalse(ok)

    def test_non_regular_target_fails(self) -> None:
        r = self._mk()
        self.target.mkdir(exist_ok=True)
        ok, _ = atomic_write_target(self.registry, r, resolver=self._write_resolver, req=self._write_req, gate_receipt=self.gate_receipt)
        self.assertFalse(ok)


class CliTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()
        self.root = self.fx.root
        _configure_routes(self.fx)
        self.fx.save_registry()
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter()])

    def tearDown(self) -> None:
        self.fx.close()

    def _snapshot(self) -> dict:
        return {
            str(p.relative_to(self.root)).replace("\\", "/"): _sha256_bytes(p.read_bytes())
            for p in self.root.rglob("*") if p.is_file()
        }

    def test_stdout_zero_writes(self) -> None:
        before = self._snapshot()
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(self.root),
             "--adapter", "opencode-huayan-projection", "--route", "ui.qml",
             "--phase", "implement", "--changed-path", "apps/a.qml", "--stdout"],
            capture_output=True,
        )
        self.assertEqual(sub.returncode, 0, sub.stderr.decode("utf-8", "replace"))
        self.assertIn("HUAYAN-MANAGED: opencode-huayan-projection",
                      sub.stdout.decode("utf-8"))
        self.assertEqual(before, self._snapshot())

    def test_check_zero_writes(self) -> None:
        before = self._snapshot()
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(self.root),
             "--adapter", "opencode-huayan-projection", "--route", "ui.qml",
             "--phase", "implement", "--changed-path", "apps/a.qml", "--check"],
            capture_output=True,
        )
        # .opencode/ absent, required_tool_root=false -> skipped, exit 0.
        self.assertEqual(sub.returncode, 0, sub.stdout.decode("utf-8"))
        self.assertIn("SKIPPED", sub.stdout.decode("utf-8"))
        self.assertEqual(before, self._snapshot())

    def test_stdout_matches_render_bytes(self) -> None:
        registry = Registry.load(self.root)
        r = render_agent_adapter(registry, adapter_id="opencode-huayan-projection",
                                 route_id="ui.qml", phase="implement",
                                 changed_paths=["apps/a.qml"])
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(self.root),
             "--adapter", "opencode-huayan-projection", "--route", "ui.qml",
             "--phase", "implement", "--changed-path", "apps/a.qml", "--stdout"],
            capture_output=True,
        )
        self.assertEqual(sub.stdout, r.rendered_text().encode("utf-8"))

    def test_determinism_across_two_subprocesses(self) -> None:
        args = [sys.executable, "-B", str(CLI), "--repo-root", str(self.root),
                "--adapter", "opencode-huayan-projection", "--route", "ui.qml",
                "--phase", "implement", "--changed-path", "apps/a.qml", "--stdout"]
        first = subprocess.run(args, capture_output=True).stdout
        second = subprocess.run(args, capture_output=True).stdout
        self.assertEqual(first, second)


if __name__ == "__main__":
    unittest.main()
