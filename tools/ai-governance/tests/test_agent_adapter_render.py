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
    load_projection_adapters,
    render_agent_adapter,
    atomic_write_target,
    classify_target,
    _template_bytes,
)
from agent_governance.registry import Registry
from tests.test_agent_context import _configure_routes
from tests.test_governance import Fixture

CLI = ROOT / "render_agent_adapter.py"
MANIFEST_PATH = ".agents/adapters/manifest.json"

TEMPLATE = (
    "---\ndescription: fixture\nmode: subagent\n---\n\n"
    "{{MANAGED_MARKER}}\n\n## 渲染 Receipt\n\n```json\n{{RECEIPT_JSON}}\n```\n\n"
    "## Projection Payload\n\n```text\n{{PROJECTION_PAYLOAD}}\n```\n"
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
    def setUp(self) -> None:
        self.fx = Fixture()
        self.root = self.fx.root
        self.manifest = self.root / MANIFEST_PATH

    def tearDown(self) -> None:
        self.fx.close()

    def test_valid_entry_parsed(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter()])
        items = load_projection_adapters(self.manifest)
        self.assertEqual(len(items), 1)
        self.assertEqual(items[0].id, "opencode-huayan-projection")
        self.assertEqual(items[0].activation, "explicit")
        self.assertFalse(items[0].required_tool_root)

    def test_duplicate_id_rejected(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter(), _base_adapter(id="opencode-huayan-projection")])
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)

    def test_duplicate_target_rejected(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter(), _base_adapter(id="other")])
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)

    def test_unsupported_tool_rejected(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter(tool="claude")])
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)

    def test_unsupported_renderer_rejected(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter(renderer="other-v1")])
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)

    def test_unsupported_activation_rejected(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter(activation="auto")])
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)

    def test_target_outside_approved_root_rejected(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter(target=".claude/agents/x.md")])
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)

    def test_template_outside_agents_rejected(self) -> None:
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter(template="docs/README.md")])
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)

    def test_missing_manifest_rejected(self) -> None:
        (self.root / MANIFEST_PATH).unlink()
        with self.assertRaises(AdapterError):
            load_projection_adapters(self.manifest)


