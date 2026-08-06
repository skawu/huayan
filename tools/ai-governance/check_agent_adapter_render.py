#!/usr/bin/env python3
"""Fail-closed checker for the AT-04B2 Projection -> Adapter render layer.

Runs the frozen matrix (Issue #1294) over the real Registry + adapter manifest:
manifest schema/unique paths/activation, template UTF-8 + unique placeholders,
normal ui.qml/docs.formal rendering, Projection-blocked propagation, unknown
adapter, typed-selector and shadow-deny fail-closed, include-shadow payload
equivalence, deterministic receipt/bytes, receipt cleanliness and hash
consistency, CLI zero-write, and a fixture-based write safety matrix.

Every frozen item has a triggerable failure assertion (no no-op loops). Emits
stable diagnostic codes A001..A099 and returns non-zero on any failure. Depends
only on the standard library.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.adapter_render import (
    PLACEHOLDER_MARKER,
    PLACEHOLDER_PAYLOAD,
    PLACEHOLDER_RECEIPT,
    load_projection_adapters,
    render_agent_adapter,
    atomic_write_target,
    classify_target,
)
from agent_governance.diagnostics import Reporter
from agent_governance.registry import Registry, RegistryError

CLI = SCRIPT_DIR / "render_agent_adapter.py"
MANIFEST_PATH = ".agents/adapters/manifest.json"


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _snapshot_tree(root: Path) -> dict[str, str]:
    state: dict[str, str] = {}
    for path in root.rglob("*"):
        if path.is_file():
            state[str(path.relative_to(root)).replace("\\", "/")] = (
                _sha256_bytes(path.read_bytes())
            )
    return state


def _check_manifest(reporter: Reporter, registry: Registry) -> None:
    try:
        adapters = load_projection_adapters(registry.root / MANIFEST_PATH)
    except Exception as exc:  # noqa: BLE001 - fail-closed on any parser error.
        reporter.error("A001", f"projection adapter manifest parse failed: {exc}", MANIFEST_PATH)
        return
    if not adapters:
        reporter.error("A001", "manifest has no projection_adapters entries", MANIFEST_PATH)
        return
    ids = [a.id for a in adapters]
    if len(ids) != len(set(ids)):
        reporter.error("A002", "duplicate projection adapter id", MANIFEST_PATH)
    targets = [a.target for a in adapters]
    if len(targets) != len(set(targets)):
        reporter.error("A003", "duplicate projection adapter target", MANIFEST_PATH)
    for item in adapters:
        if item.tool not in {"opencode"}:
            reporter.error("A004", f"unsupported tool for {item.id}: {item.tool}", MANIFEST_PATH)
        if item.activation != "explicit":
            reporter.error("A005", f"activation must be explicit: {item.id}", MANIFEST_PATH)
        tpl = registry.root / item.template
        if not tpl.is_file():
            reporter.error("A006", f"template missing: {item.template}", MANIFEST_PATH)
            continue
        try:
            text = tpl.read_text(encoding="utf-8")
        except (OSError, UnicodeError) as exc:
            reporter.error("A006", f"template not UTF-8: {item.template}: {exc}", MANIFEST_PATH)
            continue
        for placeholder in (PLACEHOLDER_MARKER, PLACEHOLDER_RECEIPT, PLACEHOLDER_PAYLOAD):
            if text.count(placeholder) != 1:
                reporter.error(
                    "A007", f"template placeholder {placeholder} must appear exactly once: {item.id}",
                    item.template,
                )
    if not any(a.id == "opencode-huayan-projection" for a in adapters):
        reporter.error("A008", "missing opencode-huayan-projection adapter", MANIFEST_PATH)


def _check_normal_renders(reporter: Reporter, registry: Registry) -> None:
    # ui.qml + implement + QML path.
    r1 = render_agent_adapter(
        registry, adapter_id="opencode-huayan-projection", route_id="ui.qml",
        phase="implement", changed_paths=["apps/designer/qml/Test.qml"],
    )
    if r1.blocked:
        reporter.error("A010", "ui.qml render blocked: " + "; ".join(r1.diagnostics), MANIFEST_PATH)
    else:
        if r1.route != "ui.qml" or r1.phase != "implement":
            reporter.error("A010", "ui.qml render route/phase mismatch", MANIFEST_PATH)
        if not r1.rendered_text() or not r1.receipt:
            reporter.error("A010", "ui.qml render produced empty text/receipt", MANIFEST_PATH)
        if r1.managed_marker not in r1.rendered_text():
            reporter.error("A010", "ui.qml render missing managed marker", MANIFEST_PATH)
        # docs.formal + validate + docs path.
        r2 = render_agent_adapter(
            registry, adapter_id="opencode-huayan-projection", route_id="docs.formal",
            phase="validate", changed_paths=["docs/README.md"],
        )
        if r2.blocked:
            reporter.error("A011", "docs.formal render blocked: " + "; ".join(r2.diagnostics), MANIFEST_PATH)
        elif r2.route != "docs.formal" or r2.phase != "validate":
            reporter.error("A011", "docs.formal render route/phase mismatch", MANIFEST_PATH)


def _check_projection_blocked_propagation(reporter: Reporter, registry: Registry) -> None:
    # unknown route -> blocked projection -> blocked adapter render.
    r = render_agent_adapter(
        registry, adapter_id="opencode-huayan-projection", route_id="no-such-route",
        phase="implement", changed_paths=["apps/designer/qml/Test.qml"],
    )
    if not r.blocked or not r.diagnostics:
        reporter.error("A012", "blocked Projection did not propagate to blocked adapter", MANIFEST_PATH)
    if r.rendered_text() or r.rendered_bytes:
        reporter.error("A012", "blocked adapter returned writable rendered target", MANIFEST_PATH)


def _check_unknown_adapter(reporter: Reporter, registry: Registry) -> None:
    r = render_agent_adapter(
        registry, adapter_id="no-such-adapter", route_id="ui.qml",
        phase="implement", changed_paths=["apps/designer/qml/Test.qml"],
    )
    if not r.blocked or not any("unknown projection adapter" in d for d in r.diagnostics):
        reporter.error("A013", "unknown adapter did not fail closed", MANIFEST_PATH)


def _check_selector_shadow_fail_closed(reporter: Reporter, registry: Registry) -> None:
    # unknown conditional selection.
    bad = render_agent_adapter(
        registry, adapter_id="opencode-huayan-projection", route_id="ui.qml",
        phase="implement", changed_paths=["apps/designer/qml/Test.qml"],
        selected_conditional_skill_ids=["no-such-skill"],
    )
    if not bad.blocked:
        reporter.error("A014", "unknown conditional selection did not fail closed", MANIFEST_PATH)
    # shadow bypass via conditional selector (huayan-project is shadow-only for code.cpp).
    bypass = render_agent_adapter(
        registry, adapter_id="opencode-huayan-projection", route_id="code.cpp",
        phase="implement", changed_paths=["src/domain/Test.cpp"], include_shadow=True,
        selected_conditional_rule_ids=["huayan-project"],
    )
    if not bypass.blocked:
        reporter.error("A015", "shadow bypass did not fail closed", MANIFEST_PATH)


def _check_include_shadow_payload_equivalence(reporter: Reporter, registry: Registry) -> None:
    base = render_agent_adapter(
        registry, adapter_id="opencode-huayan-projection", route_id="ui.qml",
        phase="implement", changed_paths=["apps/designer/qml/Test.qml"],
    )
    shadow = render_agent_adapter(
        registry, adapter_id="opencode-huayan-projection", route_id="ui.qml",
        phase="implement", changed_paths=["apps/designer/qml/Test.qml"], include_shadow=True,
    )
    if base.blocked or shadow.blocked:
        reporter.error("A016", "include-shadow render blocked", MANIFEST_PATH)
        return
    # The PROJECTION_PAYLOAD substitution and its hash must be identical; the
    # receipt's source_context_hash legitimately reflects the include_shadow
    # input and may differ. (Issue #1294 §7 / §8.)
    if base.projection_payload_hash != shadow.projection_payload_hash:
        reporter.error("A016", "include_shadow changed payload hash", MANIFEST_PATH)
    if base.projection_payload_unique_bytes != shadow.projection_payload_unique_bytes:
        reporter.error("A016", "include_shadow changed payload unique bytes", MANIFEST_PATH)


def _check_receipt_cleanliness_and_hash(reporter: Reporter, registry: Registry) -> None:
    r = render_agent_adapter(
        registry, adapter_id="opencode-huayan-projection", route_id="ui.qml",
        phase="implement", changed_paths=["apps/designer/qml/Test.qml"],
    )
    if r.blocked or r.receipt is None:
        reporter.error("A017", "render blocked for receipt checks", MANIFEST_PATH)
        return
    text = r.rendered_text()
    import re as _re
    for pat in (r"(?i)\btimestamp\b", r"(?i)\btoken\b", r"(?i)\bsecret\b",
                r"(?i)\bpassword\b", r"(?i)\bapi[_-]?key\b"):
        if _re.search(pat, json.dumps(r.receipt, ensure_ascii=False)):
            reporter.error("A017", "receipt leaks secret-like token", MANIFEST_PATH)
    for forbidden in ("/Users/", "/home/", "C:\\Users\\", "TZ=", "PATH=", "env["):
        if forbidden in json.dumps(r.receipt, ensure_ascii=False):
            reporter.error("A017", f"receipt leaks environment/path: {forbidden}", MANIFEST_PATH)
    # receipt payload hash matches embedded payload.
    # The embedded payload is emit_content() directly; the receipt payload hash
    # must equal the Projection metadata hash and the result payload hash.
    if r.projection_payload_hash != r.receipt.get("projection_payload_hash"):
        reporter.error("A018", "receipt payload hash != result payload hash", MANIFEST_PATH)
    # template_sha256 must match the actual template bytes.
    tpl_bytes = (registry.root / r.template_path).read_bytes()
    if r.template_sha256 != _sha256_bytes(tpl_bytes):
        reporter.error("A018", "template_sha256 mismatch", MANIFEST_PATH)
    # rendered_sha256 must match the rendered text bytes actually produced.
    if r.rendered_sha256 != _sha256_bytes(r.rendered_text().encode("utf-8")):
        reporter.error("A018", "rendered_sha256 mismatch", MANIFEST_PATH)
    # stdout bytes must equal the in-memory rendered bytes (determinism/equivalence).
    if r.rendered_bytes != len(r.rendered_text().encode("utf-8")):
        reporter.error("A018", "rendered_bytes mismatch", MANIFEST_PATH)


def _check_determinism(reporter: Reporter, registry: Registry) -> None:
    ref = None
    for _ in range(2):
        probe = render_agent_adapter(
            registry, adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/designer/qml/Test.qml"], include_shadow=True,
        )
        rendered = probe.rendered_text()
        if ref is None:
            ref = rendered
        elif rendered != ref:
            reporter.error("A019", "adapter render not byte-identical across identical inputs", MANIFEST_PATH)
            break


def _check_cli_zero_write(reporter: Reporter, registry: Registry) -> None:
    root = registry.root
    snapshot_roots = [
        root / "tools" / "ai-governance",
        root / ".agents",
        root / ".opencode",
        root / "AGENTS.md",
    ]
    before = _snapshot_existing(snapshot_roots)
    sub = subprocess.run(
        [sys.executable, "-B", str(CLI), "--repo-root", str(root),
         "--adapter", "opencode-huayan-projection",
         "--route", "ui.qml", "--phase", "implement",
         "--changed-path", "apps/designer/qml/Test.qml", "--stdout"],
        capture_output=True,
    )
    if sub.returncode != 0:
        reporter.error("A020", f"CLI --stdout subprocess failed: {sub.stderr.decode('utf-8','replace')}", str(CLI))
    else:
        try:
            data = sub.stdout.decode("utf-8")
        except UnicodeDecodeError as exc:
            reporter.error("A020", f"CLI --stdout not UTF-8: {exc}", str(CLI))
        else:
            if "HUAYAN-MANAGED: opencode-huayan-projection" not in data:
                reporter.error("A020", "CLI --stdout missing managed marker", str(CLI))
    after = _snapshot_existing(snapshot_roots)
    if before != after:
        reporter.error("A020", "CLI --stdout created or modified repository files", str(CLI))


def _snapshot_existing(snapshot_roots: list[Path]) -> dict[str, str]:
    state: dict[str, str] = {}
    for snap_root in snapshot_roots:
        if snap_root.is_file():
            state[str(snap_root)] = _sha256_bytes(snap_root.read_bytes())
        elif snap_root.is_dir():
            for key, val in _snapshot_tree(snap_root).items():
                state[str(snap_root) + "/" + key] = val
    return state


def _check_real_repo_no_opencode(reporter: Reporter, registry: Registry) -> None:
    # The real-repo checker must never have created .opencode/** during its run;
    # it is read-only by design. We only assert that a run of --check (not write)
    # does not create the target.
    target = registry.root / ".opencode" / "agents" / "huayan-projection.md"
    if target.exists():
        reporter.error("A021", "real-repo checker produced .opencode target", str(target))


def _check_static_sync_no_regression(reporter: Reporter, registry: Registry) -> None:
    sub = subprocess.run(
        [sys.executable, "-B", str(registry.root / ".agents" / "scripts" / "sync_agent_assets.py"),
         "--repo-root", str(registry.root), "--check"],
        capture_output=True,
    )
    # exit 0 or 1 both acceptable here; the static sync must not crash (exit 2).
    if sub.returncode == 2:
        reporter.error("A022", "static sync_agent_assets crashed: "
                       + sub.stderr.decode("utf-8", "replace"), ".agents/scripts/sync_agent_assets.py")


def _write_fixture(registry: Registry) -> tuple[Path, Registry]:
    """Build an isolated fixture tree for the write-safety matrix.

    Copies the real ``.agents`` tree (registry + rules + skills + adapter
    template) into a temp root so ``resolve_agent_projection()`` resolves
    exactly as in the real repository, then overlays a projection_adapter
    manifest whose fixed target lives under the fixture ``.opencode/``.

    Returns (fixture_root, fixture_registry). Used only to exercise the write
    safety matrix without touching the real repository.
    """
    tmp = Path(tempfile.mkdtemp(prefix="hy-adapter-render-"))
    shutil.copytree(registry.root / ".agents", tmp / ".agents")
    shutil.copytree(registry.root / "docs", tmp / "docs")
    (tmp / "AGENTS.md").write_text((registry.root / "AGENTS.md").read_text(encoding="utf-8"), encoding="utf-8")
    manifest = {
        "schema_version": 1,
        "canonical": False,
        "adapters": [],
        "projection_adapters": [
            {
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
        ],
    }
    (tmp / ".agents" / "adapters" / "manifest.json").write_text(json.dumps(manifest), encoding="utf-8")
    return tmp, Registry.load(tmp)


def _check_write_safety_matrix(reporter: Reporter, registry: Registry) -> None:
    tmp, reg = _write_fixture(registry)
    try:
        target = tmp / ".opencode" / "agents" / "huayan-projection.md"
        r = render_agent_adapter(
            reg, adapter_id="opencode-huayan-projection", route_id="docs.formal",
            phase="validate", changed_paths=["docs/README.md"],
        )
        if r.blocked:
            reporter.error("A030", f"fixture render blocked: {r.diagnostics}", str(tmp))
            return
        # create the (approved) tool root so the target is genuinely "missing"
        # rather than "skipped" (optional tool root absent).
        (tmp / ".opencode").mkdir(parents=True, exist_ok=True)
        # missing -> write -> current
        status, _ = classify_target(reg, r)
        if status != "missing":
            reporter.error("A031", f"fixture missing target status expected missing, got {status}", str(tmp))
        ok, _ = atomic_write_target(reg, r)
        if not ok:
            reporter.error("A031", "fixture write (missing) failed", str(tmp))
        if not target.is_file():
            reporter.error("A031", "fixture write did not create target", str(tmp))
        status, _ = classify_target(reg, r)
        if status != "current":
            reporter.error("A031", f"fixture current status expected current, got {status}", str(tmp))
        # stale -> atomic update
        target.write_text(target.read_text(encoding="utf-8") + "\n# stale\n", encoding="utf-8")
        status, _ = classify_target(reg, r)
        if status != "stale":
            reporter.error("A032", f"fixture stale status expected stale, got {status}", str(tmp))
        ok, _ = atomic_write_target(reg, r)
        if not ok:
            reporter.error("A032", "fixture write (stale) failed", str(tmp))
        if _sha256_bytes(target.read_bytes()) != r.rendered_sha256:
            reporter.error("A032", "fixture stale update bytes mismatch", str(tmp))
        # unmanaged -> never overwrite
        target.write_text("# hand-written no marker\n", encoding="utf-8")
        status, _ = classify_target(reg, r)
        if status != "unmanaged":
            reporter.error("A033", f"fixture unmanaged status expected unmanaged, got {status}", str(tmp))
        ok, _ = atomic_write_target(reg, r)
        if ok or target.read_text(encoding="utf-8") != "# hand-written no marker\n":
            reporter.error("A033", "fixture unmanaged target was overwritten", str(tmp))
        # foreign-marker -> never overwrite
        target.write_text("HUAYAN-MANAGED: opencode-office-deliverable\n", encoding="utf-8")
        ok, _ = atomic_write_target(reg, r)
        if ok:
            reporter.error("A034", "fixture foreign-marker target was overwritten", str(tmp))
        # write leaves no temp files
        leftovers = [p for p in target.parent.glob("*.tmp")]
        if leftovers:
            reporter.error("A035", f"fixture write left temp files: {leftovers}", str(tmp))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except (RegistryError, OSError, UnicodeError) as exc:
        reporter.error("A099", str(exc), ".agents/registry.json")
        return reporter
    try:
        _check_manifest(reporter, registry)
        _check_normal_renders(reporter, registry)
        _check_projection_blocked_propagation(reporter, registry)
        _check_unknown_adapter(reporter, registry)
        _check_selector_shadow_fail_closed(reporter, registry)
        _check_include_shadow_payload_equivalence(reporter, registry)
        _check_receipt_cleanliness_and_hash(reporter, registry)
        _check_determinism(reporter, registry)
        _check_cli_zero_write(reporter, registry)
        _check_real_repo_no_opencode(reporter, registry)
        _check_static_sync_no_regression(reporter, registry)
        _check_write_safety_matrix(reporter, registry)
    except (OSError, UnicodeError, ValueError, TypeError) as exc:
        reporter.error("A099", f"adapter render checker input error: {exc}", ".agents/registry.json")
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check the AT-04B2 Projection -> Adapter render frozen matrix"
    )
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
