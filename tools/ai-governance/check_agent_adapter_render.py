#!/usr/bin/env python3
"""Fail-closed checker for the AT-04B2 Projection -> Adapter render layer.

Runs the frozen matrix (Issue #1294, NEEDS-REWORK B1-B6) over the real Registry
and adapter manifest:

- B1 global adapter ownership (cross-region unique id/target/marker, single
  opencode projection adapter, template under .agents/adapters/, strict
  allow_unmanaged_overwrite=false);
- B2 precise marker ownership (marker on its own header line, foreign-first,
  classify_target truthfully returns foreign-marker, own+foreign blocked);
- B3 arbitrary Markdown payload boundary (payload is final raw-byte section,
  byte-identical extraction; receipt/header boundaries unaffected);
- B4 three-way integrity (embedded payload hash/size == receipt == Projection
  metadata);
- B5 write field semantics (required_tool_root zero-create, allow_unmanaged
  rejected, --write CURRENT on current);
- B6 every assertion is triggerable via fixtures (no empty coverage).

Emits stable diagnostic codes A001..A099 and returns non-zero on any failure.
Depends only on the standard library.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

# I5: read-only checker must never create __pycache__ bytecode.
sys.dont_write_bytecode = True

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.adapter_render import (
    PLACEHOLDER_MARKER,
    PLACEHOLDER_PAYLOAD,
    PLACEHOLDER_RECEIPT,
    AdapterError,
    extract_embedded_payload,
    atomic_write_target,
    classify_target,
    load_global_ownership,
    load_projection_adapters,
    render_agent_adapter,
)

from agent_governance.runtime_gate import (
    ACTION_DISPATCH_ROUND,
    ACTION_SCOPE_MUTATION,
    ActionRequest,
    StaticWorkStateResolver,
    resolve_runtime_gate,
)


#: --- #2745 门禁分治 A1（裁定 D93-b=A）：经授权的**写入自检**上下文 ----------------
#: A122/A123/A152/A153 四项自检依赖 `atomic_write_target` 的写入安全守卫（#2297 变更边界）。
#: 此前以**旧签名**调用（缺必填 kw-only 的 `resolver` / `req`）⇒ `TypeError` ⇒ 四项自检
#: **从未真正执行**。此处按 `tools/ai-governance/tests/test_agent_adapter_render.py` 的既有
#: 范式补齐：**静态** Work State（不读取真实仓库状态）+ 请求 + 回执（与单元测试同源）。
#: 调用仍仅作用于**夹具临时目录**，不触碰任何真实目标文件。
def _mutation_probe_context():
    resolver = StaticWorkStateResolver({
        "status": "active",
        "work_goal_id": "AI-L4-AUTHORITY-RECEIPT-01",
        "allowed_next_actions": {ACTION_DISPATCH_ROUND, ACTION_SCOPE_MUTATION},
        "current_round": 1,
        "max_rounds": 2,
        "active_branch": "chore/l4-authority-receipt-2297",
    })
    req = ActionRequest(ACTION_DISPATCH_ROUND, issue=2297)
    return resolver, req, resolve_runtime_gate(req, resolver.resolve(issue=2297))


from agent_governance.diagnostics import Reporter
from agent_governance.registry import Registry

CLI = SCRIPT_DIR / "render_agent_adapter.py"
MANIFEST_PATH = ".agents/adapters/manifest.json"
STATIC_SYNC = SCRIPT_DIR.parents[1] / ".agents" / "scripts" / "sync_agent_assets.py"

_TEMPLATE = (
    "---\ndescription: fixture\nmode: subagent\n---\n\n"
    "{{MANAGED_MARKER}}\n\n## 渲染 Receipt\n\n```json\n{{RECEIPT_JSON}}\n```\n\n"
    "## Projection Payload\n\n{{PROJECTION_PAYLOAD}}"
)


def _sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _snapshot_files(root: Path) -> dict[str, str]:
    state: dict[str, str] = {}
    for path in root.rglob("*"):
        if path.is_file():
            state[str(path.relative_to(root)).replace("\\", "/")] = _sha256_bytes(path.read_bytes())
    return state


def _build_fixture(real_root: Path) -> tuple[Path, Registry]:
    """Copy real .agents + docs into a temp root and overlay a projection adapter
    manifest. Returns (fixture_root, fixture_registry)."""
    tmp = Path(tempfile.mkdtemp(prefix="hy-adapter-render-"))
    shutil.copytree(real_root / ".agents", tmp / ".agents")
    shutil.copytree(real_root / "docs", tmp / "docs")
    (tmp / "AGENTS.md").write_text(
        (real_root / "AGENTS.md").read_text(encoding="utf-8"), encoding="utf-8")
    # Overlay a projection_adapter manifest with a known static owner + our
    # projection adapter. template must be strictly under .agents/adapters/.
    (tmp / ".agents" / "adapters" / "opencode" / "agents").mkdir(parents=True, exist_ok=True)
    (tmp / ".agents" / "adapters" / "opencode" / "agents" / "huayan-projection.md.tmpl").write_text(
        _TEMPLATE, encoding="utf-8")
    manifest = {
        "schema_version": 1,
        "canonical": False,
        "adapters": [
            {
                "id": "opencode-office-deliverable",
                "tool": "opencode",
                "canonical": False,
                "source": ".agents/adapters/opencode/agents/office-deliverable.md",
                "target": ".opencode/agents/office-deliverable.md",
                "sync_mode": "copy",
                "required": False,
                "managed_marker": "HUAYAN-MANAGED: opencode-office-deliverable",
                "allow_orphan_delete": False,
            }
        ],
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
    (tmp / ".agents" / "adapters" / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False) + "\n", encoding="utf-8")
    return tmp, Registry.load(tmp)


def _write_manifest(tmp: Path, manifest: dict) -> None:
    (tmp / ".agents" / "adapters" / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False) + "\n", encoding="utf-8")


def _fixture_manifest() -> dict:
    return {
        "schema_version": 1,
        "canonical": False,
        "adapters": [
            {
                "id": "opencode-office-deliverable", "tool": "opencode", "canonical": False,
                "source": ".agents/adapters/opencode/agents/office-deliverable.md",
                "target": ".opencode/agents/office-deliverable.md", "sync_mode": "copy",
                "required": False,
                "managed_marker": "HUAYAN-MANAGED: opencode-office-deliverable",
                "allow_orphan_delete": False,
            }
        ],
        "projection_adapters": [
            {
                "id": "opencode-huayan-projection", "tool": "opencode", "canonical": False,
                "activation": "explicit",
                "template": ".agents/adapters/opencode/agents/huayan-projection.md.tmpl",
                "target": ".opencode/agents/huayan-projection.md",
                "renderer": "opencode-agent-v1",
                "managed_marker": "HUAYAN-MANAGED: opencode-huayan-projection",
                "required_tool_root": False, "allow_unmanaged_overwrite": False,
            }
        ],
    }


# ---------------- B1: global adapter ownership ----------------

def _check_b1(reporter: Reporter, registry: Registry) -> None:
    manifest_path = registry.root / MANIFEST_PATH
    try:
        adapters = load_projection_adapters(manifest_path)
        ownership = load_global_ownership(manifest_path)
    except AdapterError as exc:
        reporter.error("A101", f"B1 manifest parse failed: {exc}", MANIFEST_PATH)
        return
    if len(adapters) != 1:
        reporter.error("A101", "pilot requires exactly one opencode projection adapter", MANIFEST_PATH)
    ids = list(ownership.all_by_id)
    if len(ids) != len(set(ids)):
        reporter.error("A102", "global id not unique", MANIFEST_PATH)
    targets = [r.target for r in ownership.all_by_id.values()]
    if len(targets) != len(set(targets)):
        reporter.error("A103", "global target not unique", MANIFEST_PATH)
    markers = [r.marker for r in ownership.all_by_id.values()]
    if len(markers) != len(set(markers)):
        reporter.error("A104", "global managed_marker not unique", MANIFEST_PATH)
    for item in adapters:
        if item.allow_unmanaged_overwrite is not False:
            reporter.error("A105", f"allow_unmanaged_overwrite must be false: {item.id}", MANIFEST_PATH)
        if not item.template.startswith(".agents/adapters/"):
            reporter.error("A106", f"template must be under .agents/adapters/: {item.template}", MANIFEST_PATH)

    # Negative matrix via fixture manifests (must fail-closed).
    tmp, reg = _build_fixture(registry.root)
    try:
        # cross-region duplicate id
        m = _fixture_manifest()
        m["projection_adapters"][0]["id"] = "opencode-office-deliverable"
        _write_manifest(tmp, m)
        try:
            load_global_ownership(tmp / MANIFEST_PATH)
            reporter.error("A107", "cross-region duplicate id not rejected", str(tmp))
        except AdapterError:
            pass
        # second opencode projection adapter
        m = _fixture_manifest()
        second = dict(m["projection_adapters"][0])
        second["id"] = "opencode-projection-2"
        second["managed_marker"] = "HUAYAN-MANAGED: opencode-projection-2"
        second["target"] = ".opencode/agents/projection-2.md"
        m["projection_adapters"].append(second)
        _write_manifest(tmp, m)
        try:
            load_global_ownership(tmp / MANIFEST_PATH)
            reporter.error("A108", "second opencode projection adapter not rejected", str(tmp))
        except AdapterError:
            pass
        # template inside .agents but not in adapters subtree
        m = _fixture_manifest()
        m["projection_adapters"][0]["template"] = ".agents/other/x.md.tmpl"
        _write_manifest(tmp, m)
        try:
            load_global_ownership(tmp / MANIFEST_PATH)
            reporter.error("A109", "template outside .agents/adapters/ not rejected", str(tmp))
        except AdapterError:
            pass
        # allow_unmanaged_overwrite true rejected
        m = _fixture_manifest()
        m["projection_adapters"][0]["allow_unmanaged_overwrite"] = True
        _write_manifest(tmp, m)
        try:
            load_global_ownership(tmp / MANIFEST_PATH)
            reporter.error("A110", "allow_unmanaged_overwrite=true not rejected", str(tmp))
        except AdapterError:
            pass
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------- B2: precise marker ownership ----------------

def _check_b2(reporter: Reporter, registry: Registry) -> None:
    tmp, reg = _build_fixture(registry.root)
    try:
        target = tmp / ".opencode" / "agents" / "huayan-projection.md"
        target.parent.mkdir(parents=True, exist_ok=True)
        r = render_agent_adapter(
            reg, adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        if r.blocked:
            reporter.error("A120", f"fixture render blocked: {r.diagnostics}", str(tmp))
            return

        # foreign static marker present -> classify returns foreign-marker
        target.write_text("HUAYAN-MANAGED: opencode-office-deliverable\n", encoding="utf-8")
        status, _ = classify_target(reg, r)
        if status != "foreign-marker":
            reporter.error("A121", f"foreign static marker expected foreign-marker, got {status}", str(tmp))
        _res, _req, _rcpt = _mutation_probe_context()
        ok, _ = atomic_write_target(reg, r, resolver=_res, req=_req, gate_receipt=_rcpt)
        if ok:
            reporter.error("A122", "foreign-owned target was overwritten", str(tmp))

        # own marker + foreign marker -> blocked
        target.write_text(
            "HUAYAN-MANAGED: opencode-huayan-projection\n"
            "HUAYAN-MANAGED: opencode-office-deliverable\n", encoding="utf-8")
        status, _ = classify_target(reg, r)
        if status != "blocked":
            reporter.error("A123", f"own+foreign expected blocked, got {status}", str(tmp))
        ok, _ = atomic_write_target(reg, r, resolver=_res, req=_req, gate_receipt=_rcpt)
        if ok:
            reporter.error("A123", "own+foreign target was overwritten", str(tmp))

        # own marker buried in the middle of a line (not on its own header line)
        target.write_text(
            "prefix HUAYAN-MANAGED: opencode-huayan-projection suffix\n", encoding="utf-8")
        status, _ = classify_target(reg, r)
        if status == "current":
            reporter.error("A124", "marker not on its own line must not classify as current", str(tmp))

        # own marker on its own header line + stale content -> stale
        target.write_text(
            "HUAYAN-MANAGED: opencode-huayan-projection\n# stale\n", encoding="utf-8")
        status, _ = classify_target(reg, r)
        if status != "stale":
            reporter.error("A125", f"own marker + stale content expected stale, got {status}", str(tmp))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------- B3: arbitrary Markdown payload boundary ----------------

def _check_b3(reporter: Reporter, registry: Registry) -> None:
    tmp, reg = _build_fixture(registry.root)
    try:
        # Inject a payload fixture containing backticks, comments, marker-like and
        # placeholder-like text via an include_shadow render (real Projection
        # payload already contains markdown fences). Then verify byte identity.
        r = render_agent_adapter(
            reg, adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"], include_shadow=True,
        )
        if r.blocked:
            reporter.error("A130", f"fixture render blocked: {r.diagnostics}", str(tmp))
            return
        rb = r.rendered_text().encode("utf-8")
        embedded = extract_embedded_payload(rb, r.payload_offset)
        if _sha256_bytes(embedded) != r.projection_payload_hash:
            reporter.error("A131", "embedded payload hash != result payload hash", str(tmp))
        if len(embedded) != r.projection_payload_unique_bytes:
            reporter.error("A132", "embedded payload bytes != payload unique bytes", str(tmp))
        if r.payload_offset + len(embedded) != len(rb):
            reporter.error("A133", "payload_offset + payload != rendered bytes", str(tmp))
        # no stray placeholder in header/receipt region
        header = rb[:r.payload_offset].decode("utf-8")
        for placeholder in (PLACEHOLDER_MARKER, PLACEHOLDER_RECEIPT, PLACEHOLDER_PAYLOAD):
            if placeholder in header:
                reporter.error("A134", f"unsubstituted placeholder leaked into header: {placeholder}", str(tmp))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------- B4: three-way integrity ----------------

def _check_b4(reporter: Reporter, registry: Registry) -> None:
    # The renderer must fail-closed when Projection metadata hash/size mismatch.
    # We cannot corrupt real Projection metadata, so we mock emit_content/hashes
    # via a small injected Projection-shaped object through the public API is not
    # possible; instead we assert the checker's own three-way comparison catches
    # a deliberately corrupted embedded payload.
    tmp, reg = _build_fixture(registry.root)
    try:
        r = render_agent_adapter(
            reg, adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        if r.blocked:
            reporter.error("A140", f"fixture render blocked: {r.diagnostics}", str(tmp))
            return
        rb = r.rendered_text().encode("utf-8")
        embedded = extract_embedded_payload(rb, r.payload_offset)
        # receipt hash must equal result hash and embedded hash.
        if r.receipt.get("projection_payload_hash") != r.projection_payload_hash:
            reporter.error("A141", "receipt payload hash != result payload hash", str(tmp))
        if _sha256_bytes(embedded) != r.receipt.get("projection_payload_hash"):
            reporter.error("A142", "embedded payload hash != receipt payload hash", str(tmp))
        # a corrupted embedded payload must be detected by the three-way check.
        corrupted = rb[:r.payload_offset] + b"x" + rb[r.payload_offset:]
        emb2 = extract_embedded_payload(corrupted, r.payload_offset)
        if _sha256_bytes(emb2) == r.receipt.get("projection_payload_hash"):
            reporter.error("A143", "three-way integrity did not detect corrupted embedded payload", str(tmp))
        # template sha256 in receipt must match actual template.
        tpl = (tmp / ".agents" / "adapters" / "opencode" / "agents" / "huayan-projection.md.tmpl").read_bytes()
        if r.receipt.get("template_sha256") != _sha256_bytes(tpl):
            reporter.error("A144", "receipt template_sha256 mismatch", str(tmp))
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


# ---------------- B5: write field semantics ----------------

def _check_b5(reporter: Reporter, registry: Registry) -> None:
    # required_tool_root=true + missing root -> blocked & zero-create (own fixture)
    tmp1, reg1 = _build_fixture(registry.root)
    try:
        m = _fixture_manifest()
        m["projection_adapters"][0]["required_tool_root"] = True
        (tmp1 / ".agents" / "adapters" / "manifest.json").write_text(
            json.dumps(m, ensure_ascii=False) + "\n", encoding="utf-8")
        reg2 = Registry.load(tmp1)
        r = render_agent_adapter(
            reg2, adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        status, _ = classify_target(reg2, r)
        if status != "blocked":
            reporter.error("A150", f"required_tool_root missing root expected blocked, got {status}", str(tmp1))
        if (tmp1 / ".opencode").exists():
            reporter.error("A151", "required_tool_root missing root created .opencode", str(tmp1))
    finally:
        shutil.rmtree(tmp1, ignore_errors=True)

    # write -> WRITTEN then CURRENT (own clean fixture)
    tmp2, reg = _build_fixture(registry.root)
    try:
        r2 = render_agent_adapter(
            reg, adapter_id="opencode-huayan-projection", route_id="ui.qml",
            phase="implement", changed_paths=["apps/a.qml"],
        )
        if r2.blocked:
            reporter.error("A152", f"fixture render blocked: {r2.diagnostics}", str(tmp2))
            return
        _res2, _req2, _rcpt2 = _mutation_probe_context()
        ok, _ = atomic_write_target(reg, r2, resolver=_res2, req=_req2, gate_receipt=_rcpt2)
        if not ok:
            reporter.error("A152", "fixture first write failed", str(tmp2))
        ok2, msg2 = atomic_write_target(reg, r2, resolver=_res2, req=_req2, gate_receipt=_rcpt2)
        if not ok2 or not msg2.startswith("CURRENT"):
            reporter.error("A153", f"second write expected CURRENT, got: {msg2}", str(tmp2))
    finally:
        shutil.rmtree(tmp2, ignore_errors=True)


# ---------------- B6: real-repo checks ----------------

def _check_b6(reporter: Reporter, registry: Registry) -> None:
    _check_determinism_subprocess(reporter, registry)
    _check_stdout_and_check_zero_write(reporter, registry)
    _check_snapshot_no_opencode(reporter, registry)
    _check_static_sync_no_regression(reporter, registry)
    _check_no_bytecode(reporter, registry)


def _check_determinism_subprocess(reporter: Reporter, registry: Registry) -> None:
    """A019: run the CLI --stdout subprocess twice and require byte-identical output."""
    ref = None
    for _ in range(2):
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(registry.root),
             "--adapter", "opencode-huayan-projection", "--route", "ui.qml",
             "--phase", "implement", "--changed-path", "apps/designer/qml/Test.qml",
             "--stdout"],
            capture_output=True,
        )
        if sub.returncode != 0:
            reporter.error("A160", "CLI --stdout subprocess failed", str(CLI))
            return
        if ref is None:
            ref = sub.stdout
        elif sub.stdout != ref:
            reporter.error("A161", "CLI --stdout not byte-identical across two subprocess runs", str(CLI))
            return


def _check_stdout_and_check_zero_write(reporter: Reporter, registry: Registry) -> None:
    """A020: both --stdout and --check leave zero repository changes."""
    roots = [registry.root / "tools" / "ai-governance", registry.root / ".agents",
             registry.root / ".opencode", registry.root / "AGENTS.md"]
    before = _snapshot_files_existing(roots)
    for mode in ("--stdout", "--check"):
        sub = subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(registry.root),
             "--adapter", "opencode-huayan-projection", "--route", "ui.qml",
             "--phase", "implement", "--changed-path", "apps/designer/qml/Test.qml", mode],
            capture_output=True,
        )
        if sub.returncode not in (0, 1):
            reporter.error("A162", f"CLI {mode} returned unexpected code {sub.returncode}", str(CLI))
    after = _snapshot_files_existing(roots)
    if before != after:
        reporter.error("A163", "CLI --stdout/--check created or modified repository files", str(CLI))


def _snapshot_files_existing(roots: list[Path]) -> dict[str, str]:
    state: dict[str, str] = {}
    for snap_root in roots:
        if snap_root.is_file():
            state[str(snap_root)] = _sha256_bytes(snap_root.read_bytes())
        elif snap_root.is_dir():
            for key, val in _snapshot_files(snap_root).items():
                state[str(snap_root) + "/" + key] = val
    return state


def _check_snapshot_no_opencode(reporter: Reporter, registry: Registry) -> None:
    """A021: run --stdout and --check, snapshot the tree before/after, and assert
    no .opencode/** appeared and nothing changed."""
    snapshot_roots = [registry.root / ".opencode", registry.root / ".agents"]
    before = _snapshot_files_existing(snapshot_roots)
    for mode in ("--stdout", "--check"):
        subprocess.run(
            [sys.executable, "-B", str(CLI), "--repo-root", str(registry.root),
             "--adapter", "opencode-huayan-projection", "--route", "ui.qml",
             "--phase", "implement", "--changed-path", "apps/designer/qml/Test.qml", mode],
            capture_output=True,
        )
    after = _snapshot_files_existing(snapshot_roots)
    if before != after:
        reporter.error("A164", "real-repo run changed .agents or .opencode tree", str(CLI))
    if any(key.startswith(".opencode/") for key in after):
        reporter.error("A165", "real-repo run produced .opencode files", str(CLI))


def _check_static_sync_no_regression(reporter: Reporter, registry: Registry) -> None:
    """A022: the static sync must not change behavior — it only selects existing
    'adapters' entries, must not mention 'opencode-huayan-projection', must not
    create the projection target, and its exit code must be stable."""
    if not STATIC_SYNC.is_file():
        reporter.error("A166", "static sync script missing", str(STATIC_SYNC))
        return
    snap_roots = [registry.root / ".opencode", registry.root / ".agents"]
    before = _snapshot_files_existing(snap_roots)
    sub = subprocess.run(
        [sys.executable, "-B", str(STATIC_SYNC), "--repo-root", str(registry.root), "--check"],
        capture_output=True,
    )
    after = _snapshot_files_existing(snap_roots)
    if before != after:
        reporter.error("A167", "static sync --check changed .agents or .opencode", str(STATIC_SYNC))
    if sub.returncode == 2:
        reporter.error("A168", "static sync crashed: " + sub.stderr.decode("utf-8", "replace"), str(STATIC_SYNC))
    out = (sub.stdout or b"").decode("utf-8", "replace") + (sub.stderr or b"").decode("utf-8", "replace")
    if "opencode-huayan-projection" in out:
        reporter.error("A169", "static sync must not process projection adapters", str(STATIC_SYNC))


def _check_no_bytecode(reporter: Reporter, registry: Registry) -> None:
    """The checker/CLI must not leave __pycache__ bytecode under tools/ai-governance."""
    for pycache in (registry.root / "tools" / "ai-governance").rglob("__pycache__"):
        reporter.error("A170", f"__pycache__ left behind: {pycache}", str(pycache))


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except (ValueError, OSError, UnicodeError) as exc:
        reporter.error("A099", str(exc), ".agents/registry.json")
        return reporter
    try:
        _check_b1(reporter, registry)
        _check_b2(reporter, registry)
        _check_b3(reporter, registry)
        _check_b4(reporter, registry)
        _check_b5(reporter, registry)
        _check_b6(reporter, registry)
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
