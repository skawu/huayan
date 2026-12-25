"""Fast source-only projection of DesignSystem.ModuleCheck; retain the full Qt test."""
from pathlib import Path
import argparse
import json
import re
import sys

MARKER = 'hy-allow-geometry:'
SOURCE = Path('apps/designer/tests/qml/tst_designsystem_module.cpp')
MODULE = Path('apps/common/qml/Huayan/DesignSystem')
RULE_BLOCK = re.compile(r'(?m)^\s*const QList<QPair<QString, QRegularExpression>> rules = \{\n(.*?)^\s*\};', re.S | re.M)
RULE_ROW = re.compile(r'^\s*\{\s*("(?:[^"\\]|\\.)*")\s*,\s*QRegularExpression\(QStringLiteral\(\s*("(?:[^"\\]|\\.)*")\s*\)\)\s*\},\s*$')


def load_rules(root):
    text = (root / SOURCE).read_text(encoding='utf-8')
    blocks = RULE_BLOCK.findall(text)
    if len(blocks) != 1:
        raise ValueError('Expected exactly one authoritative C++ rule list')
    rules = []
    for line in blocks[0].split('\n'):
        if not line.strip():
            continue
        row = RULE_ROW.fullmatch(line)
        if row is None:
            raise ValueError(f'Unsupported C++ rule declaration: {line}')
        name, pattern = map(json.loads, row.groups())
        # Existing rules use QRegularExpression's default ASCII word/digit/space
        # classes. Reject unfamiliar regex grammar instead of silently guessing.
        if re.search(r'\\(?![bsd.BSDwWbB()\\])|\(\?', pattern):
            raise ValueError(f'Unsupported regular expression in {name}: {pattern}')
        rules.append((name, re.compile(pattern, re.ASCII)))
    if len(rules) < 11 or len({label for label, _ in rules}) != len(rules):
        raise ValueError('Incomplete or duplicate authoritative rule set')
    return rules


def scan_line(line, rules):
    if MARKER in line:
        return None if line.split(MARKER, 1)[1].strip() else 'geometry waiver requires a reason'
    for name, regex in rules:
        if regex.search(line):
            return name
    return None


def check(root):
    rules = load_rules(root)
    files = sorted(f for f in (root / MODULE).glob('*.qml')
                   if f.is_file() and f.name != 'HyTokens.qml' and not f.name.startswith('.'))
    if len(files) < 11:
        raise ValueError('DesignSystem QML source set is incomplete')
    violations = 0
    lines = 0
    for f in files:
        with f.open(encoding='utf-8-sig') as source:
            for n, line in enumerate(source, 1):
                lines += 1
                reason = scan_line(line.rstrip('\n'), rules)
                if reason is not None:
                    violations += 1
                    print(f'{f.relative_to(root)}:{n}: {reason}: {line.strip()}', file=sys.stderr)
    print(f'DesignSystem style preflight: {len(rules)} rules, {len(files)} files, {lines} lines, {violations} violation(s)')
    return int(bool(violations))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root', type=Path, required=True)
    args = parser.parse_args()
    try:
        return check(args.root.resolve())
    except (OSError, ValueError, re.error) as exc:
        print(f'DesignSystem style preflight FAILED: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
