from __future__ import annotations

import hashlib
import json
from pathlib import Path
import subprocess
import sys
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import agent_governance.projection as projection
from agent_governance.context import resolve_agent_context
from agent_governance.projection import (
    KIND_ROOT,
    KIND_RULE,
    KIND_SKILL,
    resolve_agent_projection,
    _read_payload_bytes,
)
from agent_governance.registry import Registry
from agent_governance.repository import resolve_repo_path
from tests.test_agent_context import _configure_routes, _scope
from tests.test_governance import Fixture


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


class AgentProjectionTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = Fixture()
        _configure_routes(self.fx)
        self.registry = Registry.load(self.fx.root)

    def tearDown(self) -> None:
        self.fx.close()

    def _resolve(self, route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                 include_shadow=False, **selection):
        return resolve_agent_projection(
            self.registry,
            route_id=route_id,
            phase=phase,
            changed_paths=list(changed_paths),
            include_shadow=include_shadow,
            **selection,
        )

    def test_required_conditional_shadow_three_layer_separation(self) -> None:
        # Default: payload = root + required Rules + always cross-cutting + required Skills.
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        self.assertFalse(p.blocked)
        payload = {a.id for a in p.required_payload_assets}
        self.assertIn("root_contract", payload)
        self.assertIn("git-review", payload)          # route required Rule
        self.assertIn("code-review", payload)         # route required Skill
        self.assertIn("security", payload)            # always cross-cutting
        self.assertNotIn("huayan-ui-ux", payload)     # unselected conditional Skill
        self.assertNotIn("qt-cmake-qml", payload)     # shadow-only scope Rule not in payload

    def test_shadow_only_preview_never_payload(self) -> None:
        # The shadow scope qt-qml adds qt-cmake-qml as preview; it must not enter payload.
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                          include_shadow=True)
        self.assertFalse(p.blocked)
        payload = {a.id for a in p.required_payload_assets}
        self.assertNotIn("qt-cmake-qml", payload)
        shadow_ids = {s.id for s in p.shadow_previews}
        self.assertIn("qt-cmake-qml", shadow_ids)

    def test_content_order_frozen(self) -> None:
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        order = {a.id: a.content_order for a in p.required_payload_assets}
        self.assertEqual(order["root_contract"], 1)
        self.assertEqual(order["git-review"], 2)       # route required Rules
        self.assertEqual(order["security"], 4)         # always cross-cutting
        self.assertEqual(order["code-review"], 6)      # route required Skills

    def test_duplicate_path_dedupe_keeps_references(self) -> None:
        # ui.qml route required git-review is also referenced by an active scope.
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.qt-qml", routes=["ui.qml"], phases=["implement"],
                   paths=["apps/**"], rules=["qt-cmake-qml"]),
            _scope("scope.active-x", enforcement="active", routes=["ui.qml"],
                   phases=["implement"], paths=["apps/**"], rules=["git-review"]),
        ]
        self.fx.save_registry()
        self.registry = Registry.load(self.fx.root)
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                          include_shadow=True)
        self.assertFalse(p.blocked)
        entries = [a for a in p.required_payload_assets if a.id == "git-review"]
        self.assertEqual(len(entries), 1)  # physical path deduped
        origins = {r.origin for r in entries[0].references}
        self.assertIn("ui.qml", origins)
        self.assertIn("scope.active-x", origins)
        # unique bytes must count the shared file once.
        asset_bytes = sum(a.bytes for a in p.required_payload_assets)
        self.assertEqual(p.required_payload_unique_bytes, asset_bytes)

    def test_selected_conditional_enters_payload_once(self) -> None:
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                          selected_conditional_skill_ids=["huayan-ui-ux"])
        self.assertFalse(p.blocked)
        sel = {s.id: s.kind for s in p.selected_conditionals}
        self.assertEqual(sel["huayan-ui-ux"], KIND_SKILL)
        entries = [a for a in p.required_payload_assets if a.id == "huayan-ui-ux"]
        self.assertEqual(len(entries), 1)
        self.assertEqual(entries[0].content_order, 7)  # selected conditional Skills

    def test_selected_conditional_rule_and_cross_cutting(self) -> None:
        # Give review.pr a conditional Rule, then select it together with a
        # non-always cross-cutting Rule; both enter the payload exactly once.
        for entry in self.fx.registry["task_routes"]:
            if entry.get("id") == "review.pr":
                entry["conditional_rules"] = [
                    {"id": "documentation-governance", "when": "formal docs change"},
                ]
        self.fx.save_registry()
        self.registry = Registry.load(self.fx.root)
        p = self._resolve(route_id="review.pr", phase="review", changed_paths=(),
                          selected_conditional_rule_ids=["documentation-governance"],
                          selected_cross_cutting_rule_ids=["autonomous-execution"])
        self.assertFalse(p.blocked)
        sel_ids = {s.id for s in p.selected_conditionals}
        self.assertIn("documentation-governance", sel_ids)
        self.assertIn("autonomous-execution", sel_ids)
        payload = {a.id for a in p.required_payload_assets}
        self.assertIn("documentation-governance", payload)
        self.assertIn("autonomous-execution", payload)
        self.assertEqual(
            len([a for a in p.required_payload_assets if a.id == "documentation-governance"]),
            1,
        )

    def test_unknown_conditional_selection_fails_closed(self) -> None:
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                          selected_conditional_rule_ids=["no-such-rule"])
        self.assertTrue(p.blocked)
        self.assertTrue(
            any("not a current rule conditional candidate" in d for d in p.diagnostics)
        )

    def test_shadow_bypass_selection_fails_closed(self) -> None:
        # qt-cmake-qml is shadow-only (scope.qt-qml) and not a conditional candidate.
        # I2: the deny is now explicit (shadow scope membership), not incidental.
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                          include_shadow=True,
                          selected_conditional_rule_ids=["qt-cmake-qml"])
        self.assertTrue(p.blocked)
        self.assertTrue(
            any("shadow scope Rule and cannot be selected" in d for d in p.diagnostics)
            or any("not a current rule conditional candidate" in d for d in p.diagnostics)
        )

    def test_typed_selector_cannot_select_wrong_kind(self) -> None:
        # huayan-ui-ux is a conditional Skill; --select-rule must fail closed (I1).
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                          selected_conditional_rule_ids=["huayan-ui-ux"])
        self.assertTrue(p.blocked)
        self.assertTrue(
            any("not a current rule conditional candidate" in d for d in p.diagnostics)
        )
        # And a conditional Rule cannot be selected via --select-skill. Under AT-06
        # the phase-aware skill plan fails closed first (a Rule id is not an eligible
        # conditional Skill), so we accept either the plan or the selector diagnostic.
        p2 = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                           selected_conditional_skill_ids=["security"])
        self.assertTrue(p2.blocked)
        self.assertTrue(
            any("not a current skill conditional candidate" in d for d in p2.diagnostics)
            or any("selected conditional Skill not eligible" in d for d in p2.diagnostics)
        )

    def test_cross_cutting_selector_cannot_select_route_conditional_rule(self) -> None:
        # A route conditional Rule must not be selectable through --select-cross-cutting (I1).
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                          selected_cross_cutting_rule_ids=["security"])
        self.assertTrue(p.blocked)
        self.assertTrue(
            any("not a current cross_cutting conditional candidate" in d for d in p.diagnostics)
        )

    def test_same_id_multi_source_retained(self) -> None:
        # Same rule id present both as a route conditional Rule and as a
        # non-always cross-cutting Rule must be retained under both typed keys (I1).
        for entry in self.fx.registry["task_routes"]:
            if entry.get("id") == "ui.qml":
                entry["conditional_rules"] = [
                    {"id": "git-review", "when": "route conditional"},
                ]
        self.fx.registry["cross_cutting_rules"] = [
            {"id": "security", "applies_when": "all tasks"},
            {"id": "autonomous-execution", "applies_when": "implementation"},
            {"id": "git-review", "applies_when": "another AI assist"},
        ]
        self.fx.save_registry()
        self.registry = Registry.load(self.fx.root)
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        self.assertFalse(p.blocked)
        sources = {(c.source_kind, c.id) for c in p.conditional_candidates}
        self.assertIn(("rule", "git-review"), sources)
        self.assertIn(("cross_cutting", "git-review"), sources)
        # payload must still dedupe git-review to a single physical entry.
        entries = [a for a in p.required_payload_assets if a.id == "git-review"]
        self.assertEqual(len(entries), 1)

    def test_shadow_and_conditional_rule_selection_denied(self) -> None:
        # I2: a Rule that is BOTH a shadow scope Rule AND a route conditional
        # candidate must be denied when selected (explicit shadow bypass red line);
        # unselected it stays as candidate/preview metadata.
        # R1: the deny must hold in BOTH include_shadow=false and true modes.
        for entry in self.fx.registry["task_routes"]:
            if entry.get("id") == "ui.qml":
                entry["conditional_rules"] = [
                    {"id": "qt-cmake-qml", "when": "some conditional"},
                ]
        self.fx.registry["instruction_scopes"] = [
            _scope("scope.qt-qml", routes=["ui.qml"], phases=["implement"],
                   paths=["apps/**"], rules=["qt-cmake-qml"]),
        ]
        self.fx.save_registry()
        self.registry = Registry.load(self.fx.root)
        # unselected (include_shadow=true): qt-cmake-qml stays a conditional candidate.
        plain = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                              include_shadow=True)
        self.assertFalse(plain.blocked)
        self.assertIn(("rule", "qt-cmake-qml"),
                      {(c.source_kind, c.id) for c in plain.conditional_candidates})
        # selected + include_shadow=true: explicit shadow deny must block.
        for mode in (False, True):  # R1: deny independent of display switch.
            sel = self._resolve(route_id="ui.qml", phase="implement",
                                changed_paths=("apps/a.qml",), include_shadow=mode,
                                selected_conditional_rule_ids=["qt-cmake-qml"])
            self.assertTrue(sel.blocked, f"include_shadow={mode} must block")
            self.assertTrue(
                any("shadow scope Rule and cannot be selected" in d for d in sel.diagnostics),
                f"include_shadow={mode} missing stable deny diagnostic",
            )

    def test_payload_hash_matches_emitted_content(self) -> None:
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        self.assertFalse(p.blocked)
        content = p.emit_content()
        # metadata payload hash == sha256 of concatenated unique payload content.
        self.assertEqual(p.required_payload_text_hash, _sha256_bytes(content.encode("utf-8")))
        # unicode chars == len of decoded concatenation.
        self.assertEqual(p.required_payload_unicode_chars, len(content))

    def test_emit_content_deterministic(self) -> None:
        c1 = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",)).emit_content()
        c2 = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",)).emit_content()
        self.assertEqual(c1, c2)

    def test_registry_root_context_hash_propagated(self) -> None:
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        self.assertIsNotNone(p.registry_metadata)
        self.assertIsNotNone(p.root_contract_metadata)
        self.assertTrue(len(p.registry_metadata.sha256) == 64)
        self.assertTrue(len(p.root_contract_metadata.sha256) == 64)
        self.assertEqual(p.source_context_hash, p.source_context_hash)
        # stable across identical inputs
        p2 = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        self.assertEqual(p.source_context_hash, p2.source_context_hash)

    def test_blocked_context_propagates(self) -> None:
        for kwargs in (
            {"route_id": "no-such"},
            {"phase": "nonsense"},
            {"changed_paths": ["a\\b"]},
            {"changed_paths": ["/abs"]},
        ):
            p = self._resolve(**kwargs)
            self.assertTrue(p.blocked, kwargs)
            self.assertTrue(p.diagnostics, kwargs)
            # blocked projection must not carry payload content or a payload hash as if valid.
            self.assertEqual(p.required_payload_assets, ())
            self.assertEqual(p.emit_content(), "")

    def test_unknown_route_phase_path_fail_closed(self) -> None:
        ctx = resolve_agent_context(
            self.registry, route_id="no-such", phase="implement",
            changed_paths=["apps/a.qml"],
        )
        self.assertTrue(ctx.blocked)
        p = self._resolve(route_id="no-such", phase="implement", changed_paths=("apps/a.qml",))
        self.assertTrue(p.blocked)
        self.assertTrue(p.diagnostics)

    def test_json_default_has_no_content(self) -> None:
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        data = json.loads(json.dumps(p.as_dict(), sort_keys=True))
        for asset in data["required_payload_assets"]:
            for forbidden in ("content", "body", "text"):
                self.assertNotIn(forbidden, asset)
        self.assertEqual(data["required_payload_text_hash"], p.required_payload_text_hash)

    def test_stale_hash_guard_unit(self) -> None:
        # Directly exercise the stale-Hash guard function: a context hash that no
        # longer matches the on-disk file must be rejected (fail-closed).
        asset_id = "git-review"
        entry = self.fx.registry["rules"][0]  # git-review
        path = entry["path"]
        raw = (self.fx.root / path).read_bytes()
        wrong_hash = _sha256_bytes(raw + b"stale")
        diagnostics: list[str] = []
        result = _read_payload_bytes(
            self.registry,
            resolve_agent_context(self.registry, route_id="review.pr", phase="review",
                                  changed_paths=[]),
            asset_id=asset_id,
            path_value=path,
            expected_sha256=wrong_hash,
            diagnostics=diagnostics,
        )
        self.assertIsNone(result)
        self.assertTrue(any("stale Hash" in d for d in diagnostics))

    def test_public_resolver_stale_hash_race_fails_closed(self) -> None:
        # I4: prove the PUBLIC chain (resolve_agent_projection) fails closed when
        # the same canonical file changes between Context resolution and the
        # Projection payload re-read. We patch _read_payload_bytes to append to
        # the payload file (simulating a concurrent writer) right before the
        # projection re-reads it, so the re-read Hash differs from the Context.
        original_read = projection._read_payload_bytes

        def racing_read(reg, context, *, asset_id, path_value, expected_sha256, diagnostics):
            try:
                resolved = resolve_repo_path(reg.root, path_value)
                if resolved.is_file():
                    with resolved.open("a", encoding="utf-8") as fh:
                        fh.write("\n# concurrent-writer-race\n")
            except (OSError, ValueError):
                pass
            return original_read(
                reg, context, asset_id=asset_id,
                path_value=path_value, expected_sha256=expected_sha256,
                diagnostics=diagnostics,
            )

        with mock.patch.object(projection, "_read_payload_bytes", side_effect=racing_read):
            p = resolve_agent_projection(
                self.registry, route_id="ui.qml", phase="implement",
                changed_paths=["apps/a.qml"],
            )
        self.assertTrue(p.blocked)
        self.assertTrue(any("stale Hash" in d for d in p.diagnostics))

    def test_zero_tool_private_write(self) -> None:
        # Projection resolution must not create any files in tool-private dirs.
        markers = (
            self.fx.root / ".opencode",
            self.fx.root / ".claude",
            self.fx.root / ".github" / "instructions",
            self.fx.root / ".omo",
        )
        self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",),
                      include_shadow=True,
                      selected_conditional_skill_ids=["huayan-ui-ux"])
        for marker in markers:
            self.assertFalse(marker.exists(), f"tool-private path was created: {marker}")

    def test_cli_subprocess_zero_write_and_json_parseable(self) -> None:
        # I5: run the CLI as a subprocess against a clean temp fixture with
        # bytecode disabled; the JSON must be parseable, the emitted-content
        # hash must match metadata, and no file may be created or modified
        # (including no __pycache__ bytecode).
        cli = ROOT / "show_agent_projection.py"

        def snapshot(root: Path) -> dict[str, str]:
            state: dict[str, str] = {}
            for p in root.rglob("*"):
                if p.is_file():
                    state[str(p.relative_to(root))] = _sha256_bytes(p.read_bytes())
            return state

        before = snapshot(self.fx.root)
        result = subprocess.run(
            [sys.executable, "-B", str(cli), "--repo-root", str(self.fx.root),
             "--route", "ui.qml", "--phase", "implement",
             "--changed-path", "apps/a.qml",
             "--emit-content", "--format", "json"],
            capture_output=True,
        )
        self.assertEqual(result.returncode, 0, result.stderr.decode("utf-8", "replace"))
        raw = result.stdout
        data = json.loads(raw.decode("utf-8"))  # must be parseable UTF-8 JSON
        ec = data["emitted_content"]
        self.assertEqual(
            hashlib.sha256(ec.encode("utf-8")).hexdigest(),
            data["required_payload_text_hash"],
        )
        after = snapshot(self.fx.root)
        self.assertEqual(before, after, "CLI must not create or modify any file")
        self.assertFalse((self.fx.root / "__pycache__").exists())

    def test_always_cross_cutting_auto_and_other_not(self) -> None:
        p = self._resolve(route_id="ui.qml", phase="implement", changed_paths=("apps/a.qml",))
        payload = {a.id for a in p.required_payload_assets}
        self.assertIn("security", payload)      # always (all tasks)
        # autonomous-execution is non-always cross-cutting in the fixture.
        self.assertNotIn("autonomous-execution", payload)
        cand = {c.id for c in p.conditional_candidates}
        self.assertIn("autonomous-execution", cand)


if __name__ == "__main__":
    unittest.main()