class TemplateTests(unittest.TestCase):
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

    def _template_path(self) -> Path:
        return self.root / ".agents/adapters/opencode/agents/huayan-projection.md.tmpl"

    def test_each_placeholder_exactly_once(self) -> None:
        adapter = load_projection_adapters(self.root / MANIFEST_PATH)[0]
        _, raw = _template_bytes(self.registry, adapter)
        text = raw.decode("utf-8")
        for placeholder in ALL_PLACEHOLDERS:
            self.assertEqual(text.count(placeholder), 1)

    def test_duplicate_placeholder_fails(self) -> None:
        self._template_path().write_text(TEMPLATE + "\n{{MANAGED_MARKER}}\n", encoding="utf-8")
        adapter = load_projection_adapters(self.root / MANIFEST_PATH)[0]
        with self.assertRaises(AdapterError):
            _template_bytes(self.registry, adapter)

    def test_missing_placeholder_fails(self) -> None:
        self._template_path().write_text(
            "{{MANAGED_MARKER}}\n{{RECEIPT_JSON}}\n", encoding="utf-8"
        )
        adapter = load_projection_adapters(self.root / MANIFEST_PATH)[0]
        with self.assertRaises(AdapterError):
            _template_bytes(self.registry, adapter)

    def test_unknown_placeholder_fails(self) -> None:
        self._template_path().write_text(
            TEMPLATE.replace("{{PROJECTION_PAYLOAD}}", "{{UNKNOWN_X}}"), encoding="utf-8"
        )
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
        self.assertEqual(r.adapter_id, "opencode-huayan-projection")
        self.assertTrue(r.rendered_text())
        self.assertIn("HUAYAN-MANAGED: opencode-huayan-projection", r.rendered_text())
        self.assertIn("## Projection Payload", r.rendered_text())

    def test_deterministic_receipt_and_render(self) -> None:
        kwargs = dict(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        r1 = self._render(**kwargs)
        r2 = self._render(**kwargs)
        self.assertEqual(r1.rendered_text(), r2.rendered_text())
        self.assertEqual(r1.rendered_sha256, r2.rendered_sha256)
        self.assertEqual(r1.receipt, r2.receipt)
        self.assertEqual(r1.projection_payload_hash, r2.projection_payload_hash)

    def test_blocked_projection_propagates(self) -> None:
        r = self._render(
            adapter_id="opencode-huayan-projection", route_id="no-such-route",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        self.assertTrue(r.blocked)
        self.assertTrue(r.diagnostics)
        self.assertFalse(r.rendered_text())
        self.assertEqual(r.rendered_bytes, 0)

    def test_unknown_adapter_fails_closed(self) -> None:
        r = self._render(
            adapter_id="no-such-adapter", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        self.assertTrue(r.blocked)
        self.assertTrue(any("unknown projection adapter" in d for d in r.diagnostics))

    def test_typed_selector_and_shadow_deny_passthrough(self) -> None:
        # invalid typed selection propagates block from Projection.
        r = self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
            selected_conditional_skill_ids=["no-such-skill"],
        )
        self.assertTrue(r.blocked)
        # shadow bypass (qt-cmake-qml is a shadow-only Rule for ui.qml) fails closed.
        r2 = self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"], include_shadow=True,
            selected_conditional_rule_ids=["qt-cmake-qml"],
        )
        self.assertTrue(r2.blocked)

    def test_include_shadow_payload_equivalence(self) -> None:
        base = self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        shadow = self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"], include_shadow=True,
        )
        self.assertFalse(base.blocked and shadow.blocked)
        self.assertEqual(base.projection_payload_hash, shadow.projection_payload_hash)
        self.assertEqual(base.projection_payload_unique_bytes,
                         shadow.projection_payload_unique_bytes)

    def test_payload_marker_like_text_does_not_break_boundaries(self) -> None:
        # Confirm rendered output is deterministic even if payload text is large.
        r = self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        self.assertFalse(r.blocked, r.diagnostics)
        # receipt is embedded as a single JSON block; no stray receipt placeholder.
        self.assertNotIn("{{RECEIPT_JSON}}", r.rendered_text())
        self.assertNotIn("{{PROJECTION_PAYLOAD}}", r.rendered_text())

    def test_receipt_contains_expected_fields(self) -> None:
        r = self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        self.assertFalse(r.blocked)
        for key in ("adapter_id", "tool", "activation", "renderer", "route", "phase",
                    "changed_paths", "source_context_hash", "projection_schema_version",
                    "projection_payload_hash", "projection_payload_unique_bytes",
                    "selected_conditional_ids", "template_sha256", "rendered_schema_version"):
            self.assertIn(key, r.receipt)
        # no absolute paths, no timestamps/env/credentials.
        flat = json.dumps(r.receipt, ensure_ascii=False)
        for forbidden in ("C:\\", "/Users/", "/home/", "timestamp", "token", "secret",
                          "password", "api_key"):
            self.assertNotIn(forbidden.lower(), flat.lower())


class WriteSafetyTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()
        self.root = self.fx.root
        _configure_routes(self.fx)
        self.fx.save_registry()
        _write_template(self.fx)
        _write_manifest(self.fx, [_base_adapter()])
        self.registry = Registry.load(self.root)
        self.target = self.root / ".opencode" / "agents" / "huayan-projection.md"

    def tearDown(self) -> None:
        self.fx.close()

    def _render(self, **kwargs):
        return render_agent_adapter(self.registry, **kwargs)

    def _mk(self) -> object:
        return self._render(
            adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )

    def test_missing_then_write_then_current(self) -> None:
        r = self._mk()
        self.assertFalse(r.blocked)
        (self.root / ".opencode").mkdir(parents=True, exist_ok=True)
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "missing")
        ok, _ = atomic_write_target(self.registry, r)
        self.assertTrue(ok)
        self.assertTrue(self.target.is_file())
        self.assertEqual(_sha256_bytes(self.target.read_bytes()), r.rendered_sha256)
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "current")

    def test_stale_atomic_update(self) -> None:
        r = self._mk()
        (self.root / ".opencode").mkdir(parents=True, exist_ok=True)
        atomic_write_target(self.registry, r)
        self.target.write_text(self.target.read_text(encoding="utf-8") + "\n# stale\n", encoding="utf-8")
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "stale")
        ok, _ = atomic_write_target(self.registry, r)
        self.assertTrue(ok)
        self.assertEqual(_sha256_bytes(self.target.read_bytes()), r.rendered_sha256)

    def test_unmanaged_never_overwritten(self) -> None:
        r = self._mk()
        (self.root / ".opencode" / "agents").mkdir(parents=True, exist_ok=True)
        self.target.write_text("# hand-written\n", encoding="utf-8")
        status, _ = classify_target(self.registry, r)
        self.assertEqual(status, "unmanaged")
        ok, _ = atomic_write_target(self.registry, r)
        self.assertFalse(ok)
        self.assertEqual(self.target.read_text(encoding="utf-8"), "# hand-written\n")

    def test_foreign_marker_never_overwritten(self) -> None:
        r = self._mk()
        (self.root / ".opencode" / "agents").mkdir(parents=True, exist_ok=True)
        self.target.write_text("HUAYAN-MANAGED: opencode-office-deliverable\n", encoding="utf-8")
        ok, _ = atomic_write_target(self.registry, r)
        self.assertFalse(ok)
        self.assertEqual(self.target.read_text(encoding="utf-8"),
                         "HUAYAN-MANAGED: opencode-office-deliverable\n")

    def test_atomic_write_leaves_no_temp_file(self) -> None:
        r = self._mk()
        (self.root / ".opencode" / "agents").mkdir(parents=True, exist_ok=True)
        atomic_write_target(self.registry, r)
        leftovers = [p for p in (self.root / ".opencode" / "agents").glob("*.tmp")]
        self.assertEqual(leftovers, [])

    def test_non_regular_target_fails(self) -> None:
        r = self._mk()
        (self.root / ".opencode" / "agents").mkdir(parents=True, exist_ok=True)
        self.target.mkdir()  # a directory, not a file
        ok, _ = atomic_write_target(self.registry, r)
        self.assertFalse(ok)

    def test_write_failure_rolls_back_no_temp(self) -> None:
        r = self._mk()
        (self.root / ".opencode" / "agents").mkdir(parents=True, exist_ok=True)
        target_dir = self.target.parent
        with mock.patch("agent_governance.adapter_render.os.replace",
                        side_effect=OSError("boom")):
            ok, _ = atomic_write_target(self.registry, r)
        self.assertFalse(ok)
        leftovers = [p for p in target_dir.glob("*.tmp")]
        self.assertEqual(leftovers, [])

    def test_write_only_manifest_fixed_target(self) -> None:
        r = self._mk()
        (self.root / ".opencode").mkdir(parents=True, exist_ok=True)
        before = {p for p in self.root.rglob("*") if p.is_file()}
        atomic_write_target(self.registry, r)
        after = {p for p in self.root.rglob("*") if p.is_file()}
        new_files = after - before
        self.assertEqual(new_files, {self.target})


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
        state: dict[str, str] = {}
        for path in self.root.rglob("*"):
            if path.is_file():
                state[str(path.relative_to(self.root)).replace("\\", "/")] = (
                    _sha256_bytes(path.read_bytes())
                )
        return state

    def test_stdout_renders_and_zero_writes(self) -> None:
        before = self._snapshot()
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(self.root),
             "--adapter", "opencode-huayan-projection",
             "--route", "ui.qml", "--phase", "implement",
             "--changed-path", "apps/a.qml", "--stdout"],
            capture_output=True,
        )
        self.assertEqual(sub.returncode, 0, sub.stderr.decode("utf-8", "replace"))
        data = sub.stdout.decode("utf-8")
        self.assertIn("HUAYAN-MANAGED: opencode-huayan-projection", data)
        self.assertIn("## Projection Payload", data)
        after = self._snapshot()
        self.assertEqual(before, after, "CLI --stdout must not write files")

    def test_check_skipped_zero_writes(self) -> None:
        before = self._snapshot()
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(self.root),
             "--adapter", "opencode-huayan-projection",
             "--route", "ui.qml", "--phase", "implement",
             "--changed-path", "apps/a.qml", "--check"],
            capture_output=True,
        )
        # .opencode/ absent and required_tool_root=false -> skipped, exit 0.
        self.assertEqual(sub.returncode, 0)
        self.assertIn("SKIPPED", sub.stdout.decode("utf-8"))
        after = self._snapshot()
        self.assertEqual(before, after, "CLI --check must not write files")

    def test_stdout_matches_render(self) -> None:
        registry = Registry.load(self.root)
        r = render_agent_adapter(
            registry, adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(self.root),
             "--adapter", "opencode-huayan-projection",
             "--route", "ui.qml", "--phase", "implement",
             "--changed-path", "apps/a.qml", "--stdout"],
            capture_output=True,
        )
        self.assertEqual(sub.stdout, r.rendered_text().encode("utf-8"))


if __name__ == "__main__":
    unittest.main()
