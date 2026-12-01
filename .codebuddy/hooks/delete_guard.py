#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""PreToolUse 删除守卫（工作区内路径级判定）。

作用域：仅对删除类操作做决策；其余调用一律静默放行给常规权限链。

决策模型（fail-safe，默认不输出 = 回退常规审批）：
  allow  工作区内 + 非受保护 + 未跟踪 或 build/ 下可再生成
  deny   工作区外 / 受保护路径 / git clean / git reset --hard / 无法解析路径
  (无输出) 其余情形（含已跟踪源码）——交回常规权限链弹窗确认

输入：stdin 的 PreToolUse JSON（tool_name / tool_input / cwd）
输出：stdout 的 hookSpecificOutput.permissionDecision，exit 0
"""

import json
import os
import re
import subprocess
import sys

# .codebuddy/hooks/delete_guard.py -> 仓库根
_SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
FALLBACK_ROOT = os.path.dirname(os.path.dirname(_SCRIPT_DIR))

PROTECTED_REL = (
    ".git",
    ".codebuddy/mcp.json",
    ".codebuddy/settings.json",
    ".codebuddy/settings.local.json",
    ".codebuddy/rules",
    ".codebuddy/memory",
    ".codebuddy/hooks",
    ".agents",
    "AGENTS.md",
)

DELETE_BIN = {"rm", "rmdir", "del", "erase", "rd", "remove-item", "ri", "rd/s"}
CATASTROPHIC = {"format", "diskpart", "cipher", "takeown", "icacls"}

# shell 操作符切分（忽略引号内的内容）
_SPLIT_RE = re.compile(r"(?:&&|\|\||;|\|)")


def _git(root, *args):
    try:
        r = subprocess.run(
            ["git", "-C", root, *args],
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=20,
        )
        return r.returncode, r.stdout
    except Exception:
        return -1, ""


def resolve_root(cwd):
    for base in (cwd, FALLBACK_ROOT):
        if not base:
            continue
        code, out = _git(base, "rev-parse", "--show-toplevel")
        if code == 0 and out.strip():
            return os.path.normpath(out.strip())
    return FALLBACK_ROOT


def split_quoted(cmd):
    """按空白切分并保留引号内整体，返回 token 列表。"""
    return re.findall(r'"[^"]*"|\'[^\']*\'|\S+', cmd or "")


def tokens_of(fragment):
    return [t.strip("\"'") for t in split_quoted(fragment)]


def is_flag(tok):
    if not tok:
        return False
    return tok[0] in "-/"


def has_tracked_content(root, rel):
    """rel 指向的文件或目录下是否存在被 git 跟踪的内容。"""
    code, out = _git(root, "ls-files", "--", rel)
    if code != 0:
        return True  # git 不可用或路径异常 -> 保守视为有跟踪内容
    return bool(out.strip())


def classify(root, raw_path):
    """返回 (verdict, detail)。verdict in {'safe','unsafe','deny'}。"""
    if not raw_path:
        return "unsafe", "empty path"
    p = raw_path.replace("/", os.sep)
    if not os.path.isabs(p):
        p = os.path.join(root, p)
    p = os.path.normpath(p)

    try:
        rel = os.path.relpath(p, root)
    except ValueError:
        return "deny", "drive mismatch: %s" % raw_path
    if rel.startswith(".."):
        return "deny", "outside workspace: %s" % raw_path

    rel_fwd = rel.replace(os.sep, "/")
    if rel_fwd == "." or rel_fwd == "":
        return "deny", "workspace root"
    for prot in PROTECTED_REL:
        if rel_fwd == prot or rel_fwd.startswith(prot + "/"):
            return "deny", "protected path: %s" % rel_fwd

    first = rel_fwd.split("/")[0]
    if first == "build":
        return "safe", "regenerable build artifact: %s" % rel_fwd

    if has_tracked_content(root, rel_fwd):
        return "unsafe", "tracked by git: %s" % rel_fwd
    return "safe", "untracked: %s" % rel_fwd


def extract_paths(tokens):
    """从删除类子命令中抽取路径参数，跳过 flag。"""
    if not tokens:
        return []
    head = os.path.basename(tokens[0]).lower()
    rest = tokens[1:]

    if head == "git":
        return rest[1:] if len(rest) > 1 else []

    out = []
    for t in rest:
        if is_flag(t):
            continue
        out.append(t)
    return out


def scan_command(root, command):
    """返回 (verdict, detail)。"""
    if not command:
        return "unsafe", "empty command"
    worst = ("none", "")

    def bump(v, d):
        nonlocal worst
        order = {"none": 0, "safe": 1, "unsafe": 2, "deny": 3}
        if order[v] > order[worst[0]]:
            worst = (v, d)

    for frag in _SPLIT_RE.split(command):
        toks = tokens_of(frag)
        if not toks:
            continue
        head = os.path.basename(toks[0]).lower()

        if head in CATASTROPHIC:
            return "deny", "catastrophic command: %s" % head

        if head == "git":
            sub = toks[1].lower() if len(toks) > 1 else ""
            if sub == "clean":
                return "deny", "git clean is forbidden"
            if sub == "reset" and "--hard" in [t.lower() for t in toks[2:]]:
                return "deny", "git reset --hard requires explicit approval"
            continue

        if head in DELETE_BIN or head.endswith("/s"):
            paths = extract_paths(toks)
            if not paths:
                return "unsafe", "no explicit path in delete command"
            for p in paths:
                bump(*classify(root, p))

    return worst


def main():
    try:
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    except Exception:
        pass

    try:
        payload = json.loads(sys.stdin.read() or "{}")
    except Exception:
        return 0  # 解析失败 -> 静默，交给常规链

    tool = payload.get("tool_name") or ""
    ti = payload.get("tool_input") or {}
    root = resolve_root(payload.get("cwd"))

    if tool == "delete_file":
        verdict, detail = classify(root, ti.get("target_file") or ti.get("path") or "")
    elif tool.lower() == "bash":
        verdict, detail = scan_command(root, ti.get("command") or "")
    else:
        return 0

    if verdict not in ("allow_deny_map",):
        pass
    if verdict == "safe":
        decision, reason = "allow", "workspace-internal untracked/regenerable: %s" % detail
    elif verdict == "deny":
        decision, reason = "deny", "blocked by delete_guard: %s" % detail
    else:
        return 0  # unsafe / none -> 回退常规审批

    json.dump(
        {
            "hookSpecificOutput": {
                "hookEventName": "PreToolUse",
                "permissionDecision": decision,
                "permissionDecisionReason": reason,
            }
        },
        sys.stdout,
        ensure_ascii=False,
    )
    sys.stdout.write("\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
