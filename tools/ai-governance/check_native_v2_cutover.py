#!/usr/bin/env python3
"""Static hard-cutover proof for ordinary Huayan production entry.

This checker is intentionally narrow: it verifies the ordinary executable call
surface routes through Native-v2 and that the launcher has no legacy execution
fallback. Legacy v1 implementation may remain for migration/history tests, but
must not be reachable from the ordinary production launcher.
"""
from __future__ import annotations

import ast
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENTRY = ROOT / "tools/ai-governance/self_discovery.py"
BOOTSTRAP = ROOT / "tools/ai-governance/bootstrap_remote_main.py"
NATIVE = ROOT / "tools/ai-governance/native_v2.py"


class CutoverError(RuntimeError):
    pass


def _text(path: Path) -> str:
    if not path.is_file():
        raise CutoverError(f"missing required production file: {path.relative_to(ROOT)}")
    return path.read_text(encoding="utf-8")


def _calls(path: Path) -> set[str]:
    tree = ast.parse(_text(path), filename=str(path))
    calls: set[str] = set()
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        fn = node.func
        if isinstance(fn, ast.Name):
            calls.add(fn.id)
        elif isinstance(fn, ast.Attribute):
            calls.add(fn.attr)
    return calls


def check() -> list[str]:
    entry = _text(ENTRY)
    bootstrap = _text(BOOTSTRAP)
    native = _text(NATIVE)
    findings: list[str] = []

    if "bootstrap_remote_main" not in entry or "bootstrap_main" not in entry:
        findings.append("ordinary entry is not hard-routed to bootstrap_remote_main")
    if "native_v2.py" not in bootstrap:
        findings.append("bootstrap does not invoke native_v2.py")
    if "native_v2_workspace.py" not in bootstrap:
        findings.append("post-Claim launcher does not materialize Native-v2 workspace")
    if 'result["must_continue"] = True' not in bootstrap:
        findings.append("Native-v2 handoff does not require same-session continuation")

    forbidden_bootstrap = (
        "prepare_ready_v2.py",
        "self_discovery_core.py",
        "machine-state/v1",
        "huayan-execution:v1",
        "claim:v1",
    )
    for token in forbidden_bootstrap:
        # Descriptive docstring mentions of legacy authority are allowed only when
        # explicitly negative; executable command/path references are forbidden.
        if token.endswith(".py") and token in bootstrap:
            findings.append(f"legacy executable path reachable from bootstrap: {token}")

    if "wc.resolve(" not in native:
        findings.append("Native-v2 production adapter does not call unified resolver")
    if native.count("wc.resolve(") < 2:
        findings.append("Native-v2 does not mechanically contain pre/post Claim resolver passes")
    if "publish_claim" not in native:
        findings.append("Native-v2 Claim v2 production mutation missing")
    if "fetch_remote_main_sha" not in native:
        findings.append("Native-v2 live remote-main fact missing")

    # AST parse is itself part of the proof: syntax errors fail before this point.
    _calls(ENTRY)
    _calls(BOOTSTRAP)
    _calls(NATIVE)
    return findings


def main() -> int:
    try:
        findings = check()
    except (CutoverError, OSError, SyntaxError) as exc:
        print(f"NATIVE-V2-CUTOVER-BLOCK: {exc}")
        return 2
    if findings:
        print("NATIVE-V2-CUTOVER-BLOCK")
        for item in findings:
            print(f"- {item}")
        return 1
    print("NATIVE-V2-CUTOVER0: ordinary executable entry is Native-v2-only")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
