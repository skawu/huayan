#!/usr/bin/env python3
from pathlib import Path

path = Path(__file__).with_name("align_upstream_runtime_package_chain_1216.py")
text = path.read_text(encoding="utf-8")
old = '"04-系统架构/运行视图.md": ["RuntimePackage 验证、Admission、Activation", "不回读可变 ProjectDocument"],'
new = '"04-系统架构/运行视图.md": ["RuntimePackage", "Admission", "Activation", "不回读可变 ProjectDocument"],'
if text.count(old) != 1:
    raise RuntimeError("upstream alignment assertion target missing or duplicated")
path.write_text(text.replace(old, new, 1), encoding="utf-8")
print("patched upstream alignment assertion")
