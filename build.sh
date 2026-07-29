#!/usr/bin/env bash
# ============================================================================
#  Huayan 统一构建入口（Linux / POSIX）
#
#  这是 build.cmd 在 Linux 下的同形薄入口。它不实现任何构建逻辑，仅定位
#  Python 并转发参数到 tools/build/huayan_build.py，与 Windows 侧 build.cmd
#  使用完全相同的命令模型（build.cmd doctor / dev / release ...）。
#  它不是第二套构建系统，而是同一唯一入口在 POSIX 下的别名。
# ============================================================================
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENTRY="$SCRIPT_DIR/tools/build/huayan_build.py"

if command -v python3 >/dev/null 2>&1; then
    PY=python3
elif command -v python >/dev/null 2>&1; then
    PY=python
else
    echo "[FAIL] 未找到 Python。请安装 Python 3.11+ 并加入 PATH。" >&2
    exit 1
fi

exec "$PY" "$ENTRY" "$@"
