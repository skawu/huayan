#!/usr/bin/env python3
"""无样式散值门禁（OWNER.EXPERIENCE `设计系统.md:98` 的实现；裁定 D105-b=A，2026-09-19）。

契约：
  * **token 事实源之外的 QML 不得新增硬编码色值**（`#RRGGBB`）；
  * **白名单**（工业图元/设备本体色、Runtime 模板/场景）整体豁免；
  * **测试文件豁免**（裁定 D114-c=A，2026-09-20）：`apps/*/tests/**` 与 `tst_*.qml` 内的
    色字面值是**测试期望值（契约）**而非 UI 样式，不属"散值"。若把期望值计入"待收敛散值"，
    会诱导把断言替换成 token 引用（**断言自证**：`compare(actual, "#eaf2ff")` →
    `compare(actual, tokens.pageTextPrimary)`），从而掩盖真实回归——批 3 首轮即踩此坑
    （`tst_controls.qml` 被改 ⇒ `Designer.DesignSystem.StateMatrix` 由绿转红）。故整体豁免、
    并禁止对测试文件做任何 token 化替换。
  * **基线**：产品 UI 存量散值按文件计数冻结（`qml_style_scatter_baseline.json`），
    **只挡新增 / 只挡超基线**，不改存量、不阻断既有文件；
  * 本检查器**只读**：不会自动改写基线（避免'自我放宽'）。
    需要更新基线时用 `--print-baseline` 输出 JSON，经 Human 审阅后手工落盘。
"""
from __future__ import annotations

import argparse
import json
import os
import re
import sys
from pathlib import Path

HEX_RE = re.compile(r"#[0-9A-Fa-f]{6}\b")

# 7 个 token/theme 源：其内的色值即"事实源本身"，不属散值
TOKEN_FILES = frozenset({
    "HyTokens.qml",
    "HyTheme.qml",
    "HySharedDesignTokens.qml",
    "HyThemeTokens.qml",
    "ThemeTokens.qml",
    "HyDesignTokens.qml",
    "HyPrototypeTheme.qml",
})

# 白名单：图元本体色 / 场景装饰（按裁定 D104-b 的建议边界）
WHITELIST_PREFIXES = (
    "apps/common/qml/components/equipment/",
    "apps/common/qml/components/process/",
    "apps/common/qml/components/video/",
    "apps/common/qml/components/industrial/",
    "apps/runtime/templates/",
)

BASELINE_FILE = Path(__file__).with_name("qml_style_scatter_baseline.json")


def _norm(path: Path, root: Path) -> str:
    return path.relative_to(root).as_posix()


def _qml_files(root: Path) -> list[Path]:
    apps = root / "apps"
    if not apps.is_dir():
        return []
    found: list[Path] = []
    for dirpath, dirnames, filenames in os.walk(apps):
        dirnames[:] = [d for d in dirnames if d not in {".git", "build", "__pycache__"}]
        for name in filenames:
            if name.endswith(".qml"):
                found.append(Path(dirpath) / name)
    return sorted(found)


def is_test_qml(rel: str) -> bool:
    """测试文件豁免（裁定 D114-c=A）：其色字面值是**期望值（契约）**，不是 UI 样式。

    对测试文件做 token 化替换会把断言改成自证（掩盖真实回归），故这类文件既不计入
    散值基线、也禁止被替换。
    """
    name = Path(rel).name
    return name.startswith("tst_") or "/tests/" in rel or rel.startswith("tests/")


def is_exempt(rel: str) -> bool:
    if Path(rel).name in TOKEN_FILES:
        return True
    if is_test_qml(rel):
        return True
    return rel.startswith(WHITELIST_PREFIXES)


def count_hex(path: Path) -> int:
    try:
        text = path.read_text(encoding="utf-8", errors="replace")
    except OSError:
        return 0
    return len(HEX_RE.findall(text))


def scan(root: Path) -> dict[str, int]:
    counts: dict[str, int] = {}
    for path in _qml_files(root):
        rel = _norm(path, root)
        if is_exempt(rel):
            continue
        n = count_hex(path)
        if n:
            counts[rel] = n
    return counts


def load_baseline() -> dict[str, object]:
    if not BASELINE_FILE.is_file():
        return {"baseline_total": 0, "files": {}}
    return json.loads(BASELINE_FILE.read_text(encoding="utf-8"))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="QML 无样式散值门禁（只挡新增）")
    parser.add_argument("--root", default=".")
    parser.add_argument("--print-baseline", action="store_true",
                        help="仅输出当前基线 JSON（不写盘、不判定）")
    args = parser.parse_args(argv)

    root = Path(args.root).resolve()
    current = scan(root)

    if args.print_baseline:
        payload = {
            "baseline_total": sum(current.values()),
            "file_count": len(current),
            "files": dict(sorted(current.items())),
        }
        print(json.dumps(payload, ensure_ascii=False, indent=2, sort_keys=True))
        return 0

    baseline = load_baseline()
    allowed = {str(k): int(v) for k, v in dict(baseline.get("files") or {}).items()}

    violations: list[str] = []
    for rel, n in sorted(current.items()):
        limit = allowed.get(rel)
        if limit is None:
            violations.append(
                f"{rel}: {n} hardcoded hex value(s) in a file with no baseline entry")
        elif n > limit:
            violations.append(f"{rel}: {n} hardcoded hex value(s) > baseline {limit}")

    for rel in sorted(allowed):
        if rel not in current:
            continue  # 存量减少属改进，不报错（基线只挡新增）

    total = sum(current.values())
    allowed_total = sum(allowed.values())
    for v in violations:
        print(f"[ERROR] QSS001 {v}")
    print(
        "summary: product-ui hex={0} (baseline {1}) files={2} exempt_whitelist={3} "
        "violations={4}".format(total, allowed_total, len(current),
                                len(WHITELIST_PREFIXES), len(violations)))
    return 1 if violations else 0


if __name__ == "__main__":
    sys.exit(main())
