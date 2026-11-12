#!/usr/bin/env python3
# 工作区位置无关的 Stop Hook 启动器。
#
# 解决的问题：settings.json 的 hooks.Stop 命令不能硬编码绝对路径（如 F:/workspace/...），
# 否则仓库迁移到其它目录即失效。本启动器从 hook 输入（stdin JSON）中的 cwd 字段取得工程根目录，
# 定位同处 .codebuddy/hooks/ 的 stop_check.py 并执行，原样透传 stdin；若 cwd 缺失则回退到
# 进程 cwd 或向上查找 .codebuddy。如此命令可写为相对路径，仓库迁到任意目录都能工作。
#
# 自身找不到 stop_check.py 时 fail-open（退出码 0，不阻断 IDE），避免检查脚本缺失导致 IDE 无法结束。
import json
import os
import subprocess
import sys


def _resolve_project_root(stdin_cwd, process_cwd):
    # 优先使用 hook 输入里的 cwd（IDE 提供的工程根目录）
    candidates = []
    if stdin_cwd:
        candidates.append(stdin_cwd)
    candidates.append(process_cwd)
    for base in candidates:
        if base and os.path.isdir(os.path.join(base, ".codebuddy", "hooks")):
            return base
    # 向上回退查找
    cur = process_cwd
    while cur and cur != os.path.dirname(cur):
        if os.path.isdir(os.path.join(cur, ".codebuddy", "hooks")):
            return cur
        cur = os.path.dirname(cur)
    return process_cwd


def main():
    raw = sys.stdin.buffer.read()
    process_cwd = os.getcwd()
    stdin_cwd = None
    try:
        stdin_cwd = json.loads(raw.decode("utf-8", "replace")).get("cwd")
    except Exception:
        pass
    root = _resolve_project_root(stdin_cwd, process_cwd)
    script = os.path.join(root, ".codebuddy", "hooks", "stop_check.py")
    if not os.path.isfile(script):
        sys.stderr.write("[stop-launcher] 找不到 stop_check.py: %s\n" % script)
        sys.exit(0)  # fail-open
    result = subprocess.run([sys.executable, script], input=raw)
    sys.exit(result.returncode)


if __name__ == "__main__":
    main()
