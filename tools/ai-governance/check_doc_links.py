#!/usr/bin/env python3
"""Check local Markdown links in Huayan docs.

Default mode is advisory. Use --strict to return non-zero when broken local file
links are found.
"""

from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import re
import sys
from pathlib import Path
from urllib.parse import unquote

LINK_RE = re.compile(r"\[[^\]]+\]\(([^)]+)\)")
DEFAULT_ROOTS = ["README.md", "README_CN.md", "docs"]
SKIP_PREFIXES = ("http://", "https://", "mailto:", "#")


def iter_markdown(root: Path, targets: list[str]) -> list[Path]:
    files: list[Path] = []
    for target in targets:
        path = root / target
        if not path.exists():
            continue
        if path.is_file() and path.suffix == ".md":
            files.append(path)
        elif path.is_dir():
            files.extend(p for p in path.rglob("*.md") if p.is_file())
    return sorted(set(files))


def normalize_target(raw: str) -> str:
    target = raw.strip().split()[0]
    target = target.split("#", 1)[0]
    return unquote(target)


def should_skip(target: str) -> bool:
    if not target:
        return True
    return target.startswith(SKIP_PREFIXES)


def check_file(root: Path, path: Path) -> list[str]:
    issues: list[str] = []
    text = path.read_text(encoding="utf-8")
    for line_no, line in enumerate(text.splitlines(), start=1):
        for match in LINK_RE.finditer(line):
            target = normalize_target(match.group(1))
            if should_skip(target):
                continue
            candidate = (path.parent / target).resolve()
            try:
                candidate.relative_to(root.resolve())
            except ValueError:
                issues.append(f"{path}:{line_no}: link escapes repository: {target}")
                continue
            if not candidate.exists():
                issues.append(f"{path}:{line_no}: broken local link: {target}")
    return issues


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan Markdown local links.")
    parser.add_argument("paths", nargs="*", default=DEFAULT_ROOTS)
    parser.add_argument("--strict", action="store_true", help="Return non-zero when issues are found")
    args = parser.parse_args()

    root = Path.cwd()
    issues: list[str] = []
    for path in iter_markdown(root, args.paths):
        issues.extend(check_file(root, path))

    if issues:
        print("Document link issues:", file=sys.stderr)
        for issue in issues:
            print(f"- {issue}", file=sys.stderr)
        return 1 if args.strict else 0

    print("Document link check passed.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
