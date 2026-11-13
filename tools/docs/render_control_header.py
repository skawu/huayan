#!/usr/bin/env python3
"""从 YAML Front Matter 渲染本地化文档控制表。"""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


FRONTMATTER_RE = re.compile(r"\A---\s*\n(.*?)\n---\s*\n", re.DOTALL)
KEY_VALUE_RE = re.compile(r"^([a-z][a-z0-9_]*):\s*(.*)$")
CONTROL_RE = re.compile(
    r"<!-- DOC-CONTROL:BEGIN -->.*?<!-- DOC-CONTROL:END -->",
    re.DOTALL,
)


def metadata(text: str) -> dict[str, str]:
    match = FRONTMATTER_RE.match(text)
    if not match:
        raise ValueError("缺少 YAML Front Matter")
    values = {}
    for line in match.group(1).splitlines():
        item = KEY_VALUE_RE.match(line)
        if item:
            values[item.group(1)] = item.group(2).strip().strip("\"'")
    return values


def render(meta: dict[str, str], locale_rules: dict) -> str:
    labels = locale_rules["control_labels"]
    roles = locale_rules.get("roles", {})
    empty = locale_rules["empty"]
    baseline = meta.get("product_baseline", "")
    if baseline == "all":
        baseline = locale_rules["baseline_all"]
    values = [
        meta["doc_id"],
        meta["document_revision"],
        meta["lifecycle"],
        baseline,
        roles.get(meta.get("owner", ""), meta.get("owner", empty)),
        roles.get(meta.get("approver", ""), meta.get("approver", empty)),
        empty if meta.get("effective_on") in {None, "", "null"} else meta["effective_on"],
        empty if meta.get("last_reviewed") in {None, "", "null"} else meta["last_reviewed"],
    ]
    return "\n".join(
        [
            "<!-- DOC-CONTROL:BEGIN -->",
            f"| {labels[0]} | {labels[1]} | {labels[2]} | {labels[3]} |",
            "|---|---|---|---|",
            f"| {values[0]} | {values[1]} | {values[2]} | {values[3]} |",
            "",
            f"| {labels[4]} | {labels[5]} | {labels[6]} | {labels[7]} |",
            "|---|---|---|---|",
            f"| {values[4]} | {values[5]} | {values[6]} | {values[7]} |",
            "<!-- DOC-CONTROL:END -->",
        ]
    )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("paths", nargs="*")
    parser.add_argument("--root", default=".")
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    rules = json.loads((root / "tools/docs/rules.json").read_text(encoding="utf-8"))
    paths = [Path(item) for item in args.paths]
    if not paths:
        paths = []
        for locale in rules["locales"]:
            locale_root = root / "docs" / locale
            if locale_root.exists():
                paths.extend(sorted(locale_root.rglob("*.md")))

    changed = []
    for input_path in paths:
        path = input_path if input_path.is_absolute() else root / input_path
        text = path.read_text(encoding="utf-8")
        meta = metadata(text)
        locale = meta["locale"]
        expected = render(meta, rules["locales"][locale])
        match = CONTROL_RE.search(text)
        if not match:
            raise ValueError(f"{path.relative_to(root)} 缺少文档控制表标记")
        if match.group(0) != expected:
            changed.append(path)
            if not args.check:
                path.write_text(
                    text[: match.start()] + expected + text[match.end() :],
                    encoding="utf-8",
                )

    if changed and args.check:
        for path in changed:
            print(f"控制表需要重新生成：{path.relative_to(root)}")
        return 1
    print(f"文档控制表检查完成：{len(paths)} 篇，差异 {len(changed)} 篇。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
