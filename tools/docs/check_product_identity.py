#!/usr/bin/env python3
"""阻止将 Huayan 的上位产品身份误写为 SCADA/HMI。

保留真实 SCADA/HMI 行业场景、标准术语和历史兼容 token；本检查
仅用于现行文档/入口文字，不能充当全仓兼容性重命名工具。
"""
from __future__ import annotations

import argparse
import json
import re
from datetime import datetime, timezone
from urllib.parse import unquote
from pathlib import Path

SUFFIXES = {'.md', '.mdx', '.txt', '.rst', '.yaml', '.yml', '.qml', '.cpp', '.h', '.hpp', '.py', '.js', '.ts', '.tsx'}
SKIP_DIRS = {
    '.git', 'archive', 'archives', 'node_modules', 'dependence',
    'third_party', 'vendor', 'build', '13-过程产物',
    '13-process-artifacts', '13-prozessartefakte', '13-артефакты-процесса',
    'documentation-restructuring',
    'evidence',
}
CHECK_ROOTS = (
    'AGENTS.md', 'README.md', 'README_EN.md', 'docs', '.agents',
    '.github/ISSUE_TEMPLATE', '.github/PULL_REQUEST_TEMPLATE.md',
    'apps', 'assets', 'deploy/charts',
    'examples/projects/industry',
)
PATTERNS = (
    ('入口将行业品类作为产品总风格', re.compile(r'Modern industrial SCADA/HMI, product-grade', re.IGNORECASE)),
    ('运行端图示旧冠名', re.compile(r'Control Center SCADA\s*\(Huayan Runtime\)', re.IGNORECASE)),
    ('旧产品冠名', re.compile(r'\b(?:Open)?Huayan[ \t\-]+(?:SCADA|HMI)\b', re.IGNORECASE)),
    ('错误的中文产品分类', re.compile(r'(?:Huayan(?:（华颜）)?|OpenHuayan|华颜)(?:项目|软件|产品)?\s*(?:是|定位为|属于)\s*(?:(?:一个|一款|传统)\s*)?(?:SCADA|HMI)(?:平台|系统|软件|产品)?', re.IGNORECASE)),
    ('错误的英文产品分类', re.compile(r'\b(?:Open)?Huayan\s+(?:is|as)\s+(?:an?\s+)?(?:SCADA|HMI)\b', re.IGNORECASE)),
    ('行业应用误作平台定位', re.compile(r'(?:Huayan|华颜|Designer|Runtime).{0,30}(?:定位|阶段目标|产品目标|收敛为|满足).{0,35}(?:工业\s*)?(?:SCADA|HMI).{0,20}(?:平台|产品|工程组态需求)', re.IGNORECASE)),
)

IDENTITY = 'Huayan 是面向工业现场与工程交付的开源模型驱动工业应用平台。'
WORKFLOW = '工程师通过 Designer 设计并发布工业应用，Runtime 加载发布后的运行包，完成工业应用的运行。'
TOPICS = ('identity', 'decisions', 'stage', 'goal', 'execution', 'rules')
SOURCE_MARKERS = {
    'identity': ('Huayan产品定义.md',),
    'decisions': ('6817437882', '6816052318', '6818840162'),
    'stage': ('/issues/3094',), 'goal': ('/issues/2908',),
    'execution': (), 'rules': ('/AGENTS.md',),
}


def check_handoff(handoff: dict, fresh: dict, errors: list[str], now=None) -> None:
    """Compare a handoff with independently fresh-read receipts, never self-certify.

    Each topic has value and sources[{url, revision, read_at, text_sha256}].
    Receipts are evidence inputs, not a new canonical source or remote attestation.
    The caller must fetch current sources for this run; review validates semantics.
    """
    now = now or datetime.now(timezone.utc)
    if not isinstance(handoff, dict) or not isinstance(fresh, dict):
        errors.append('接续或 fresh-read 回执不是对象')
        return
    for topic in TOPICS:
        claimed, current = handoff.get(topic), fresh.get(topic)
        if not isinstance(claimed, dict) or not isinstance(current, dict):
            errors.append(f'接续缺失必读主题：{topic}')
            continue
        value = current.get('value')
        if not isinstance(value, str) or not value.strip() or claimed.get('value') != value:
            errors.append(f'接续内容缺失或与最新回读冲突：{topic}')
        if topic == 'identity' and value != IDENTITY + '\n' + WORKFLOW:
            errors.append('接续产品身份与正式决定不符')
        if topic in ('identity', 'goal') and isinstance(value, str):
            if detect_identity_errors(value) or re.search(r'(?:SCADA|HMI).{0,15}工程组态需求的产品', value, re.I):
                errors.append(f'接续误将行业应用作为平台目标：{topic}')
        sources = current.get('sources')
        if not isinstance(sources, list) or not sources:
            errors.append(f'接续缺失来源：{topic}')
            continue
        if claimed.get('sources') != sources:
            errors.append(f'接续来源已过期或冲突：{topic}')
        urls = '\n'.join(unquote(str(s.get('url', ''))) for s in sources if isinstance(s, dict))
        if topic == 'execution' and not re.search(r'/(?:issues|pull)/\d+', urls):
            errors.append('接续缺失当前任务或PR来源')
        for marker in SOURCE_MARKERS[topic]:
            if marker not in urls:
                errors.append(f'接续缺失必读权威来源：{topic} / {marker}')
        for source in sources:
            if not isinstance(source, dict):
                errors.append(f'非法来源回执：{topic}')
                continue
            if not re.fullmatch(r'https://github\.com/skawu/huayan/(?:blob|issues|pull)/[^\s]+', str(source.get('url', ''))):
                errors.append(f'缺失权威来源链接：{topic}')
            if not str(source.get('revision', '')).strip() or not re.fullmatch(r'[0-9a-f]{64}', str(source.get('text_sha256', ''))):
                errors.append(f'缺失版本或源字节摘要：{topic}')
            try:
                read_at = datetime.fromisoformat(source['read_at'].replace('Z', '+00:00'))
                age = (now - read_at).total_seconds()
                if read_at.tzinfo is None or not 0 <= age <= 3600:
                    raise ValueError('not a fresh read')
            except (KeyError, TypeError, ValueError, AttributeError):
                errors.append(f'缺失或过期 fresh-read 时间：{topic}')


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
    parser.add_argument('--handoff', help='接续 JSON；必须同时提供本轮独立回读回执')
    parser.add_argument('--fresh-sources', help='本轮经连接工具回读的 JSON 回执；非历史缓存')
    args = parser.parse_args()
    errors: list[str] = []
    if args.handoff or args.fresh_sources:
        if not args.handoff or not args.fresh_sources:
            errors.append('接续检查必须同时提供 --handoff 与 --fresh-sources')
        else:
            try:
                check_handoff(json.loads(Path(args.handoff).read_text(encoding='utf-8')),
                              json.loads(Path(args.fresh_sources).read_text(encoding='utf-8')), errors)
            except (OSError, ValueError) as exc:
                errors.append(f'接续来源不可读：{exc}')
    else:
        check_product_identity(Path(args.root).resolve(), errors)
    if errors:
        print('Huayan 产品定位防漂移 FAIL:')
        print('\n'.join('- ' + e for e in errors))
        return 1
    print('Huayan 产品定位防漂移 PASS（当前受检入口；未覆盖历史归档与二进制兼容标识）')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())

