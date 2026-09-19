#!/usr/bin/env python3
"""Check that GitHub metadata uses Chinese as the main language."""

from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import re
import sys


CJK_RE = re.compile(r"[\u4e00-\u9fff]")
LATIN_RE = re.compile(r"[A-Za-z]")
TYPE_PREFIX_RE = re.compile(r"^(feat|fix|docs|arch|chore|ci|test|refactor|style|perf|build)(\([^)]+\))?:\s*", re.I)
GITHUB_KEYWORD_RE = re.compile(
    r"\b(close|closes|closed|fix|fixes|fixed|resolve|resolves|resolved|ref|refs)\s+#\d+\b",
    re.I,
)
PUNCTUATION_RE = re.compile(r"[\s\-_:,.;，。；：、()（）\[\]【】]*")


def strip_allowed_syntax(text: str) -> str:
    text = TYPE_PREFIX_RE.sub("", text.strip())
    text = GITHUB_KEYWORD_RE.sub("", text)
    return text


def is_allowed_syntax_only(text: str) -> bool:
    body = strip_allowed_syntax(text)
    return PUNCTUATION_RE.fullmatch(body) is not None


def is_chinese_primary(text: str) -> bool:
    if is_allowed_syntax_only(text):
        return True

    body = strip_allowed_syntax(text)
    cjk_count = len(CJK_RE.findall(body))
    latin_count = len(LATIN_RE.findall(body))
    if cjk_count == 0:
        return False
    return cjk_count >= max(1, latin_count // 2)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("texts", nargs="*", help="Metadata text to check")
    args = parser.parse_args()

    failed: list[str] = []
    for text in args.texts:
        if not is_chinese_primary(text):
            failed.append(text)

    if failed:
        print("GitHub metadata language check failed:")
        for item in failed:
            print(f"- {item}")
        return 1

    print("GitHub metadata language check passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
