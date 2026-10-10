#!/usr/bin/env python3
"""Classify changed paths for Huayan CI build selection."""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable


CODE_SUFFIXES = (".cpp", ".h", ".hpp", ".cxx")
CODE_PREFIXES = ("src/", "apps/", "services/", "tests/", "cmake/")
UI_PREFIXES = ("qml/", "assets/", "apps/common/qml/")
DOCS_GOVERNANCE_PREFIXES = (
    "docs/",
    ".github/",
    ".agents/",
    ".omo/",
    "openspec/",
    "tools/ai-governance/",
    "tools/project/",
    "tools/ai-governance/",
)


@dataclass(frozen=True)
class Classification:
    category: str
    requires_qt_build: bool
    run_windows: bool


def _is_code_path(path: str) -> bool:
    name = Path(path).name
    return (
        path.endswith(CODE_SUFFIXES)
        or name == "CMakeLists.txt"
        or path == "CMakeLists.txt"
        or path == "resources.qrc"
        or path.startswith(CODE_PREFIXES)
    )


def _is_ui_path(path: str) -> bool:
    return path.endswith(".qml") or path.startswith(UI_PREFIXES)


def _is_docs_governance_path(path: str) -> bool:
    return (
        path.startswith(DOCS_GOVERNANCE_PREFIXES)
        or path == "README.md"
        or (path.startswith("README_") and path.endswith(".md"))
    )


def classify(paths: Iterable[str], *, full_matrix: bool = False) -> Classification:
    if full_matrix:
        return Classification("manual-full-matrix", True, True)

    category = "docs-governance-only"
    requires_qt_build = False

    for raw_path in paths:
        path = raw_path.strip().replace("\\", "/")
        if not path:
            continue

        if path.startswith(("release/", "deploy/")):
            return Classification("release-deploy", True, True)

        # UI/QML must be identified before the generic apps/ code prefix.
        # A later C++/CMake change still promotes the overall category to code.
        if _is_ui_path(path):
            if category != "code":
                category = "qml-or-ui"
            requires_qt_build = True
            continue

        if _is_code_path(path):
            category = "code"
            requires_qt_build = True
            continue

        if _is_docs_governance_path(path):
            continue

        category = "code"
        requires_qt_build = True

    return Classification(category, requires_qt_build, False)


def _bool_text(value: bool) -> str:
    return "true" if value else "false"


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("paths", nargs="*")
    parser.add_argument("--full-matrix", action="store_true")
    parser.add_argument("--github-output")
    args = parser.parse_args()

    result = classify(args.paths, full_matrix=args.full_matrix)
    lines = [
        f"category={result.category}",
        f"requires_qt_build={_bool_text(result.requires_qt_build)}",
        f"run_windows={_bool_text(result.run_windows)}",
    ]

    if args.github_output:
        with open(args.github_output, "a", encoding="utf-8") as output:
            output.write("\n".join(lines) + "\n")

    for line in lines:
        print(line)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
