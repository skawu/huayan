#!/usr/bin/env python3
"""Static drift audit for Huayan Designer UI.

Reports:
- HyTokens.* names referenced by Designer QML but absent from HyTokens.qml
- raw hex colours in Designer QML
- hard-coded pixel font sizes
- local Rectangle+MouseArea button patterns
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

ROOT_PROPERTY = re.compile(r"^\s*readonly\s+property\s+\w+\s+(\w+)\s*:", re.M)
TOKEN_USE = re.compile(r"\bHyTokens\.([A-Za-z_]\w*)")
HEX_COLOUR = re.compile(r"#[0-9A-Fa-f]{3,8}\b")
FONT_PX = re.compile(r"font\.pixelSize\s*:\s*(\d+)")
MOUSE_AREA = re.compile(r"\bMouseArea\s*\{")


def collect_tokens(tokens_path: Path) -> set[str]:
    text = tokens_path.read_text(encoding="utf-8-sig", errors="replace")
    return set(ROOT_PROPERTY.findall(text))


def scan_qml(files: list[Path], tokens: set[str]) -> dict[str, list[str]]:
    report: dict[str, list[str]] = {
        "missing_tokens": [],
        "raw_colours": [],
        "hardcoded_fonts": [],
        "mouse_areas": [],
    }
    for path in files:
        text = path.read_text(encoding="utf-8-sig", errors="replace")
        lines = text.splitlines()
        for used in sorted(set(TOKEN_USE.findall(text)) - tokens):
            report["missing_tokens"].append(f"{path}: HyTokens.{used}")
        for number, line in enumerate(lines, 1):
            code = line.split("//", 1)[0]
            if HEX_COLOUR.search(code):
                report["raw_colours"].append(f"{path}:{number}: {line.strip()}")
            match = FONT_PX.search(line)
            if match:
                report["hardcoded_fonts"].append(
                    f"{path}:{number}: font.pixelSize={match.group(1)}"
                )
            if MOUSE_AREA.search(line):
                report["mouse_areas"].append(f"{path}:{number}: MouseArea")
    return report


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("repo", help="repository root")
    parser.add_argument(
        "--scope",
        default="apps/designer/qml",
        help="QML scope relative to repo (default: apps/designer/qml)",
    )
    parser.add_argument(
        "--tokens",
        default="apps/common/qml/Huayan/DesignSystem/HyTokens.qml",
        help="HyTokens.qml relative to repo",
    )
    args = parser.parse_args()

    repo = Path(args.repo)
    tokens_path = repo / args.tokens
    scope = repo / args.scope
    if not tokens_path.is_file() or not scope.is_dir():
        print("AUDIT_PATH_INVALID")
        return 2

    tokens = collect_tokens(tokens_path)
    files = sorted(scope.rglob("*.qml"))
    report = scan_qml(files, tokens)

    for key, items in report.items():
        print(f"[{key}] count={len(items)}")
        for item in items[:80]:
            print(item)
        if len(items) > 80:
            print(f"... {len(items) - 80} more")

    blocking = bool(report["missing_tokens"])
    print("AUDIT_RESULT=" + ("FAIL" if blocking else "PASS"))
    return 1 if blocking else 0


if __name__ == "__main__":
    raise SystemExit(main())
