#!/usr/bin/env python3
from pathlib import Path

root = Path(__file__).resolve().parents[2]
path = root / "README.md"
text = path.read_text(encoding="utf-8")

replacements = {
    "- Runtime：装载并执行已发布工程，提供状态订阅、动作闭环、告警趋势、诊断和现场运行能力。":
    "- Runtime：接纳并装载 RuntimePackage，执行其中的 RuntimeSnapshot，提供状态订阅、动作闭环、告警趋势、诊断和现场运行能力。",
    "## 应用入口\n":
    "## 当前开发与调试入口\n",
}

for old, new in replacements.items():
    count = text.count(old)
    if count != 1:
        raise RuntimeError(f"README.md: expected one occurrence of {old!r}, got {count}")
    text = text.replace(old, new, 1)

marker = """```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

可执行文件和演示工程以当前构建配置和发布说明为准。"""
replacement = """```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project <project-file.hy>
```

`HuayanRuntime --project <project-file.hy>` 是当前代码存在的开发/兼容入口，用于实现验证和迁移，不代表生产 Runtime 获准直接装载 ProjectDocument。目标生产链固定为 `Release Baseline → RuntimeSnapshot → RuntimePackage → Admission / Activation`，生产 Runtime 只装载已接纳 RuntimePackage。

可执行文件和演示工程以当前构建配置和发布说明为准；当前实现状态由代码和测试判断，不得反向修改正式产品语义。"""

count = text.count(marker)
if count != 1:
    raise RuntimeError(f"README.md: application entry marker count is {count}")
text = text.replace(marker, replacement, 1)

required = [
    "接纳并装载 RuntimePackage",
    "当前开发与调试入口",
    "不代表生产 Runtime 获准直接装载 ProjectDocument",
    "Release Baseline → RuntimeSnapshot → RuntimePackage → Admission / Activation",
]
missing = [term for term in required if term not in text]
if missing:
    raise RuntimeError(f"README.md: required alignment missing: {missing}")

forbidden = ["Runtime：装载并执行已发布工程", "## 应用入口"]
present = [term for term in forbidden if term in text]
if present:
    raise RuntimeError(f"README.md: obsolete wording remains: {present}")

path.write_text(text.rstrip() + "\n", encoding="utf-8")
print("aligned README.md")
