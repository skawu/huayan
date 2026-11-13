#!/usr/bin/env python3
"""阻止将 Huayan 的上位产品身份误写为 SCADA/HMI。

保留真实 SCADA/HMI 行业场景、标准术语和历史兼容 token；本检查
仅用于现行文档/入口文字，不能充当全仓兼容性重命名工具。
"""
from __future__ import annotations

import argparse
import re
from pathlib import Path

SUFFIXES = {'.md', '.mdx', '.txt', '.rst', '.yaml', '.yml', '.qml', '.cpp', '.h', '.hpp', '.py', '.js', '.ts', '.tsx'}
SKIP_DIRS = {
    '.git', 'archive', 'archives', 'node_modules', 'dependence',
    'third_party', 'vendor', 'build', '13-过程产物',
    '13-process-artifacts', '13-prozessartefakte', '13-артефакты-процесса',
    'documentation-restructuring',
}
CHECK_ROOTS = (
    'AGENTS.md', 'README.md', 'README_EN.md', 'docs', '.agents',
    '.github/ISSUE_TEMPLATE', '.github/PULL_REQUEST_TEMPLATE.md',
    'apps', 'assets', 'deploy/charts',
    'examples/projects/industry',
)
PATTERNS = (
    ('旧产品冠名', re.compile(r'\b(?:Open)?Huayan[ \t\-]+(?:SCADA|HMI)\b', re.IGNORECASE)),
    ('错误的中文产品分类', re.compile(r'(?:Huayan(?:（华颜）)?|OpenHuayan|华颜)(?:项目|软件|产品)?\s*(?:是|定位为|属于)\s*(?:(?:一个|一款|传统)\s*)?(?:SCADA|HMI)(?:平台|系统|软件|产品)?', re.IGNORECASE)),
    ('错误的英文产品分类', re.compile(r'\b(?:Open)?Huayan\s+(?:is|as)\s+(?:an?\s+)?(?:SCADA|HMI)\b', re.IGNORECASE)),
)


def detect_identity_errors(content: str) -> list[tuple[int, str, str]]:
    result = []
    for line_no, line in enumerate(content.splitlines(), start=1):
        for label, pattern in PATTERNS:
            if pattern.search(line):
                result.append((line_no, label, line.strip()[:180]))
                break
    return result


def iter_current_files(root: Path):
    for name in CHECK_ROOTS:
        path = root / name
        if path.is_file():
            yield path
            continue
        if not path.is_dir():
            continue
        for file in sorted(path.rglob('*')):
            if (file.is_file() and not file.is_symlink()
                    and file.suffix.lower() in SUFFIXES
                    and not any(p in SKIP_DIRS for p in file.relative_to(root).parts)
                    and file.stat().st_size <= 2_000_000):
                yield file


def check_product_identity(root: Path, errors: list[str]) -> None:
    canonical = root / 'docs/zh-CN/02-产品定义/Huayan产品定义.md'
    if not canonical.is_file():
        errors.append('缺失 Huayan 产品身份 canonical 文档')
        return
    contents = canonical.read_text(encoding='utf-8')
    if '模型驱动工业应用平台' not in contents:
        errors.append('Huayan 产品身份 canonical 文档缺少已批准的核心定位')
    for path in iter_current_files(root):
        rel = path.relative_to(root).as_posix()
        if re.search(r'(?i)(?:open)?huayan[ \t-]+(?:scada|hmi)', rel):
            errors.append(f'现行文件名误用 SCADA/HMI 作为产品冠名：{rel}')
        try:
            raw = path.read_text(encoding='utf-8')
        except UnicodeError as exc:
            errors.append(f'身份检查无法读取文本 {rel}: {exc}')
            continue
        for line, label, excerpt in detect_identity_errors(raw):
            errors.append(f'产品定位防漂移 {rel}:{line} {label}：{excerpt}')


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', default='.')
    args = parser.parse_args()
    errors: list[str] = []
    check_product_identity(Path(args.root).resolve(), errors)
    if errors:
        print('Huayan 产品定位防漂移 FAIL:')
        print('\n'.join('- ' + e for e in errors))
        return 1
    print('Huayan 产品定位防漂移 PASS（当前受检入口；未覆盖历史归档与二进制兼容标识）')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
